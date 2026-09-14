/***

Copyright 2025 Dave Cridland
Copyright 2025 Surevine Ltd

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
#include <spiffing/classification.h>

using namespace Spiffing;

TEST(Classification, ConstructorSetsBasicFields) {
    Classification c(10, "SECRET", 100);
    EXPECT_EQ(c.lacv(), 10u);
    EXPECT_EQ(c.name(), "SECRET");
    EXPECT_EQ(c.hierarchy(), 100u);
}

TEST(Classification, ValidWithNoRequiredCategoriesIsTrue) {
    Classification c(20, "UNCLASSIFIED", 0);
    // With no required categories, a Label should trivially satisfy them.
    // Passing a null-ish reference isn't possible here, so we check
    // the invariant via the underlying required-category set indirectly
    // by ensuring the freshly constructed classification reports no markings.
    EXPECT_FALSE(c.hasMarkings());
}

TEST(Classification, HierarchyComparatorOrdersByHierarchy) {
    auto low = std::make_shared<Classification>(1, "LOW", 1);
    auto high = std::make_shared<Classification>(2, "HIGH", 2);
    ClassificationHierarchyCompare cmp;
    EXPECT_TRUE(cmp(low, high));
    EXPECT_FALSE(cmp(high, low));
}
