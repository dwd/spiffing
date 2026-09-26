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
#include <spiffing/tagset.h>
#include <spiffing/tag.h>
#include <spiffing/category.h>
#include <spiffing/clearance.h>
#include <fstream>

using namespace Spiffing;

static const char * sample_spif = R"(<SPIF xmlns="http://www.xmlspif.org/spif"
      creationDate="2015-09-24 09:23:00"
      rbacId="2.16.840.1.101.2.1.8.3"
      privilegeId="2.16.840.1.101.2.1.8.3"
      originatorDN="cn=Dave Cridland,o=Surevine,c=GB"
      schemaVersion="2.0"
      keyIdentifier="">
    <defaultSecurityPolicyId name="Default" id="1.1"/>
    <securityPolicyId name="TLP" id="1.2.826.0.1.6726289.0.2"/>
    <securityClassifications>
        <securityClassification name="RED" lacv="13" hierarchy="4" color="red"/>
        <securityClassification name="WHITE" lacv="10" hierarchy="1" color="white"/>
        <securityClassification name="AMBER" lacv="12" hierarchy="3" color="orange"/>
        <securityClassification name="GREEN" lacv="11" hierarchy="2" color="green"/>
    </securityClassifications>
    <securityCategoryTagSets>
        <securityCategoryTagSet name="TagSet1" id="1.2.826.0.1.6726289.0.2.1">
            <securityCategoryTag name="Tag1" tagType="permissive">
                <tagCategory name="Cat1" lacv="0"/>
            </securityCategoryTag>
        </securityCategoryTagSet>
        <securityCategoryTagSet name="TagSet2" id="1.2.826.0.1.6726289.0.2.2">
            <securityCategoryTag name="Tag2" tagType="restrictive">
                <tagCategory name="Cat2" lacv="0"/>
            </securityCategoryTag>
        </securityCategoryTagSet>
    </securityCategoryTagSets>
</SPIF>)";

TEST(SpifTest, ClassificationsEnumerationSortedByHierarchy) {
    Spif spif(sample_spif, Format::XML);
    auto classes = spif.classifications();
    ASSERT_EQ(classes.size(), 4u);
    EXPECT_EQ(classes[0]->name(), "WHITE");
    EXPECT_EQ(classes[0]->hierarchy(), 1u);
    EXPECT_EQ(classes[1]->name(), "GREEN");
    EXPECT_EQ(classes[1]->hierarchy(), 2u);
    EXPECT_EQ(classes[2]->name(), "AMBER");
    EXPECT_EQ(classes[2]->hierarchy(), 3u);
    EXPECT_EQ(classes[3]->name(), "RED");
    EXPECT_EQ(classes[3]->hierarchy(), 4u);
}

TEST(SpifTest, DefaultClassificationReturnsLowestHierarchy) {
    Spif spif(sample_spif, Format::XML);
    EXPECT_TRUE(spif.hasDefaultClassification());
    auto defCls = spif.defaultClassification();
    ASSERT_NE(defCls, nullptr);
    EXPECT_EQ(defCls->name(), "WHITE");
    EXPECT_EQ(defCls->hierarchy(), 1u);
}

TEST(SpifTest, TagSetsEnumeration) {
    Spif spif(sample_spif, Format::XML);
    auto tagsets = spif.tagSets();
    ASSERT_EQ(tagsets.size(), 2u);
    std::set<std::string> names;
    for (auto const & ts : tagsets) {
        names.insert(ts->name());
    }
    EXPECT_TRUE(names.count("TagSet1"));
    EXPECT_TRUE(names.count("TagSet2"));
}

TEST(SpifTest, TagSetTagsAndTagCategoriesEnumeration) {
    Spif spif(sample_spif, Format::XML);
    auto tagset = spif.tagSetLookupByName("TagSet1");
    ASSERT_NE(tagset, nullptr);
    auto tags = tagset->tags();
    ASSERT_EQ(tags.size(), 1u);
    EXPECT_EQ(tags[0]->name(), "Tag1");
    EXPECT_EQ(tags[0]->tagType(), TagType::permissive);

    auto categories = tags[0]->categories();
    ASSERT_EQ(categories.size(), 1u);
    EXPECT_EQ(categories[0]->name(), "Cat1");
    EXPECT_EQ(categories[0]->lacv(), 0);
}

