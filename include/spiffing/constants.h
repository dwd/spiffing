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

#ifndef SPIFFING_CONST_H
#define SPIFFING_CONST_H
#include <string>
#include <string_view>
#include <cctype>
#include <algorithm>
#include <utility>

namespace Spiffing {
	// The base security-label specification requires policy, classification
	// and category tag/value names to be compared case-insensitively. This
	// comparator is used as the ordering (and hence lookup equivalence) for
	// std::map keys holding such names, e.g. Spif::m_classnames and
	// TagSet::m_catnames, so that e.g. "UNCLASSIFIED" and "Unclassified"
	// resolve to the same entry. It is ASCII-only, which matches the ASCII
	// value domains used by every supported policy format.
	struct CaseInsensitiveLess {
		static int to_lower(unsigned char c) {
			return std::tolower(c);
		}
		bool operator()(std::string const & a, std::string const & b) const {
			return std::lexicographical_compare(
					a.begin(), a.end(), b.begin(), b.end(),
					[](unsigned char l, unsigned char r) {
						return to_lower(l) < to_lower(r);
					});
		}
	};
	enum class Format {
		BER,		// X.841 syntax.
		DER = BER,		// Equal to BER.
		XML,		// Namespaced XML, "spiffy" debug format by default.
		NATO,		// ADaTP 4774 - Confidentiality Label
		// MBM,		// ADaTP 4778 - Metadata Binding Mechanism
		ANY			// Try to guess.
	};
 	enum class TagType {
      restrictive,
      enumeratedPermissive,
      enumeratedRestrictive,
      permissive,
      informative
  };
	// As CaseInsensitiveLess, but for the (TagType, name) keys used by
	// TagSet::m_catnames (category tag names/values are also required to be
	// compared case-insensitively).
	struct CaseInsensitivePairLess {
		bool operator()(std::pair<TagType, std::string> const & a, std::pair<TagType, std::string> const & b) const {
			if (a.first != b.first) return a.first < b.first;
			return CaseInsensitiveLess{}(a.second, b.second);
		}
	};
	enum class InformativeEncoding {
		notApplicable,
		enumerated,
		bitSet
	};
	enum class EnumeratedEncoding {
		notApplicable,
		permissive,
		restrictive
	};
	typedef unsigned long lacv_t;
	enum class OperationType {
		onlyOne,
		oneOrMore,
		all
	};
	typedef enum MarkingCode {
		pageTop = 1 << 0,
		pageBottom = 1 << 1,
		documentEnd = 1 << 2,
		noNameDisplay = 1 << 3,
		noMarkingDisplay = 1 << 4,
		documentStart = 1 << 5,
		suppressClassName = 1 << 6,
		replacePolicy = 1 << 7
	} MarkingCode;
	class Classification;
	class Label;
	class Clearance;
	class Spif;
	class TagSet;
	class Tag;
	class Category;
	class CategoryRef;
	class Lacv;
	class Marking;
	class Markings;
	class CategoryData;
	class CategoryGroup;
	class EquivClassification;
	class EquivCat;

    // OID constants
    struct OID {
        // RBAC / Privilege identifiers
        static std::string const NATO; // ACP-145(A)
		static std::string const MISSI;
		static std::string const SSLPrivilege;

        // ACP-145(A) types
		static std::string const NATO_RestrictiveBitmap;
		static std::string const NATO_PermissiveBitmap;
		static std::string const NATO_EnumeratedPermissive;
		static std::string const NATO_EnumeratedRestrictive;
		static std::string const NATO_Informative;
    };
}

#define MAYBE_NULL(x) if (!x)

#endif
