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

// Tests validating that the project's own reference NATO SPIF,
// test-data/nato-4774-policy.xml, loads correctly and that its classification
// and category (tag-set) value-domain items are resolvable, per
// 4774-analysis.md sections 3.4 and 3.5. Prior to this file, the only use of
// this fixture was via test-data/Makefile's BER round-trip rules; there was
// no direct unit-test coverage confirming its contents actually match the
// NATO value-domain items it is supposed to model (Context, Releasable To,
// Only, Additional Sensitivity, Administrative, Limited).
//
// This test reads the fixture from the filesystem, so (like the pre-existing
// SpifTest cases in test_spif.cc that load test-data/uk-demo.xml and
// test-data/food-policy.xml) it must be run with the repository root as the
// current working directory.

#include <gtest/gtest.h>
#include <spiffing/spif.h>
#include <spiffing/spiffing.h>
#include <spiffing/tagset.h>
#include <spiffing/tag.h>
#include <spiffing/category.h>
#include <spiffing/label.h>
#include <sstream>
#include <fstream>

using namespace Spiffing;

namespace {
std::string readFile(char const * path) {
	std::ifstream f(path);
	if (!f.good()) throw std::runtime_error(std::string("Cannot open ") + path);
	return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
}

class NatoPolicyTest : public ::testing::Test {
protected:
	void SetUp() override {
		std::string xml = readFile("test-data/nato-4774-policy.xml");
		m_spif = std::make_shared<Spif>(xml, Format::XML);
	}
	std::shared_ptr<Spif> m_spif;
};

TEST_F(NatoPolicyTest, LoadsAndExposesCoreClassifications) {
	// Sanity check that the policy itself, and its classification hierarchy,
	// load as expected before testing categories.
	EXPECT_EQ(m_spif->policy_id(), "1.3.26.1.3.1");
	auto unclassified = m_spif->classificationLookup("UNCLASSIFIED");
	auto topSecret = m_spif->classificationLookup("TOP SECRET");
	EXPECT_LT(unclassified->hierarchy(), topSecret->hierarchy());
}

TEST_F(NatoPolicyTest, ContextTagSetResolves) {
	// urn:oid:1.3.26.1.4.4 - used directly by the NATO XML label/clearance
	// Category/@TagName="Context" examples elsewhere in this test suite.
	auto ts = m_spif->tagSetLookupByName("Context");
	ASSERT_NE(ts, nullptr);
	EXPECT_EQ(ts->id(), "1.3.26.1.4.4");
	auto nato = ts->categoryLookup(TagType::permissive, "NATO");
	ASSERT_NE(nato, nullptr);
	EXPECT_EQ(nato->name(), "NATO");
}

TEST_F(NatoPolicyTest, ReleasableToTagSetResolves) {
	// OID 1.3.26.1.4.2; "enumerated"/"permissive" tags are folded into
	// TagType::permissive by TagSet::addCategory.
	auto ts = m_spif->tagSetLookupByName("Releasable To");
	ASSERT_NE(ts, nullptr);
	EXPECT_EQ(ts->id(), "1.3.26.1.4.2");
	auto afg = ts->categoryLookup(TagType::permissive, "AFG");
	EXPECT_EQ(afg->name(), "AFG");
}

TEST_F(NatoPolicyTest, OnlyTagSetResolves) {
	// OID 1.3.26.1.4.5.
	auto ts = m_spif->tagSetLookupByName("Only");
	ASSERT_NE(ts, nullptr);
	EXPECT_EQ(ts->id(), "1.3.26.1.4.5");
	auto alb = ts->categoryLookup(TagType::permissive, "ALB");
	EXPECT_EQ(alb->name(), "ALB");
}

TEST_F(NatoPolicyTest, AdditionalSensitivityTagSetResolves) {
	// OID 1.3.26.1.4.1 - the "Special Category Designators" value domain
	// referred to by 4774-analysis.md section 3.4.
	auto ts = m_spif->tagSetLookupByName("Additional Sensitivity");
	ASSERT_NE(ts, nullptr);
	EXPECT_EQ(ts->id(), "1.3.26.1.4.1");
	auto atomal = ts->categoryLookup(TagType::restrictive, "ATOMAL");
	EXPECT_EQ(atomal->name(), "ATOMAL");
}

TEST_F(NatoPolicyTest, AdministrativeTagSetResolves) {
	// OID 1.3.26.1.4.3; "tagType7" (bit-set attributes) tags are modelled as
	// TagType::informative.
	auto ts = m_spif->tagSetLookupByName("Administrative");
	ASSERT_NE(ts, nullptr);
	EXPECT_EQ(ts->id(), "1.3.26.1.4.3");
	auto staff = ts->categoryLookup(TagType::informative, "STAFF");
	EXPECT_EQ(staff->name(), "STAFF");
}

TEST_F(NatoPolicyTest, LimitedTagSetResolves) {
	// OID 1.3.26.1.4.6 (see 4774-analysis.md section 3.5). This tag set did
	// not exist in the fixture at all prior to this change - added alongside
	// this test, modelled identically to Administrative (tagType7/
	// bitSetAttributes, i.e. TagType::informative).
	auto ts = m_spif->tagSetLookupByName("Limited");
	ASSERT_NE(ts, nullptr);
	EXPECT_EQ(ts->id(), "1.3.26.1.4.6");
	auto exercise = ts->categoryLookup(TagType::informative, "EXERCISE");
	EXPECT_EQ(exercise->name(), "EXERCISE");
}

// Exercises the Limited tag set end-to-end through a NATO XML label, using
// the real reference SPIF (rather than the small inline stand-in used by
// NatoLabelTest in test_nato.cc), to confirm Limited works through
// Label::parse_xml_nato/write_xml_nato, not merely through the generic SPIF
// category machinery tested above.
class NatoPolicyLimitedLabelTest : public ::testing::Test {
protected:
	void SetUp() override {
		std::string xml = readFile("test-data/nato-4774-policy.xml");
		std::istringstream in(xml);
		m_spif = m_site.load(in);
	}
	Site m_site;
	std::shared_ptr<Spif> m_spif;
};

TEST_F(NatoPolicyLimitedLabelTest, RoundTripsLabelWithLimitedCategory) {
	auto cls = m_spif->classificationLookup("UNCLASSIFIED");
	auto tagSet = m_spif->tagSetLookupByName("Limited");
	auto exercise = tagSet->categoryLookup(TagType::informative, "EXERCISE");

	Label label(m_spif, cls->lacv());
	label.addCategory(exercise);

	std::string output;
	label.write(Format::NATO, output);
	EXPECT_NE(output.find(R"(TagName="Limited")"), std::string::npos);
	EXPECT_NE(output.find(R"(URI="urn:oid:1.3.26.1.4.6")"), std::string::npos);

	Label reparsed(output, Format::ANY);
	EXPECT_EQ(reparsed.classification().name(), "UNCLASSIFIED");
	EXPECT_TRUE(reparsed.hasCategory(exercise));
}