static const char * multi_locale_spif = R"(<SPIF xmlns="http://www.xmlspif.org/spif"
      creationDate="2015-09-24 09:23:00"
      rbacId="2.16.840.1.101.2.1.8.3"
      privilegeId="2.16.840.1.101.2.1.8.3"
      originatorDN="cn=Dave Cridland,o=Surevine,c=GB"
      schemaVersion="2.0"
      keyIdentifier="">
    <defaultSecurityPolicyId name="Default" id="1.1"/>
    <securityPolicyId name="TLP" id="1.2.826.0.1.6726289.0.2"/>
    <securityClassifications>
        <securityClassification name="RED" lacv="13" hierarchy="4" color="red">
            <markingData xml:lang="en-GB" phrase="RED">
                <code>pageTopBottom</code>
            </markingData>
            <markingData xml:lang="fr-FR" phrase="ROUGE">
                <code>pageTopBottom</code>
            </markingData>
        </securityClassification>
    </securityClassifications>
    <securityCategoryTagSets>
        <securityCategoryTagSet name="TagSet1" id="1.2.826.0.1.6726289.0.2.1">
            <markingData xml:lang="fr-FR" phrase="Ensemble1">
                <code>pageTopBottom</code>
            </markingData>
            <securityCategoryTag name="Tag1" tagType="permissive">
                <markingData xml:lang="fr-FR" phrase="Balise1">
                    <code>pageTopBottom</code>
                </markingData>
                <tagCategory name="Cat1" lacv="0">
                    <markingData xml:lang="fr-FR" phrase="Categorie1">
                        <code>pageTopBottom</code>
                    </markingData>
                </tagCategory>
                <tagCategory name="Cat2" lacv="1"/>
            </securityCategoryTag>
        </securityCategoryTagSet>
    </securityCategoryTagSets>
    <markingQualifier code="pageTopBottom">
        <qualifier xml:lang="de-DE" markingQualifier="ACHTUNG: " qualifierCode="prefix"/>
    </markingQualifier>
</SPIF>)";

TEST(SpifTest, LocalesEnumeration) {
    Spif spif(multi_locale_spif, Format::XML);
    auto locales = spif.locales();
    EXPECT_TRUE(locales.count("en-GB"));
    EXPECT_TRUE(locales.count("fr-FR"));
    EXPECT_TRUE(locales.count("de-DE"));
}

TEST(SpifTest, LocalizedDisplayNames) {
    Spif spif(multi_locale_spif, Format::XML);
    auto red = spif.classificationLookup(13);
    EXPECT_EQ(red->displayName("en-GB"), "RED");
    EXPECT_EQ(red->displayName("fr-FR"), "ROUGE");
    EXPECT_EQ(red->displayName("de-DE"), "RED"); // fallback to name
    EXPECT_EQ(red->displayMarking("fr-FR"), "ROUGE");

    auto tagset = spif.tagSetLookupByName("TagSet1");
    EXPECT_EQ(tagset->displayName("fr-FR"), "Ensemble1");
    EXPECT_EQ(tagset->displayName("en-GB"), "TagSet1"); // fallback

    auto tag = tagset->tags()[0];
    EXPECT_EQ(tag->displayName("fr-FR"), "Balise1");
    EXPECT_EQ(tag->displayName("en-GB"), "Tag1"); // fallback

    auto cat1 = tag->categories()[0];
    EXPECT_EQ(cat1->displayName("fr-FR"), "Categorie1");
    EXPECT_EQ(cat1->displayName("en-GB"), "Cat1"); // fallback

    auto cat2 = tag->categories()[1];
    EXPECT_EQ(cat2->displayName("fr-FR"), "Cat2"); // no marking, fallback to name
}

