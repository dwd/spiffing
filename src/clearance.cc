/***

Copyright 2014 Dave Cridland
Copyright 2014 Surevine Ltd

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

***/

#include <spiffing/clearance.h>
#include <spiffing/lacv.h>
#include <spiffing/spif.h>
#include <spiffing/tagset.h>
#include <spiffing/tag.h>
#include <spiffing/catutils.h>
#include <Clearance.h>
#include <RestrictiveTag.h>
#include <PermissiveTag.h>
#include <EnumeratedTag.h>
#include <stdexcept>
#include <rapidxml.hpp>
#include <rapidxml_print.hpp>
#include <sstream>
#include <ctime>
#include <spiffing/spiffing.h>
#include <spiffing/exceptions.h>

using namespace std::string_literals;

namespace {
	// Produce a UTC ISO-8601 timestamp (e.g. "2026-12-11T13:37:00Z") suitable
	// for CreationDateTime/ReviewDateTime, used when write_xml_nato() needs to
	// emit one of these ADatP-4774-required elements but the caller never set
	// one explicitly.
	std::string nato_current_date_time() {
		std::time_t now = std::time(nullptr);
		std::tm utc{};
		gmtime_r(&now, &utc);
		char buf[32];
		std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &utc);
		return std::string(buf);
	}
}

Spiffing::Clearance::Clearance(std::string const & clearance, Spiffing::Format fmt)
: m_policy() {
	parse(clearance, fmt);
}

Spiffing::Clearance::Clearance(std::shared_ptr<Spif> const & policy)
: m_policy(policy), m_policy_id(policy ? policy->policy_id() : "") {
}

void Spiffing::Clearance::addClassification(lacv_t lacv) {
	m_classList.insert(lacv);
}

void Spiffing::Clearance::addClassification(std::shared_ptr<Classification> const & cls) {
	if (cls) {
		m_classList.insert(cls->lacv());
	}
}

void Spiffing::Clearance::addCategory(std::shared_ptr<Category> const & cat) {
	m_cats.insert(cat);
}

void Spiffing::Clearance::parse(std::string const & clearance, Spiffing::Format fmt) {
	if (clearance.empty()) {
		throw clearance_error("No data to parse");
	}
	switch (fmt) {
	case Spiffing::Format::BER:
		parse_ber(clearance);
		break;
	case Spiffing::Format::XML:
		parse_xml(clearance);
		break;
	case Spiffing::Format::ANY:
		parse_any(clearance);
		break;
	default:
		throw clearance_error("Unknown format");
	}
}

void Spiffing::Clearance::write(Spiffing::Format fmt, std::string & output) const {
	switch (fmt) {
	case Spiffing::Format::BER:
		write_ber(output);
		break;
	case Spiffing::Format::XML:
		write_xml_debug(output);
		break;
    case Spiffing::Format::NATO:
        write_xml_nato(output);
        break;
	case Spiffing::Format::ANY:
		throw clearance_error("Unknown format");
	}
}

void Spiffing::Clearance::parse_ber(std::string_view const & clearance) {
	Asn<Clearance_t> asn_clearance(&asn_DEF_Clearance);
	auto rval = ber_decode(nullptr, &asn_DEF_Clearance, asn_clearance.addr(), clearance.data(), clearance.size());
	if (rval.code != RC_OK) {
		throw clearance_error("Failed to parse BER/DER encoded clearance");
	}
	if (asn_clearance->classList) {
		for (size_t i{0}; i != (size_t)asn_clearance->classList->size; ++i) {
			if (!asn_clearance->classList->buf[i]) continue;
			for (int j{0}; j != 8; ++j) {
				if (asn_clearance->classList->buf[i] & (1 << (7 - j))) {
					m_classList.insert(i*8 + j);
				}
			}
		}
	}
	m_policy_id = Spiffing::Internal::oid2str(&asn_clearance->policyId);
	m_policy = Site::site().spif(m_policy_id);
	if (asn_clearance->securityCategories) {
		for (size_t i{0}; i != (size_t)asn_clearance->securityCategories->list.count; ++i) {
			std::string tagType = Spiffing::Internal::oid2str(&asn_clearance->securityCategories->list.array[i]->type);
			if (tagType == OID::NATO_EnumeratedPermissive) { // Enum permissive.
				Spiffing::Internal::parse_enum_cat<Clearance>(TagType::enumeratedPermissive, *this, &asn_clearance->securityCategories->list.array[i]->value);
			} else if (tagType == OID::NATO_EnumeratedRestrictive) { // Enum restrictive.
				Spiffing::Internal::parse_enum_cat<Clearance>(TagType::enumeratedRestrictive, *this, 	&asn_clearance->securityCategories->list.array[i]->value);
			} else if (tagType == OID::NATO_RestrictiveBitmap) { // Restrictive.
				Spiffing::Internal::parse_cat<Clearance, RestrictiveTag_t>(TagType::restrictive, &asn_DEF_RestrictiveTag, *this, &asn_clearance->securityCategories->list.array[i]->value);
			} else if (tagType == OID::NATO_PermissiveBitmap) { // Permissive.
				Spiffing::Internal::parse_cat<Clearance, PermissiveTag_t>(TagType::permissive, &asn_DEF_PermissiveTag, *this, &asn_clearance->securityCategories->list.array[i]->value);
			} else if (tagType == OID::SSLPrivilege) { // SSLPriv
				Spiffing::Internal::parse_sslp_cat(*this, &asn_clearance->securityCategories->list.array[i]->value);
			}
		}
	}
}

