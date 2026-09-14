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

#include <gtest/gtest.h>
#include <spiffing/spif.h>
#include <spiffing/label.h>
#include <spiffing/classification.h>
#include <spiffing/tagset.h>
#include <spiffing/tag.h>
#include <spiffing/category.h>
#include <fstream>

using namespace Spiffing;

static const char * food_spif_xml = R"(<SPIF>
	<securityPolicyId name="Food" id="1.2.826.0.1.6726289.0.0"/>
	<securityClassifications>
		<securityClassification name="Freely Available" color="#DFDFDF" lacv="50" hierarchy="0" obsolete="false"/>
		<securityClassification name="Commodity" color="white" lacv="51" hierarchy="1" obsolete="false"/>
		<securityClassification name="Luxury" color="red" lacv="52" hierarchy="2" obsolete="false">
			<requiredCategory operation="oneOrMore">
				<categoryGroup tagSetRef="Taste Sensations" tagType="permissive" lacv="3"/>
				<categoryGroup tagSetRef="Taste Sensations" tagType="permissive" lacv="5"/>
				<categoryGroup tagSetRef="Taste Sensations" tagType="permissive" lacv="6"/>
			</requiredCategory>
		</securityClassification>
		<securityClassification name="Ambrosia" color="gold" lacv="53" hierarchy="3" obsolete="false"/>
	</securityClassifications>
	<securityCategoryTagSets>
		<securityCategoryTagSet name="Taste Sensations" id="1.2.826.0.1.6726289.0.0.1">
			<securityCategoryTag name="Flavour" tagType="permissive">
				<tagCategory name="Sweet" lacv="3"/>
				<tagCategory name="Salty" lacv="4"/>
				<tagCategory name="Meaty" lacv="5"/>
				<tagCategory name="Chocolate" lacv="6">
					<excludedClass>Commodity</excludedClass>
					<excludedClass>Ambrosia</excludedClass>
				</tagCategory>
			</securityCategoryTag>
		</securityCategoryTagSet>
	</securityCategoryTagSets>
</SPIF>)";

class LabelValidationTest : public ::testing::Test {
protected:
    void SetUp() override {
        m_spif = std::make_shared<Spif>(food_spif_xml, Format::XML);
    }

    std::shared_ptr<Spif> m_spif;
};

TEST_F(LabelValidationTest, ProactiveValidationChecks) {
    auto commodity = m_spif->classificationLookup(51); // Commodity
    auto luxury = m_spif->classificationLookup(52);    // Luxury (requires Sweet, Meaty, or Chocolate)
    auto tasteTagSet = m_spif->tagSetLookupByName("Taste Sensations");
    auto sweet = tasteTagSet->categoryLookup(TagType::permissive, "Sweet");
    auto chocolate = tasteTagSet->categoryLookup(TagType::permissive, "Chocolate"); // excludes Commodity

    Label label(m_spif, 51); // Commodity
    EXPECT_TRUE(label.valid());

    // Commodity cannot set Luxury because Luxury requires a category
    EXPECT_FALSE(label.canSetClassification(*luxury));
    EXPECT_FALSE(label.canSetClassification(luxury));

    // Checking required / missing categories for Luxury
    auto reqs = label.requiredCategoriesFor(*luxury);
    EXPECT_FALSE(reqs.empty());
    auto missing = label.missingCategoriesFor(*luxury);
    EXPECT_TRUE(missing.count(sweet));
    EXPECT_TRUE(missing.count(chocolate));

    // Cannot add Chocolate to Commodity because Chocolate excludes Commodity classification
    EXPECT_FALSE(label.canAddCategory(*chocolate));
    EXPECT_FALSE(label.canAddCategory(chocolate));

    // Can add Sweet to Commodity
    EXPECT_TRUE(label.canAddCategory(*sweet));
    EXPECT_TRUE(label.canAddCategory(sweet));

    // Add Sweet category
    label.addCategory(sweet);
    EXPECT_TRUE(label.valid());

    // Now Luxury's required category condition is met
    EXPECT_TRUE(label.canSetClassification(*luxury));
    auto missingAfter = label.missingCategoriesFor(*luxury);
    EXPECT_FALSE(missingAfter.count(sweet));
}

TEST_F(LabelValidationTest, ConstructWithDefaultClassification) {
    Label label(m_spif);
    EXPECT_EQ(label.classification().name(), "Freely Available");
    EXPECT_EQ(label.classification().lacv(), 50);
    EXPECT_EQ(label.classification().hierarchy(), 0u);
    EXPECT_TRUE(label.valid());
}

TEST_F(LabelValidationTest, MutationSymmetrySetClassificationAndRemoveCategory) {
    auto freelyAvailable = m_spif->classificationLookup(50);
    auto commodity = m_spif->classificationLookup(51);
    auto luxury = m_spif->classificationLookup(52);
    auto tasteTagSet = m_spif->tagSetLookupByName("Taste Sensations");
    auto sweet = tasteTagSet->categoryLookup(TagType::permissive, "Sweet");
    auto salty = tasteTagSet->categoryLookup(TagType::permissive, "Salty");

    Label label(m_spif, 50); // Freely Available
    EXPECT_EQ(label.classification().lacv(), 50);

    label.setClassification(*commodity);
    EXPECT_EQ(label.classification().lacv(), 51);

    label.setClassification(luxury);
    EXPECT_EQ(label.classification().lacv(), 52);

    label.setClassification(50);
    EXPECT_EQ(label.classification().lacv(), 50);

    label.addCategory(sweet);
    label.addCategory(salty);
    EXPECT_TRUE(label.hasCategory(sweet));
    EXPECT_TRUE(label.hasCategory(salty));
    EXPECT_EQ(label.categories().size(), 2u);

    label.removeCategory(*sweet);
    EXPECT_FALSE(label.hasCategory(sweet));
    EXPECT_TRUE(label.hasCategory(salty));
    EXPECT_EQ(label.categories().size(), 1u);

    label.removeCategory(salty);
    EXPECT_FALSE(label.hasCategory(salty));
    EXPECT_EQ(label.categories().size(), 0u);
}