TEST(SpifTest, XmlSpifExportAndRoundtripUkDemo) {
    std::ifstream f("test-data/uk-demo.xml");
    ASSERT_TRUE(f.good());
    std::string xml((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

    Spif spif1(xml, Format::XML);
    EXPECT_EQ(spif1.name(), "UK");
    EXPECT_EQ(spif1.policy_id(), "1.2.826.0.1.6726289.0.4");
    EXPECT_EQ(spif1.schemaVersion(), "2.0");
    EXPECT_EQ(spif1.creationDate(), "2015-11-11 09:23:00");
    EXPECT_EQ(spif1.originatorDN(), "cn=Dave Cridland,o=Surevine,c=GB");
    EXPECT_EQ(spif1.defaultSecurityPolicyName(), "Default");
    EXPECT_EQ(spif1.defaultSecurityPolicyId(), "1.1");
    EXPECT_EQ(spif1.equivalentPolicies().size(), 3u);

    auto offCls = spif1.classificationLookup(10);
    ASSERT_NE(offCls, nullptr);
    EXPECT_EQ(offCls->name(), "OFFICIAL");
    EXPECT_EQ(offCls->fgcolour(), "#AAAAFF");
    EXPECT_EQ(offCls->equivEncrypt().size(), 3u);

    auto sensTs = spif1.tagSetLookupByName("Sensitive Descriptors");
    ASSERT_NE(sensTs, nullptr);
    auto infoTag = sensTs->tags()[0];
    EXPECT_TRUE(infoTag->singleSelection());
    EXPECT_EQ(infoTag->informativeEncoding(), InformativeEncoding::bitSet);

    std::string exportedXml;
    spif1.write(Format::XML, exportedXml);
    EXPECT_FALSE(exportedXml.empty());

    // Reparse the exported XML
    Spif spif2(exportedXml, Format::XML);
    EXPECT_EQ(spif2.name(), spif1.name());
    EXPECT_EQ(spif2.policy_id(), spif1.policy_id());
    EXPECT_EQ(spif2.schemaVersion(), spif1.schemaVersion());
    EXPECT_EQ(spif2.creationDate(), spif1.creationDate());
    EXPECT_EQ(spif2.originatorDN(), spif1.originatorDN());
    EXPECT_EQ(spif2.defaultSecurityPolicyName(), spif1.defaultSecurityPolicyName());
    EXPECT_EQ(spif2.defaultSecurityPolicyId(), spif1.defaultSecurityPolicyId());
    EXPECT_EQ(spif2.equivalentPolicies().size(), spif1.equivalentPolicies().size());

    EXPECT_EQ(spif2.classifications().size(), spif1.classifications().size());
    for (size_t i = 0; i < spif1.classifications().size(); ++i) {
        auto c1 = spif1.classifications()[i];
        auto c2 = spif2.classifications()[i];
        EXPECT_EQ(c1->name(), c2->name());
        EXPECT_EQ(c1->lacv(), c2->lacv());
        EXPECT_EQ(c1->hierarchy(), c2->hierarchy());
        EXPECT_EQ(c1->fgcolour(), c2->fgcolour());
        EXPECT_EQ(c1->obsolete(), c2->obsolete());
        EXPECT_EQ(c1->equivEncrypt().size(), c2->equivEncrypt().size());
    }

    EXPECT_EQ(spif2.tagSets().size(), spif1.tagSets().size());
    for (auto const & ts1 : spif1.tagSets()) {
        auto ts2 = spif2.tagSetLookupByName(ts1->name());
        ASSERT_NE(ts2, nullptr);
        EXPECT_EQ(ts1->id(), ts2->id());
        EXPECT_EQ(ts1->tags().size(), ts2->tags().size());
        for (size_t t = 0; t < ts1->tags().size(); ++t) {
            auto tag1 = ts1->tags()[t];
            auto tag2 = ts2->tags()[t];
            EXPECT_EQ(tag1->name(), tag2->name());
            EXPECT_EQ(tag1->tagType(), tag2->tagType());
            EXPECT_EQ(tag1->singleSelection(), tag2->singleSelection());
            EXPECT_EQ(tag1->informativeEncoding(), tag2->informativeEncoding());
            EXPECT_EQ(tag1->categories().size(), tag2->categories().size());
            for (size_t c = 0; c < tag1->categories().size(); ++c) {
                auto cat1 = tag1->categories()[c];
                auto cat2 = tag2->categories()[c];
                EXPECT_EQ(cat1->name(), cat2->name());
                EXPECT_EQ(cat1->lacv(), cat2->lacv());
                EXPECT_EQ(cat1->obsolete(), cat2->obsolete());
                EXPECT_EQ(cat1->excludedClasses().size(), cat2->excludedClasses().size());
            }
        }
    }
}

TEST(SpifTest, XmlSpifRoundtripFoodPolicy) {
    std::ifstream f("test-data/food-policy.xml");
    ASSERT_TRUE(f.good());
    std::string xml((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

    Spif spif1(xml, Format::XML);
    std::string exportedXml;
    spif1.write(Format::XML, exportedXml);

    Spif spif2(exportedXml, Format::XML);
    EXPECT_EQ(spif2.name(), spif1.name());
    EXPECT_EQ(spif2.policy_id(), spif1.policy_id());
    EXPECT_EQ(spif2.classifications().size(), spif1.classifications().size());
    EXPECT_EQ(spif2.tagSets().size(), spif1.tagSets().size());

    // Check that requiredCategory and excludedClass constraints roundtrip properly
    auto luxury1 = spif1.classificationLookup(52);
    auto luxury2 = spif2.classificationLookup(52);
    EXPECT_EQ(luxury1->requiredCategoryGroups().size(), luxury2->requiredCategoryGroups().size());
    EXPECT_EQ(luxury1->requiredCategories().size(), luxury2->requiredCategories().size());

    auto tasteTs1 = spif1.tagSetLookupByName("Taste Sensations");
    auto choc1 = tasteTs1->categoryLookup(TagType::permissive, "Chocolate");
    auto tasteTs2 = spif2.tagSetLookupByName("Taste Sensations");
    auto choc2 = tasteTs2->categoryLookup(TagType::permissive, "Chocolate");
    EXPECT_EQ(choc1->excludedClasses().size(), choc2->excludedClasses().size());
}

TEST(SpifTest, XmlSpifFilteredByClearance_RestrictiveOmission) {
    auto spif = std::make_shared<Spif>(sample_spif, Format::XML);
    // Clearance with WHITE (10) and Cat1 (permissive), but without Cat2 (restrictive)
    Clearance clr(spif);
    clr.addClassification(10);
    auto cat1 = spif->tagSetLookupByName("TagSet1")->categoryLookup(TagType::permissive, "Cat1");
    clr.addCategory(cat1);

    std::string outXml;
    spif->write(Format::XML, outXml, clr);

    Spif filteredSpif(outXml, Format::XML);
    // TagSet1 (permissive Cat1) should be present
    EXPECT_EQ(filteredSpif.tagSets().size(), 1u);
    EXPECT_NO_THROW((void)filteredSpif.tagSetLookupByName("TagSet1"));
    // TagSet2 (restrictive Cat2) should be elided
    EXPECT_THROW((void)filteredSpif.tagSetLookupByName("TagSet2"), std::exception);
}

TEST(SpifTest, XmlSpifFilteredByClearance_PermissiveIncludedInFull) {
    std::ifstream f("test-data/uk-demo.xml");
    ASSERT_TRUE(f.good());
    std::string xml((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    auto spif = std::make_shared<Spif>(xml, Format::XML);

    // Clearance with SECRET (4) and only UK (permissive lacv 0) from National Caveats
    Clearance clr(spif);
    clr.addClassification(4);
    auto ukCat = spif->tagSetLookupByName("National Caveats")->categoryLookup(TagType::permissive, "UK");
    clr.addCategory(ukCat);

    std::string outXml;
    spif->write(Format::XML, outXml, clr);

    Spif filteredSpif(outXml, Format::XML);
    auto ts = filteredSpif.tagSetLookupByName("National Caveats");
    ASSERT_NE(ts, nullptr);
    auto tag = ts->tags()[0];
    EXPECT_EQ(tag->name(), "Eyes Only");
    // All 4 permissive categories (UK, US, NATO, EU) should be included in full
    EXPECT_EQ(tag->categories().size(), 4u);
}

TEST(SpifTest, XmlSpifFilteredByClearance_ExcludedClassElision) {
    std::ifstream f("test-data/uk-demo.xml");
    ASSERT_TRUE(f.good());
    std::string xml((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    auto spif = std::make_shared<Spif>(xml, Format::XML);

    // Eyes Only categories (UK, US, NATO, EU) exclude OFFICIAL (10).
    // Clearance with ONLY OFFICIAL (10) and UK category.
    Clearance clr(spif);
    clr.addClassification(10);
    auto ukCat = spif->tagSetLookupByName("National Caveats")->categoryLookup(TagType::permissive, "UK");
    clr.addCategory(ukCat);

    std::string outXml;
    spif->write(Format::XML, outXml, clr);

    Spif filteredSpif(outXml, Format::XML);
    // National Caveats should be completely elided because all its categories exclude OFFICIAL
    EXPECT_THROW((void)filteredSpif.tagSetLookupByName("National Caveats"), std::exception);
}

TEST(SpifTest, XmlSpifFilteredByClearance_RequiredCategoryCascadeElision) {
    std::ifstream f("test-data/uk-demo.xml");
    ASSERT_TRUE(f.good());
    std::string xml((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    auto spif = std::make_shared<Spif>(xml, Format::XML);

    // SENSITIVE (restrictive) is required by COMMERCIAL, PERSONAL, and LOCSEN.
    // SENSITIVE excludes SECRET (4) and TOP SECRET (5).
    // If clearance has SECRET (4) and SENSITIVE in clearance:
    // SENSITIVE is elided due to excludedClass SECRET.
    // Consequently COMMERCIAL, PERSONAL, and LOCSEN should also be elided.
    Clearance clr(spif);
    clr.addClassification(4);
    auto sensCat = spif->tagSetLookupByName("Sensitive")->categoryLookup(TagType::restrictive, "SENSITIVE");
    clr.addCategory(sensCat);

    std::string outXml;
    spif->write(Format::XML, outXml, clr);

    Spif filteredSpif(outXml, Format::XML);
    // Sensitive and Sensitive Descriptors should both be elided
    EXPECT_THROW((void)filteredSpif.tagSetLookupByName("Sensitive"), std::exception);
    EXPECT_THROW((void)filteredSpif.tagSetLookupByName("Sensitive Descriptors"), std::exception);
    // Informative Codewords (DYNAMO) has no excluded classes or required categories, so it remains
    auto cwTs = filteredSpif.tagSetLookupByName("Codewords");
    ASSERT_NE(cwTs, nullptr);
    EXPECT_EQ(cwTs->tags().size(), 1u);
    EXPECT_EQ(cwTs->tags()[0]->name(), "Informative Codewords");
}

TEST(SpifTest, XmlSpifFilteredByClearance_RetainRequiredWhenPrerequisitePresent) {
    std::ifstream f("test-data/uk-demo.xml");
    ASSERT_TRUE(f.good());
    std::string xml((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    auto spif = std::make_shared<Spif>(xml, Format::XML);

    // Clearance with OFFICIAL (10) and SENSITIVE (restrictive):
    // OFFICIAL is not excluded by SENSITIVE.
    // SENSITIVE is restrictive and present in clearance -> SENSITIVE is retained.
    // COMMERCIAL and PERSONAL require SENSITIVE -> retained.
    // LOCSEN (restrictive) is not in clearance -> LOCSEN elided.
    Clearance clr(spif);
    clr.addClassification(10);
    auto sensCat = spif->tagSetLookupByName("Sensitive")->categoryLookup(TagType::restrictive, "SENSITIVE");
    clr.addCategory(sensCat);

    std::string outXml;
    spif->write(Format::XML, outXml, clr);

    Spif filteredSpif(outXml, Format::XML);
    auto sensTs = filteredSpif.tagSetLookupByName("Sensitive");
    ASSERT_NE(sensTs, nullptr);
    EXPECT_EQ(sensTs->tags().size(), 1u);
    EXPECT_EQ(sensTs->tags()[0]->categories().size(), 1u);
    EXPECT_EQ(sensTs->tags()[0]->categories()[0]->name(), "SENSITIVE");

    auto descTs = filteredSpif.tagSetLookupByName("Sensitive Descriptors");
    ASSERT_NE(descTs, nullptr);
    ASSERT_EQ(descTs->tags().size(), 1u);
    EXPECT_EQ(descTs->tags()[0]->name(), "Informative Sensitive Descriptors");
    EXPECT_EQ(descTs->tags()[0]->categories().size(), 2u);
}