bool Spiffing::Clearance::hasClassification(lacv_t lacv) const {
	return m_classList.find(lacv) != m_classList.end();
}

bool Spiffing::Clearance::hasCategory(CategoryRef const & cat) const {
	return m_cats.find(cat) != m_cats.end();
}

bool Spiffing::Clearance::hasCategory(std::set<CategoryRef> const & cats) const {
	for (auto & cat : cats) {
		if (hasCategory(cat)) return true;
	}
	return false;
}

void Spiffing::Clearance::parse_xml_debug(std::string_view const & clearance) {
	using namespace rapidxml;
	xml_document<> doc;
	doc.parse<0>(clearance);
	auto root = doc.first_node();
	if (std::string("clearance") != root->name()) {
		throw clearance_error("Not a clearance");
	}
	if (root->xmlns() != "http://surevine.com/xmlns/spiffy") {
		throw clearance_error("XML Namespace of clearance is unknown");
	}
	// Get security policy.
	auto securityPolicy = root->first_node("policy");
	if (securityPolicy) {
		auto idattr = securityPolicy->first_attribute("id");
		if (idattr) m_policy_id = idattr->value();
		m_policy = Site::site().spif(m_policy_id);
		if (m_policy->policy_id() != m_policy_id) {
			throw clearance_error("Policy mismatch: " + m_policy_id);
		}
	} else throw clearance_error("No policy in clearance");
	// Get classification.
	for (auto securityClassification = root->first_node("classification"); securityClassification; securityClassification = securityClassification->next_sibling("classification")) {
		auto lacvattr = securityClassification->first_attribute("lacv");
		if (lacvattr) {
			auto lacv = Internal::str2num<lacv_t>(lacvattr->value());
			m_classList.insert(lacv);
		}
	}
	// Find tagsets.
	for (auto tag = root->first_node("tag"); tag; tag = tag->next_sibling("tag")) {
		auto typeattr = tag->first_attribute("type");
		if (!typeattr) throw clearance_error("tag without type");
		Spiffing::TagType type;
		if (typeattr->value() == "restrictive") {
			type = Spiffing::TagType::restrictive;
		} else if (typeattr->value() == "permissive") {
			type = Spiffing::TagType::permissive;
		} else if (typeattr->value() == "enumeratedPermissive") {
			type = Spiffing::TagType::enumeratedPermissive;
		} else if (typeattr->value() == "enumeratedRestrictive") {
			type = Spiffing::TagType::enumeratedRestrictive;
		} else throw clearance_error("unsupported tag type "s + std::string{typeattr->value()});
		auto idattr = tag->first_attribute("id");
		if (!idattr) throw clearance_error("tag without id");
		auto lacvattr = tag->first_attribute("lacv");
		if (!lacvattr) throw clearance_error("tag without lacv");
		Spiffing::Lacv lacv = Spiffing::Lacv::parse(lacvattr->value());
		auto cat = m_policy->tagSetLookup(idattr->value())->categoryLookup(type, lacv);
		addCategory(cat);
	}
}


