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
#include <spiffing/lacv.h>

using namespace Spiffing;

TEST(Lacv, DefaultIsZero) {
    Lacv l;
    EXPECT_EQ(l % 10, 0u);
    EXPECT_EQ(l / 10, 0u);
}

TEST(Lacv, EqualityAndInequality) {
    Lacv a(42);
    Lacv b(42);
    Lacv c(43);
    EXPECT_EQ(a, b);
    EXPECT_NE(a, c);
}

TEST(Lacv, OrderingIsConsistent) {
    Lacv a(5);
    Lacv b(5);
    EXPECT_FALSE(a < b);
    EXPECT_FALSE(b < a);
}

TEST(Lacv, ModuloAndDivision) {
    Lacv l(107);
    EXPECT_EQ(l % 10, 7u);
    EXPECT_EQ(l / 10, 10u);
}

TEST(Lacv, ToStringRoundTripsThroughParse) {
    Lacv original(99);
    std::string const & str = original.toString();
    Lacv parsed = Lacv::parse(str);
    EXPECT_EQ(original, parsed);
}
