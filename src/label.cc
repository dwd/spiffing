/***

Copyright 2014-2015 Dave Cridland
Copyright 2014-2015 Surevine Ltd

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

#include <spiffing/label.h>
#include <ESSSecurityLabel.h>
#include <stdexcept>
#include <EnumeratedTag.h>
#include <RestrictiveTag.h>
#include <PermissiveTag.h>
#include <spiffing/lacv.h>
#include <spiffing/spif.h>
#include <spiffing/tagset.h>
#include <spiffing/tag.h>
#include <spiffing/catutils.h>
#include <spiffing/spiffing.h>
#include <rapidxml.hpp>
#include <rapidxml_print.hpp>
#include <sstream>
#include <ctime>
#include <spiffing/exceptions.h>

using namespace Spiffing;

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

Label::Label(std::string const & label, Format fmt) : m_policy(), m_class(0) {
	parse(label, fmt);
}

Label::Label(std::shared_ptr<Spif> const & policy) : m_policy(policy), m_policy_id(policy ? policy->policy_id() : ""), m_class(0) {
	if (!m_policy) throw label_error("Null policy");
	m_class = m_policy->defaultClassification();
}

Label::Label(std::shared_ptr<Spif> const & policy, lacv_t cls) : m_policy(policy), m_policy_id(policy ? policy->policy_id() : ""), m_class(0) {
	if (!m_policy) throw label_error("Null policy");
	m_class = m_policy->classificationLookup(cls);
}

void Label::parse(std::string const & label, Format fmt) {
	if (label.empty()) {
		throw label_error("No data to parse");
	}
	switch (fmt) {
	case Format::BER:
		parse_ber(label);
		break;
  	case Format::XML:
    	parse_xml(label);
		break;
	case Format::ANY:
		parse_any(label);
		break;
	default:
		throw label_error("Unknown format");
	}
}

void Label::write(Format fmt, std::string & output) const {
	switch (fmt) {
	case Format::BER:
		write_ber(output);
		break;
	case Format::XML:
		write_xml_debug(output);
		break;
	case Format::NATO:
		write_xml_nato(output);
		break;
	case Format::ANY:
		throw label_error("Unknown format");
	}
}

void Label::addCategory(std::shared_ptr<Category> const & cat) {
	m_cats.insert(cat);
}

void Label::removeCategory(Category const & cat) {
	CategoryRef ref(cat.tag().tagSet().categoryLookup(cat.tag().tagType(), cat.lacv()));
	m_cats.erase(ref);
}

void Label::removeCategory(std::shared_ptr<Category> const & cat) {
	if (!cat) return;
	CategoryRef ref(cat);
	m_cats.erase(ref);
}

void Label::removeCategory(CategoryRef const & cat) {
	m_cats.erase(cat);
}

void Label::setClassification(lacv_t cls) {
	if (!m_policy) throw label_error("No policy associated with label");
	m_class = m_policy->classificationLookup(cls);
}

void Label::setClassification(Classification const & cls) {
	setClassification(cls.lacv());
}

void Label::setClassification(std::shared_ptr<Classification> const & cls) {
	if (!cls) throw label_error("Null classification");
	setClassification(cls->lacv());
}

bool Label::valid() const {
	if (!m_policy) return false;
	return m_policy->valid(*this);
}

bool Label::canSetClassification(Classification const & cls) const {
	if (!m_policy) return false;
	Label candidate(*this);
	candidate.m_class = m_policy->classificationLookup(cls.lacv());
	return m_policy->valid(candidate);
}

bool Label::canSetClassification(std::shared_ptr<Classification> const & cls) const {
	if (!cls) return false;
	return canSetClassification(*cls);
}

bool Label::canAddCategory(Category const & cat) const {
	if (!m_policy) return false;
	Label candidate(*this);
	candidate.addCategory(cat.tag().tagSet().categoryLookup(cat.tag().tagType(), cat.lacv()));
	return m_policy->valid(candidate);
}

bool Label::canAddCategory(std::shared_ptr<Category> const & cat) const {
	if (!cat || !m_policy) return false;
	Label candidate(*this);
	candidate.addCategory(cat);
	return m_policy->valid(candidate);
}

bool Label::canAddCategory(CategoryRef const & cat) const {
	return canAddCategory(cat.ptr());
}

std::set<CategoryRef> Label::requiredCategoriesFor(Classification const & cls) const {
	return cls.requiredCategories();
}

std::set<CategoryRef> Label::requiredCategoriesFor(std::shared_ptr<Classification> const & cls) const {
	if (!cls) return {};
	return cls->requiredCategories();
}

std::set<CategoryRef> Label::missingCategoriesFor(Classification const & cls) const {
	std::set<CategoryRef> missing;
	for (auto const & req : cls.requiredCategories()) {
		if (!hasCategory(req)) {
			missing.insert(req);
		}
	}
	return missing;
}

std::set<CategoryRef> Label::missingCategoriesFor(std::shared_ptr<Classification> const & cls) const {
	if (!cls) return {};
	return missingCategoriesFor(*cls);
}

void Label::parse_ber(std::string const & label) {
	Asn<ESSSecurityLabel_t> asn_label(&asn_DEF_ESSSecurityLabel);
	auto rval = ber_decode(0, &asn_DEF_ESSSecurityLabel, asn_label.addr(), label.data(), label.size());
	if (rval.code != RC_OK) {
		throw label_error("Failed to parse BER/DER encoded label");
	}
	if (asn_label->security_policy_identifier) {
		m_policy_id = Internal::oid2str(asn_label->security_policy_identifier);
		m_policy = Site::site().spif(m_policy_id);
		if (m_policy->policy_id() != m_policy_id) {
			throw label_error("Policy mismatch: " + m_policy_id);
		}
	} else throw label_error("No policy in label");
	if (asn_label->security_classification) {
		m_class = m_policy->classificationLookup(*asn_label->security_classification);
	}
	if (asn_label->security_categories) {
		for (size_t i{0}; i != (size_t)asn_label->security_categories->list.count; ++i) {
			std::string tagType = Internal::oid2str(&asn_label->security_categories->list.array[i]->type);
			if (tagType == OID::NATO_EnumeratedPermissive) { // Enum permissive.
				Internal::parse_enum_cat<Label>(TagType::enumeratedPermissive, *this, &asn_label->security_categories->list.array[i]->value);
			} else if (tagType == OID::NATO_EnumeratedRestrictive) { // Enum restrictive.
				Internal::parse_enum_cat<Label>(TagType::enumeratedRestrictive, *this, 	&asn_label->security_categories->list.array[i]->value);
			} else if (tagType == OID::NATO_RestrictiveBitmap) { // Restrictive.
				Internal::parse_cat<Label,RestrictiveTag_t>(TagType::restrictive, &asn_DEF_RestrictiveTag, *this, &asn_label->security_categories->list.array[i]->value);
			} else if (tagType == OID::NATO_PermissiveBitmap) { // Permissive.
				Internal::parse_cat<Label,PermissiveTag_t>(TagType::permissive, &asn_DEF_PermissiveTag, *this, &asn_label->security_categories->list.array[i]->value);
			} else if (tagType == OID::NATO_Informative) { // Informative
				Internal::parse_info_cat<Label>(*this, &asn_label->security_categories->list.array[i]->value);
			} else if (tagType == OID::MISSI) { // MISSI
				Internal::parse_missi_cat(*this, &asn_label->security_categories->list.array[i]->value);
			}
		}
	}
}

void Label::parse_xml(std::string const & label) {
	using namespace rapidxml;
	std::string tmp{label};
	xml_document<> doc;
	doc.parse<parse_fastest>(const_cast<char *>(tmp.c_str()));
	auto root = doc.first_node();
	if (root->xmlns() == "http://surevine.com/xmlns/spiffy") {
		parse_xml_debug(label);
	} else if (root->xmlns() == "urn:nato:stanag:4774:confidentialitymetadatalabel:1:0") {
		parse_xml_nato(label);
	} else {
		throw label_error("Namespace not found");
	}
}

void Label::parse_xml_debug(std::string const & label) {
	using namespace rapidxml;
	std::string tmp{label};
	xml_document<> doc;
	doc.parse<0>(const_cast<char *>(tmp.c_str()));
	auto root = doc.first_node();
	if (std::string("label") != root->name()) {
		throw label_error("Not a label");
	}
	if (root->xmlns() != "http://surevine.com/xmlns/spiffy") {
		throw label_error("XML Namespace of label is unknown");
	}
	// Get security policy.
	auto securityPolicy = root->first_node("policy");
	if (securityPolicy) {
		auto idattr = securityPolicy->first_attribute("id");
		if (idattr) m_policy_id = idattr->value();
		m_policy = Site::site().spif(m_policy_id);
		if (m_policy->policy_id() != m_policy_id) {
			throw label_error("Policy mismatch: " + m_policy_id);
		}
	} else throw label_error("No policy in label");
	// Get classification.
	auto securityClassification = root->first_node("classification");
	if (securityClassification) {
		auto lacvattr = securityClassification->first_attribute("lacv");
		if (lacvattr) {
			lacv_t lacv = Internal::str2num<lacv_t>(lacvattr->value());
			m_class = m_policy->classificationLookup(lacv);
		}
	}
	// Find tagsets.
	for (auto tag = root->first_node("tag"); tag; tag = tag->next_sibling("tag")) {
		auto typeattr = tag->first_attribute("type");
		if (!typeattr) throw label_error("tag without type");
		TagType type;
		if (typeattr->value() == "restrictive") {
			type = TagType::restrictive;
		} else if (typeattr->value() == "permissive") {
			type = TagType::permissive;
		} else if (typeattr->value() == "enumeratedPermissive") {
			type = TagType::enumeratedPermissive;
		} else if (typeattr->value() == "enumeratedRestrictive") {
			type = TagType::enumeratedRestrictive;
		} else if (typeattr->value() == "informative") {
			type = TagType::informative;
		} else throw label_error("unsupported tag type " + std::string{typeattr->value()});
		auto idattr = tag->first_attribute("id");
		if (!idattr) throw label_error("tag without id");
		auto lacvattr = tag->first_attribute("lacv");
		if (!lacvattr) throw label_error("tag without lacv");
		Lacv lacv = Lacv::parse(lacvattr->value());
		auto cat = m_policy->tagSetLookup(idattr->value())->categoryLookup(type, lacv);
		addCategory(cat);
	}
}

void Label::parse_xml_nato(std::string const & label) {
	using namespace rapidxml;
	std::string tmp{label};
	xml_document<> doc;
	doc.parse<0>(const_cast<char *>(tmp.c_str()));
	auto org = doc.first_node();
	// ADatP-4774 defines originatorConfidentialityLabel,
	// alternativeConfidentialityLabel and metadataConfidentialityLabel as
	// three equally-typed global elements (plus a legacy
	// ConfidentialityLabel element for backward compatibility) - see
	// 4774-analysis.md section 3.7. Spiffing does not yet implement the
	// alternative-label generation/selection semantics of 4774.4 (e.g.
	// never overwriting the originator label, dominant-label selection), so
	// all four root element names are simply parsed identically here; the
	// caller has no way to tell which kind of label this was, which is a
	// known, documented limitation rather than full support.
	std::string rootName{org->name()};
	if (rootName != "originatorConfidentialityLabel"
			&& rootName != "alternativeConfidentialityLabel"
			&& rootName != "metadataConfidentialityLabel"
			&& rootName != "ConfidentialityLabel") {
		throw label_error("Not a NATO originator label");
	}
	if (org->xmlns() != "urn:nato:stanag:4774:confidentialitymetadatalabel:1:0") {
		throw label_error("XML Namespace of label is unknown");
	}
	auto info = org->first_node("ConfidentialityInformation");
	if (!info) {
		throw label_error("Missing confidentiality information");
	}
	// Get security policy.
	auto securityPolicy = info->first_node("PolicyIdentifier");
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
			throw label_error("Policy mismatch: " + m_policy_id);
		}
	} else throw label_error("No policy in label");
	// Get classification.
	auto securityClassification = info->first_node("Classification");
	if (securityClassification) {
		m_class = m_policy->classificationLookup(securityClassification->value());
	}
	// ADatP-4774 confidentiality metadata (see Spiffing::Label header for the
	// limitations of this support, e.g. no SuccessionHandling).
	if (auto creation = info->first_node("CreationDateTime")) {
		m_creation_date_time = creation->value();
	}
	if (auto review = info->first_node("ReviewDateTime")) {
		m_review_date_time = review->value();
	}
	if (auto originator = info->first_node("OriginatorID")) {
		m_originator_id = originator->value();
	}
	if (auto privacy = info->first_node("PrivacyMark")) {
		m_privacy_mark = privacy->value();
	}
	// Find tagsets.
	for (auto tag = info->first_node("Category"); tag; tag = tag->next_sibling("Category")) {
		auto typeattr = tag->first_attribute("Type");
		if (!typeattr) throw label_error("tag without Type");
		TagType type;
		if (typeattr->value() == "RESTRICTIVE") {
			type = TagType::restrictive;
		} else if (typeattr->value() == "PERMISSIVE") {
			type = TagType::permissive;
		} else if (typeattr->value() == "INFORMATIVE") {
			type = TagType::informative;
		} else throw label_error("unsupported tag type " + std::string{typeattr->value()});
		auto tagname_a = tag->first_attribute("TagName");
		if (!tagname_a) throw label_error("Category without TagName");
		auto tagSet = m_policy->tagSetLookupByName(tagname_a->value());
		// The base schema technically permits IntegerValue/BitStringValue
		// as Category children (a substitution-group artifact), but the
		// spec text says only GenericValue is valid; previously these were
		// silently ignored since this loop only ever looked for
		// GenericValue siblings. Diagnose them explicitly instead (see
		// 4774-analysis.md section 3.8).
		if (tag->first_node("IntegerValue")) {
			throw label_error("Category contains disallowed IntegerValue");
		}
		if (tag->first_node("BitStringValue")) {
			throw label_error("Category contains disallowed BitStringValue");
		}
		for (auto valtag = tag->first_node("GenericValue"); valtag; valtag = valtag->next_sibling("GenericValue")) {
			auto cat = tagSet->categoryLookup(type, valtag->value());
			addCategory(cat);
		}
	}
}

void Label::parse_any(std::string const & label) {
	try {
		rapidxml::xml_document<> doc;
		doc.parse<rapidxml::parse_fastest>(const_cast<char *>(label.c_str()));
	} catch (rapidxml::parse_error & e) {
		parse_ber(label);
		return;
	}
	parse_xml(label);
}

void Label::write_xml_debug(std::string & output) const {
	using namespace rapidxml;
	// Do something sensible.
	xml_document<> doc;
	auto root = doc.allocate_node(node_element, "label");
	root->append_attribute(doc.allocate_attribute("xmlns", "http://surevine.com/xmlns/spiffy"));
	auto policy = doc.allocate_node(node_element, "policy");
	policy->append_attribute(doc.allocate_attribute("id", m_policy_id));
	root->append_node(policy);
	auto classn = doc.allocate_node(node_element, "classification");
	std::ostringstream ss;
	ss << m_class->lacv();
	std::string lacvstr = ss.str();
	classn->append_attribute(doc.allocate_attribute("lacv", lacvstr));
	root->append_node(classn);
	// Category Encoding
	for (auto const & cat : m_cats) {
		auto tag = doc.allocate_node(node_element, "tag");
		const char * p = nullptr;
		switch (cat->tag().tagType()) {
		case TagType::restrictive:
			p = "restrictive";
			break;
		case TagType::permissive:
			p = "permissive";
			break;
		case TagType::enumeratedPermissive:
			p = "enumeratedPermissive";
			break;
		case TagType::enumeratedRestrictive:
			p = "enumeratedRestrictive";
			break;
		case TagType::informative:
			p = "informative";
			break;
		default:
			throw label_error("Tagtype unimplemented!");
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

void Label::write_xml_nato(std::string & output) const {
	using namespace rapidxml;
	// Do something sensible.
	xml_document<> doc;
	auto wrapper = doc.allocate_node(node_element, "originatorConfidentialityLabel");
	wrapper->append_attribute(doc.allocate_attribute("xmlns", "urn:nato:stanag:4774:confidentialitymetadatalabel:1:0"));
	auto root = doc.allocate_node(node_element, "ConfidentialityInformation");
	auto policy = doc.allocate_node(node_element, "PolicyIdentifier");
	std::string policy_uri{"urn:oid:" + m_policy_id};
	policy->append_attribute(doc.allocate_attribute("URI", policy_uri));
	policy->value(m_policy->name());
	root->append_node(policy);
	auto classn = doc.allocate_node(node_element, "Classification");
	classn->value(m_class->name());
	root->append_node(classn);
	// ADatP-4774 confidentiality metadata. CreationDateTime and PrivacyMark
	// are mandatory per the spec, so if the caller never set them we fabricate
	// values here (a current timestamp, and an empty PrivacyMark) rather than
	// omit the elements. ReviewDateTime is only optional if SuccessionHandling
	// is present, which this library does not support, so we always emit it
	// too, defaulting to the creation time when unset. OriginatorID is only
	// strongly recommended, so it is omitted unless the caller set it.
	auto creation = doc.allocate_node(node_element, "CreationDateTime");
	std::string creationValue = m_creation_date_time.empty() ? nato_current_date_time() : m_creation_date_time;
	creation->value(doc.allocate_string(creationValue.c_str()));
	root->append_node(creation);
	auto review = doc.allocate_node(node_element, "ReviewDateTime");
	std::string reviewValue = m_review_date_time.empty() ? creationValue : m_review_date_time;
	review->value(doc.allocate_string(reviewValue.c_str()));
	root->append_node(review);
	if (!m_originator_id.empty()) {
		auto originator = doc.allocate_node(node_element, "OriginatorID");
		originator->value(doc.allocate_string(m_originator_id.c_str()));
		root->append_node(originator);
	}
	auto privacy = doc.allocate_node(node_element, "PrivacyMark");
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
				case TagType::informative:
					p = "INFORMATIVE";
					break;
				default:
					throw label_error("Tagtype unimplemented!");
			}
			tag->append_attribute(doc.allocate_attribute("Type", p));
			std::string tagUri{"urn:oid:" + cat->tag().tagSet().id()};
			tag->append_attribute(doc.allocate_attribute("URI", doc.allocate_string(tagUri.c_str())));
			tag->append_attribute(doc.allocate_attribute("TagName", cat->tag().tagSet().name()));
			root->append_node(tag);
		}
		auto catval = doc.allocate_node(node_element, "GenericValue");
		catval->value(cat->name());
        assert(tag);
		tag->append_node(catval);
	}
	// Actual encoding
	wrapper->append_node(root);
	doc.append_node(wrapper);
	rapidxml::print(std::back_inserter(output), doc, rapidxml::print_no_indenting);
}

void Label::write_ber(std::string & output) const {
	Asn<ESSSecurityLabel_t> asn_label(&asn_DEF_ESSSecurityLabel);
	asn_label.alloc();
	asn_label->security_policy_identifier = Internal::str2oid(m_policy_id);
	asn_label->security_classification = (long *)malloc(sizeof(long));
	*asn_label->security_classification = m_class->lacv();
	// Category Encoding.
	if (m_policy->rbacId() == OID::MISSI) {
		asn_label->security_categories = Internal::missi_catencode(m_cats);
	} else if (m_policy->rbacId() == OID::NATO) {
		asn_label->security_categories = Internal::nato_catencode(m_cats);
	}
	// Actual encoding.
	der_encode(&asn_DEF_ESSSecurityLabel, &*asn_label, Internal::write_to_string, &output);
}

bool Label::hasCategory(CategoryRef const & r) const {
	return m_cats.find(r) != m_cats.end();
}

std::unique_ptr<Label> Label::encrypt(std::string_view const & policy_idv) const {
    std::string policy_id{policy_idv};
	std::unique_ptr<Label> newl = m_class->encrypt(*this, policy_id);
	for (auto & cat : m_cats) {
		cat->encrypt(*newl, policy_id);
	}
	m_policy->encrypt(*newl);
	return newl;
}