void Spiffing::Clearance::parse_xml(std::string_view const & label) {
	using namespace rapidxml;
	std::string tmp{label};
	xml_document<> doc;
	doc.parse<parse_fastest>(const_cast<char *>(tmp.c_str()));
	auto root = doc.first_node();
	if (root->xmlns() == "http://surevine.com/xmlns/spiffy") {
		parse_xml_debug(label);
	} else if (root->xmlns() == "urn:nato:stanag:4774:confidentialityclearance:1:0") {
		parse_xml_nato(label);
	} else {
		throw clearance_error("Namespace not found");
	}
}

void Spiffing::Clearance::parse_xml_nato(std::string_view const & clearance) {
	using namespace rapidxml;
	std::string tmp{clearance};
	char const * slab{"urn:nato:stanag:4774:confidentialitymetadatalabel:1:0"};
	xml_document<> doc;
	doc.parse<0>(const_cast<char *>(tmp.c_str()));
	auto root = doc.first_node();
	if ("ConfidentialityClearance" != root->name()) {
		throw clearance_error("Not a clearance");
	}
	if (root->xmlns() != "urn:nato:stanag:4774:confidentialityclearance:1:0") {
		throw clearance_error("XML Namespace of clearance is unknown");
	}
	// Get security policy.
	auto securityPolicy = root->first_node("PolicyIdentifier", slab);
	if (securityPolicy) {
		auto idattr = securityPolicy->first_attribute("URI");
		if (idattr) m_policy_id = idattr->value();
		if (m_policy_id.find("urn:oid:") == 0) {
			m_policy_id = m_policy_id.substr(8);
		} else {
			m_policy_id = "";
		}
		m_policy = Site::site().spif_by_name(securityPolicy->value());
		if (m_policy_id.empty()) m_policy_id = m_policy->policy_id();
		if (m_policy->policy_id() != m_policy_id) {
			throw clearance_error("Policy mismatch: " + m_policy_id);
		}
	} else throw clearance_error("No policy in clearance");
	// Get classification list.
	auto classList = root->first_node("ClassificationList");
	for(auto securityClassification = classList->first_node("Classification", slab); securityClassification; securityClassification = securityClassification->next_sibling("Classification", slab)) {
		auto classn = m_policy->classificationLookup(securityClassification->value());
		if (classn) {
			m_classList.insert(classn->lacv());
		}
	}
	// ADatP-4774 confidentiality metadata (see Spiffing::Clearance header for
	// the limitations of this support, e.g. no SuccessionHandling).
	if (auto creation = root->first_node("CreationDateTime", slab)) {
		m_creation_date_time = creation->value();
	}
	if (auto review = root->first_node("ReviewDateTime", slab)) {
		m_review_date_time = review->value();
	}
	if (auto originator = root->first_node("OriginatorID", slab)) {
		m_originator_id = originator->value();
	}
	if (auto privacy = root->first_node("PrivacyMark", slab)) {
		m_privacy_mark = privacy->value();
	}
	// Find tagsets.
	for (auto tag = root->first_node("Category", slab); tag; tag = tag->next_sibling("Category", slab)) {
		auto typeattr = tag->first_attribute("Type");
		if (!typeattr) throw clearance_error("tag without Type");
		TagType type;
		if (typeattr->value() == "RESTRICTIVE") {
			type = TagType::restrictive;
		} else if (typeattr->value() == "PERMISSIVE") {
			type = TagType::permissive;
		} else throw clearance_error("unsupported tag type " + std::string{typeattr->value()});
		auto tagname_a = tag->first_attribute("TagName");
		if (!tagname_a) throw clearance_error("Category without TagName");
		auto tagSet = m_policy->tagSetLookupByName(tagname_a->value());
		// The base schema technically permits IntegerValue/BitStringValue
		// as Category children (a substitution-group artifact), but the
		// spec text says only GenericValue is valid; previously these were
		// silently ignored since this loop only ever looked for
		// GenericValue siblings. Diagnose them explicitly instead (see
		// 4774-analysis.md section 3.8).
		if (tag->first_node("IntegerValue")) {
			throw clearance_error("Category contains disallowed IntegerValue");
		}
		if (tag->first_node("BitStringValue")) {
			throw clearance_error("Category contains disallowed BitStringValue");
		}
		for (auto valtag = tag->first_node("GenericValue"); valtag; valtag = valtag->next_sibling("GenericValue")) {
			auto cat = tagSet->categoryLookup(type, valtag->value());
			addCategory(cat);
		}
	}
}

