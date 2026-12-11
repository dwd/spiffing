/***

Copyright 2026 Dave Cridland
Copyright 2026 Surevine Ltd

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

// Tests for the ADatP-4774 ("NATO") XML label and clearance support in
// label.cc / clearance.cc. Prior to this file, parse_xml_nato / write_xml_nato
// and ConfidentialityClearance were entirely untested (see 4774-analysis.md
// section 3.6).

#include <gtest/gtest.h>
#include <spiffing/spif.h>
#include <spiffing/spiffing.h>
#include <spiffing/label.h>
#include <spiffing/clearance.h>
#include <spiffing/classification.h>
#include <spiffing/tagset.h>
#include <spiffing/tag.h>
#include <spiffing/category.h>
#include <sstream>

using namespace Spiffing;

// A small, self-contained stand-in for test-data/nato-4774-policy.xml,
// exercising the same tag types (permissive Context, informative
// Administrative) used by the real NATO SPIF.
static const char * nato_like_spif_xml = R"(<SPIF>
	<securityPolicyId name="NATO" id="1.3.26.1.3.1"/>
	<securityClassifications>
		<securityClassification name="UNCLASSIFIED" lacv="1" hierarchy="1"/>
		<securityClassification name="RESTRICTED" lacv="2" hierarchy="2"/>
	</securityClassifications>
	<securityCategoryTagSets>
		<securityCategoryTagSet name="Context" id="1.3.26.1.4.4">
			<securityCategoryTag name="Context" tagType="permissive">
				<tagCategory name="NATO" lacv="1001"/>
				<tagCategory name="Releasable" lacv="10000"/>
			</securityCategoryTag>
		</securityCategoryTagSet>
		<securityCategoryTagSet name="Administrative" id="1.3.26.1.4.3">
			<securityCategoryTag name="Administrative" tagType="tagType7" tag7Encoding="bitSetAttributes" singleSelection="false">
				<tagCategory name="STAFF" lacv="2"/>
			</securityCategoryTag>
		</securityCategoryTagSet>
	</securityCategoryTagSets>
</SPIF>)";

class NatoLabelTest : public ::testing::Test {
protected:
	void SetUp() override {
		std::istringstream in(nato_like_spif_xml);
		m_spif = m_site.load(in);
	}
	Site m_site;
	std::shared_ptr<Spif> m_spif;
};

TEST_F(NatoLabelTest, ParsesOriginatorConfidentialityLabel) {
	static const char * nato_label = R"(<originatorConfidentialityLabel xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">
<ConfidentialityInformation>
<PolicyIdentifier URI="urn:oid:1.3.26.1.3.1">NATO</PolicyIdentifier>
<Classification>UNCLASSIFIED</Classification>
<Category TagName="Context" Type="PERMISSIVE">
<GenericValue>NATO</GenericValue>
<GenericValue>Releasable</GenericValue>
</Category>
</ConfidentialityInformation>
</originatorConfidentialityLabel>)";

	Label label(nato_label, Format::ANY);
	EXPECT_EQ(label.policy_id(), "1.3.26.1.3.1");
	EXPECT_EQ(label.classification().name(), "UNCLASSIFIED");
	EXPECT_EQ(label.categories().size(), 2u);

	auto tagSet = m_spif->tagSetLookupByName("Context");
	auto nato = tagSet->categoryLookup(TagType::permissive, "NATO");
	auto releasable = tagSet->categoryLookup(TagType::permissive, "Releasable");
	EXPECT_TRUE(label.hasCategory(nato));
	EXPECT_TRUE(label.hasCategory(releasable));
}

TEST_F(NatoLabelTest, RoundTripsThroughWriteXmlNato) {
	auto cls = m_spif->classificationLookup(1); // UNCLASSIFIED
	auto tagSet = m_spif->tagSetLookupByName("Context");
	auto nato = tagSet->categoryLookup(TagType::permissive, "NATO");

	Label label(m_spif, cls->lacv());
	label.addCategory(nato);

	std::string output;
	label.write(Format::NATO, output);
	EXPECT_NE(output.find("originatorConfidentialityLabel"), std::string::npos);

	Label reparsed(output, Format::ANY);
	EXPECT_EQ(reparsed.classification().name(), "UNCLASSIFIED");
	EXPECT_TRUE(reparsed.hasCategory(nato));
}

TEST_F(NatoLabelTest, ParsesConfidentialityMetadata) {
	static const char * nato_label = R"(<originatorConfidentialityLabel xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">
<ConfidentialityInformation>
<PolicyIdentifier URI="urn:oid:1.3.26.1.3.1">NATO</PolicyIdentifier>
<Classification>UNCLASSIFIED</Classification>
<CreationDateTime>2025-01-02T03:04:05Z</CreationDateTime>
<ReviewDateTime>2026-01-02T03:04:05Z</ReviewDateTime>
<OriginatorID>CN=Test Originator</OriginatorID>
<PrivacyMark>UK EYES ONLY</PrivacyMark>
</ConfidentialityInformation>
</originatorConfidentialityLabel>)";

	Label label(nato_label, Format::ANY);
	EXPECT_EQ(label.creationDateTime(), "2025-01-02T03:04:05Z");
	EXPECT_EQ(label.reviewDateTime(), "2026-01-02T03:04:05Z");
	EXPECT_EQ(label.originatorID(), "CN=Test Originator");
	EXPECT_EQ(label.privacyMark(), "UK EYES ONLY");
}

TEST_F(NatoLabelTest, WritesConfidentialityMetadataWhenSet) {
	auto cls = m_spif->classificationLookup(1); // UNCLASSIFIED
	Label label(m_spif, cls->lacv());
	label.setCreationDateTime("2025-01-02T03:04:05Z");
	label.setReviewDateTime("2026-01-02T03:04:05Z");
	label.setOriginatorID("CN=Test Originator");
	label.setPrivacyMark("UK EYES ONLY");

	std::string output;
	label.write(Format::NATO, output);

	Label reparsed(output, Format::ANY);
	EXPECT_EQ(reparsed.creationDateTime(), "2025-01-02T03:04:05Z");
	EXPECT_EQ(reparsed.reviewDateTime(), "2026-01-02T03:04:05Z");
	EXPECT_EQ(reparsed.originatorID(), "CN=Test Originator");
	EXPECT_EQ(reparsed.privacyMark(), "UK EYES ONLY");
}

TEST_F(NatoLabelTest, FabricatesRequiredMetadataWhenUnset) {
	// CreationDateTime and PrivacyMark are mandatory per ADatP-4774, and
	// ReviewDateTime is mandatory here since SuccessionHandling is not
	// supported, so write_xml_nato() must always emit all three even if the
	// caller never set them, while OriginatorID (merely recommended) is
	// omitted.
	auto cls = m_spif->classificationLookup(1); // UNCLASSIFIED
	Label label(m_spif, cls->lacv());

	std::string output;
	label.write(Format::NATO, output);
	EXPECT_NE(output.find("<CreationDateTime"), std::string::npos);
	EXPECT_NE(output.find("<ReviewDateTime"), std::string::npos);
	EXPECT_NE(output.find("<PrivacyMark"), std::string::npos);
	EXPECT_EQ(output.find("<OriginatorID"), std::string::npos);

	Label reparsed(output, Format::ANY);
	EXPECT_FALSE(reparsed.creationDateTime().empty());
	EXPECT_FALSE(reparsed.reviewDateTime().empty());
	EXPECT_TRUE(reparsed.privacyMark().empty());
	EXPECT_TRUE(reparsed.originatorID().empty());
}

TEST_F(NatoLabelTest, WritesCategoryUri) {
	// Spec requires the Category element to carry a URI attribute identifying
	// the tag set (see 4774-analysis.md section 3.2); write_xml_nato() used to
	// leave this commented out entirely.
	auto cls = m_spif->classificationLookup(1); // UNCLASSIFIED
	auto tagSet = m_spif->tagSetLookupByName("Context");
	auto nato = tagSet->categoryLookup(TagType::permissive, "NATO");

	Label label(m_spif, cls->lacv());
	label.addCategory(nato);

	std::string output;
	label.write(Format::NATO, output);
	EXPECT_NE(output.find(R"(URI="urn:oid:1.3.26.1.4.4")"), std::string::npos);
}

TEST_F(NatoLabelTest, LookupsAreCaseInsensitive) {
	// The base security-label specification requires policy/classification/
	// category tag and value names to be compared case-insensitively (see
	// 4774-analysis.md section 3.3). Spif::classificationLookup and
	// TagSet::categoryLookup used to be exact-match (case-sensitive) via a
	// plain std::map<std::string,...>; verify that differently-cased lookups
	// now resolve to the same entries as the canonical casing.
	auto canonicalCls = m_spif->classificationLookup("UNCLASSIFIED");
	auto lowerCls = m_spif->classificationLookup("unclassified");
	auto mixedCls = m_spif->classificationLookup("UnClassified");
	EXPECT_EQ(canonicalCls, lowerCls);
	EXPECT_EQ(canonicalCls, mixedCls);

	auto tagSet = m_spif->tagSetLookupByName("Context");
	auto canonicalCat = tagSet->categoryLookup(TagType::permissive, "NATO");
	auto lowerCat = tagSet->categoryLookup(TagType::permissive, "nato");
	auto mixedCat = tagSet->categoryLookup(TagType::permissive, "NaTo");
	EXPECT_EQ(canonicalCat, lowerCat);
	EXPECT_EQ(canonicalCat, mixedCat);

	EXPECT_THROW((void)m_spif->classificationLookup("no-such-classification"), std::exception);
	EXPECT_THROW(tagSet->categoryLookup(TagType::permissive, "no-such-category"), std::exception);
}

TEST_F(NatoLabelTest, AcceptsAlternativeConfidentialityLabelRoot) {
	// ADatP-4774 defines originatorConfidentialityLabel,
	// alternativeConfidentialityLabel and metadataConfidentialityLabel as
	// three equally-typed global elements, plus a legacy
	// ConfidentialityLabel element; previously only
	// originatorConfidentialityLabel was accepted (see 4774-analysis.md
	// section 3.7). Full alternative-label generation/selection semantics
	// (4774.4) are not implemented - this only verifies the alternate root
	// element names are no longer rejected outright.
	static const char * alt_label = R"(<alternativeConfidentialityLabel xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">
<ConfidentialityInformation>
<PolicyIdentifier URI="urn:oid:1.3.26.1.3.1">NATO</PolicyIdentifier>
<Classification>UNCLASSIFIED</Classification>
</ConfidentialityInformation>
</alternativeConfidentialityLabel>)";

	Label label(alt_label, Format::ANY);
	EXPECT_EQ(label.classification().name(), "UNCLASSIFIED");
}

TEST_F(NatoLabelTest, AcceptsMetadataConfidentialityLabelRoot) {
	static const char * metadata_label = R"(<metadataConfidentialityLabel xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">
<ConfidentialityInformation>
<PolicyIdentifier URI="urn:oid:1.3.26.1.3.1">NATO</PolicyIdentifier>
<Classification>UNCLASSIFIED</Classification>
</ConfidentialityInformation>
</metadataConfidentialityLabel>)";

	Label label(metadata_label, Format::ANY);
	EXPECT_EQ(label.classification().name(), "UNCLASSIFIED");
}

TEST_F(NatoLabelTest, AcceptsLegacyConfidentialityLabelRoot) {
	static const char * legacy_label = R"(<ConfidentialityLabel xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">
<ConfidentialityInformation>
<PolicyIdentifier URI="urn:oid:1.3.26.1.3.1">NATO</PolicyIdentifier>
<Classification>UNCLASSIFIED</Classification>
</ConfidentialityInformation>
</ConfidentialityLabel>)";

	Label label(legacy_label, Format::ANY);
	EXPECT_EQ(label.classification().name(), "UNCLASSIFIED");
}

TEST_F(NatoLabelTest, RejectsCategoryWithIntegerValue) {
	// The base schema technically permits IntegerValue as a Category child
	// (a substitution-group artifact of GenericValue), but the spec text
	// only allows GenericValue; previously this was silently ignored (see
	// 4774-analysis.md section 3.8).
	static const char * bad_label = R"(<originatorConfidentialityLabel xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">
<ConfidentialityInformation>
<PolicyIdentifier URI="urn:oid:1.3.26.1.3.1">NATO</PolicyIdentifier>
<Classification>UNCLASSIFIED</Classification>
<Category TagName="Context" Type="PERMISSIVE">
<IntegerValue>1</IntegerValue>
</Category>
</ConfidentialityInformation>
</originatorConfidentialityLabel>)";
	EXPECT_THROW(Label(bad_label, Format::ANY), std::exception);
}

TEST_F(NatoLabelTest, RejectsCategoryWithBitStringValue) {
	static const char * bad_label = R"(<originatorConfidentialityLabel xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">
<ConfidentialityInformation>
<PolicyIdentifier URI="urn:oid:1.3.26.1.3.1">NATO</PolicyIdentifier>
<Classification>UNCLASSIFIED</Classification>
<Category TagName="Context" Type="PERMISSIVE">
<BitStringValue>10</BitStringValue>
</Category>
</ConfidentialityInformation>
</originatorConfidentialityLabel>)";
	EXPECT_THROW(Label(bad_label, Format::ANY), std::exception);
}

TEST_F(NatoLabelTest, RejectsWrongRootElement) {
	static const char * bad_label = R"(<notALabel xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">
<ConfidentialityInformation>
<PolicyIdentifier URI="urn:oid:1.3.26.1.3.1">NATO</PolicyIdentifier>
<Classification>UNCLASSIFIED</Classification>
</ConfidentialityInformation>
</notALabel>)";
	EXPECT_THROW(Label(bad_label, Format::ANY), std::exception);
}

class NatoClearanceTest : public ::testing::Test {
protected:
	void SetUp() override {
		std::istringstream in(nato_like_spif_xml);
		m_spif = m_site.load(in);
	}
	Site m_site;
	std::shared_ptr<Spif> m_spif;
};

TEST_F(NatoClearanceTest, ParsesConfidentialityClearance) {
	static const char * nato_clearance = R"(<ConfidentialityClearance xmlns="urn:nato:stanag:4774:confidentialityclearance:1:0">
<PolicyIdentifier xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0" URI="urn:oid:1.3.26.1.3.1">NATO</PolicyIdentifier>
<ClassificationList>
<Classification xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">UNCLASSIFIED</Classification>
<Classification xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">RESTRICTED</Classification>
</ClassificationList>
<Category xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0" Type="PERMISSIVE" TagName="Context">
<GenericValue>NATO</GenericValue>
</Category>
</ConfidentialityClearance>)";

	Clearance clearance(nato_clearance, Format::ANY);
	EXPECT_EQ(clearance.policy_id(), "1.3.26.1.3.1");

	auto tagSet = m_spif->tagSetLookupByName("Context");
	auto nato = tagSet->categoryLookup(TagType::permissive, "NATO");
	EXPECT_TRUE(clearance.hasCategory(nato));
}

TEST_F(NatoClearanceTest, RoundTripsThroughWriteXmlNato) {
	auto tagSet = m_spif->tagSetLookupByName("Context");
	auto nato = tagSet->categoryLookup(TagType::permissive, "NATO");

	Clearance clearance(m_spif);
	clearance.addClassification(1); // UNCLASSIFIED
	clearance.addClassification(2); // RESTRICTED
	clearance.addCategory(nato);

	std::string output;
	clearance.write(Format::NATO, output);
	EXPECT_NE(output.find("ConfidentialityClearance"), std::string::npos);

	Clearance reparsed(output, Format::ANY);
	EXPECT_TRUE(reparsed.hasCategory(nato));
}

TEST_F(NatoClearanceTest, ParsesAndRoundTripsConfidentialityMetadata) {
	Clearance clearance(m_spif);
	clearance.addClassification(1); // UNCLASSIFIED
	clearance.setCreationDateTime("2025-01-02T03:04:05Z");
	clearance.setOriginatorID("CN=Test Originator");
	clearance.setPrivacyMark("UK EYES ONLY");

	std::string output;
	clearance.write(Format::NATO, output);
	EXPECT_NE(output.find("<CreationDateTime"), std::string::npos);
	EXPECT_NE(output.find("<ReviewDateTime"), std::string::npos);
	EXPECT_NE(output.find("<OriginatorID"), std::string::npos);
	EXPECT_NE(output.find("<PrivacyMark"), std::string::npos);

	Clearance reparsed(output, Format::ANY);
	EXPECT_EQ(reparsed.creationDateTime(), "2025-01-02T03:04:05Z");
	EXPECT_FALSE(reparsed.reviewDateTime().empty()); // fabricated from creation time
	EXPECT_EQ(reparsed.originatorID(), "CN=Test Originator");
	EXPECT_EQ(reparsed.privacyMark(), "UK EYES ONLY");
}

TEST_F(NatoClearanceTest, RejectsCategoryWithIntegerValue) {
	// See the analogous NatoLabelTest.RejectsCategoryWithIntegerValue test;
	// Clearance::parse_xml_nato has the same GenericValue-only loop and
	// needed the same diagnostic (4774-analysis.md section 3.8).
	static const char * bad_clearance = R"(<ConfidentialityClearance xmlns="urn:nato:stanag:4774:confidentialityclearance:1:0">
<PolicyIdentifier xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0" URI="urn:oid:1.3.26.1.3.1">NATO</PolicyIdentifier>
<ClassificationList>
<Classification xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">UNCLASSIFIED</Classification>
</ClassificationList>
<Category xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0" Type="PERMISSIVE" TagName="Context">
<IntegerValue>1</IntegerValue>
</Category>
</ConfidentialityClearance>)";
	EXPECT_THROW(Clearance(bad_clearance, Format::ANY), std::exception);
}

TEST_F(NatoClearanceTest, RejectsCategoryWithBitStringValue) {
	static const char * bad_clearance = R"(<ConfidentialityClearance xmlns="urn:nato:stanag:4774:confidentialityclearance:1:0">
<PolicyIdentifier xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0" URI="urn:oid:1.3.26.1.3.1">NATO</PolicyIdentifier>
<ClassificationList>
<Classification xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0">UNCLASSIFIED</Classification>
</ClassificationList>
<Category xmlns="urn:nato:stanag:4774:confidentialitymetadatalabel:1:0" Type="PERMISSIVE" TagName="Context">
<BitStringValue>10</BitStringValue>
</Category>
</ConfidentialityClearance>)";
	EXPECT_THROW(Clearance(bad_clearance, Format::ANY), std::exception);
}