void Spiffing::Clearance::parse_any(std::string_view const & clearance) {
	try {
		rapidxml::xml_document<> doc;
		doc.parse<rapidxml::parse_fastest>(clearance);
	} catch (rapidxml::parse_error & e) {
		parse_ber(clearance);
		return;
	}
	parse_xml(clearance);
}

void Spiffing::Clearance::write_xml_debug(std::string & output) const {
	using namespace rapidxml;
	// Do something sensible.
	xml_document<> doc;
	auto root = doc.allocate_node(node_element, "clearance");
	root->append_attribute(doc.allocate_attribute("xmlns", "http://surevine.com/xmlns/spiffy"));
	auto policy = doc.allocate_node(node_element, "policy");
	policy->append_attribute(doc.allocate_attribute("id", m_policy_id.c_str()));
	root->append_node(policy);
	for (auto const & lacv : m_classList) {
		auto classn = doc.allocate_node(node_element, "classification");
		std::ostringstream ss;
		ss << lacv;
		auto p = doc.allocate_string(ss.str());
		classn->append_attribute(doc.allocate_attribute("lacv", p));
		root->append_node(classn);
	}
	// Category Encoding
	for (auto const & cat : m_cats) {
		auto tag = doc.allocate_node(node_element, "tag");
		const char * p = nullptr;
		switch (cat->tag().tagType()) {
		case Spiffing::TagType::restrictive:
			p = "restrictive";
			break;
		case Spiffing::TagType::permissive:
			p = "permissive";
			break;
		case Spiffing::TagType::enumeratedPermissive:
			p = "enumeratedPermissive";
			break;
		case Spiffing::TagType::enumeratedRestrictive:
			p = "enumeratedRestrictive";
			break;
		default:
			throw clearance_error("Tagtype unimplemented!");
		}
		tag->append_attribute(doc.allocate_attribute("type", p));
		tag->append_attribute(doc.allocate_attribute("lacv", cat->lacv().toString()));
		tag->append_attribute(doc.allocate_attribute("id", cat->tag().tagSet().id()));
		root->append_node(tag);
	}
	// Actual encoding
	doc.append_node(root);
	rapidxml::print(std::back_inserter(output), doc, rapidxml::print_no_indenting);
}


void Spiffing::Clearance::write_xml_nato(std::string & output) const {
	using namespace rapidxml;
	const char * slab = "urn:nato:stanag:4774:confidentialitymetadatalabel:1:0";
	// Do something sensible.
	xml_document<> doc;
	auto root = doc.allocate_node(node_element, "ConfidentialityClearance");
	root->append_attribute(doc.allocate_attribute("xmlns", "urn:nato:stanag:4774:confidentialityclearance:1:0"));
	auto policy = doc.allocate_node(node_element, "PolicyIdentifier");
	policy->append_attribute(doc.allocate_attribute("xmlns", slab));
	std::string policy_uri{"urn:oid:" + m_policy_id};
	policy->append_attribute(doc.allocate_attribute("URI", policy_uri));
	policy->value(m_policy->name());
	root->append_node(policy);
	auto classList = doc.allocate_node(node_element, "ClassificationList");
	for (auto lacv : m_classList) {
		auto classn = doc.allocate_node(node_element, "Classification");
		auto cls = m_policy->classificationLookup(lacv);
		classn->append_attribute(doc.allocate_attribute("xmlns", slab));
		classn->value(cls->name());
		classList->append_node(classn);
	}
	root->append_node(classList);
	// ADatP-4774 confidentiality metadata. CreationDateTime and PrivacyMark
	// are mandatory per the spec, so if the caller never set them we fabricate
	// values here (a current timestamp, and an empty PrivacyMark) rather than
	// omit the elements. ReviewDateTime is only optional if SuccessionHandling
	// is present, which this library does not support, so we always emit it
	// too, defaulting to the creation time when unset. OriginatorID is only
	// strongly recommended, so it is omitted unless the caller set it.
	auto creation = doc.allocate_node(node_element, "CreationDateTime");
	creation->append_attribute(doc.allocate_attribute("xmlns", slab));
	std::string creationValue = m_creation_date_time.empty() ? nato_current_date_time() : m_creation_date_time;
	creation->value(doc.allocate_string(creationValue.c_str()));
	root->append_node(creation);
	auto review = doc.allocate_node(node_element, "ReviewDateTime");
	review->append_attribute(doc.allocate_attribute("xmlns", slab));
	std::string reviewValue = m_review_date_time.empty() ? creationValue : m_review_date_time;
	review->value(doc.allocate_string(reviewValue.c_str()));
	root->append_node(review);
	if (!m_originator_id.empty()) {
		auto originator = doc.allocate_node(node_element, "OriginatorID");
		originator->append_attribute(doc.allocate_attribute("xmlns", slab));
		originator->value(doc.allocate_string(m_originator_id.c_str()));
		root->append_node(originator);
	}
	auto privacy = doc.allocate_node(node_element, "PrivacyMark");
	privacy->append_attribute(doc.allocate_attribute("xmlns", slab));
	privacy->value(doc.allocate_string(m_privacy_mark.c_str()));
	root->append_node(privacy);
	// Category Encoding
	std::string tagset_id;
	TagType tagType = TagType::informative; // Dummy
	xml_node<> * tag = nullptr;
	for (auto const & cat : m_cats) {
		if (cat->tag().tagSet().id() != tagset_id
			|| cat->tag().tagType() != tagType) {
			tagset_id = cat->tag().tagSet().id();
			tagType = cat->tag().tagType();
			tag = doc.allocate_node(node_element, "Category");
			tag->append_attribute(doc.allocate_attribute("xmlns", slab));
			const char *p = nullptr;
			switch (cat->tag().tagType()) {
				case TagType::enumeratedRestrictive:
				case TagType::restrictive:
					p = "RESTRICTIVE";
					break;
				case TagType::enumeratedPermissive:
				case TagType::permissive:
					p = "PERMISSIVE";
					break;
				default:
					throw clearance_error("Tagtype unimplemented!");
			}
			tag->append_attribute(doc.allocate_attribute("Type", p));
			std::string tagUri{"urn:oid:" + cat->tag().tagSet().id()};
			tag->append_attribute(doc.allocate_attribute("URI", doc.allocate_string(tagUri.c_str())));
			tag->append_attribute(doc.allocate_attribute("TagName", cat->tag().tagSet().name()));
			root->append_node(tag);
		}
		auto catval = doc.allocate_node(node_element, "GenericValue");
		catval->value(cat->name().c_str());
		assert(tag);
		tag->append_node(catval);
	}
    doc.append_node(root);
	rapidxml::print(std::back_inserter(output), doc, rapidxml::print_no_indenting);
}


void Spiffing::Clearance::write_ber(std::string & output) const {
	Asn<Clearance_t> asn_clearance(&asn_DEF_Clearance);
	asn_clearance.alloc();
	Spiffing::Internal::str2oid(m_policy_id, &asn_clearance->policyId);
	Asn<ClassList_t> asn_classlist(&asn_DEF_ClassList);
	asn_classlist.alloc();
	asn_clearance->classList = asn_classlist.release();
	std::size_t sz = 4;
	asn_clearance->classList->buf = (unsigned char *)calloc(sizeof(unsigned char), sz);
	asn_clearance->classList->size = 0;
	for (auto const & cls : m_classList) {
		if (sz <= (cls / 8)) {
			std::size_t old_sz = sz;
			while (sz <= (cls / 8)) sz += 4;
			asn_clearance->classList->buf = (unsigned char *)realloc(asn_clearance->classList->buf, sz);
			memset(asn_clearance->classList->buf + old_sz, 0, sz - old_sz);
		}
		asn_clearance->classList->buf[cls / 8] |= (1 << (7 - (cls % 8)));
		asn_clearance->classList->size = (cls / 8) + 1;
	}
	// Category Encoding.
	if (m_policy->privilegeId() == OID::SSLPrivilege) {
		asn_clearance->securityCategories = Internal::sslp_catencode(m_cats);
	} else {
		asn_clearance->securityCategories = Internal::nato_catencode(m_cats);
	}
	// Actual encoding.
	der_encode(&asn_DEF_Clearance, &*asn_clearance, Spiffing::Internal::write_to_string, &output);
}
