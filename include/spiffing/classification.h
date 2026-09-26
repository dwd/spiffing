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

#ifndef SPIFFING_CLASS_H
#define SPIFFING_CLASS_H

#include <spiffing/constants.h>
#include <spiffing/markings.h>
#include <spiffing/equivclass.h>
#include <string>
#include <set>
#include <map>
#include <memory>

namespace Spiffing {
	class Classification {
	public:
		Classification(lacv_t lacv, std::string_view const & name, unsigned long hierarchy, bool obsolete=false);

		lacv_t lacv() const {
			return m_lacv;
		}
		std::string const & name() const {
			return m_name;
		}
		[[nodiscard]] std::string displayName(std::string const & langTag = "") const;
		[[nodiscard]] std::string displayMarking(std::string const & langTag = "") const {
			return displayName(langTag);
		}
		void addRequiredCategory(std::unique_ptr<CategoryGroup> && reqCats);
		void compile(Spif const &);
		[[nodiscard]] bool valid(Label const &) const;
		[[nodiscard]] std::set<CategoryRef> requiredCategories() const;

		[[nodiscard]] bool hasMarkings() const {
			return m_markings != nullptr;
		}
		[[nodiscard]] Markings const & markings() const {
			return *m_markings;
		}
		void markings(std::unique_ptr<Markings> && m) {
			m_markings = std::move(m);
		}
		[[nodiscard]] std::string const & fgcolour() const {
			return m_fgcolour;
		}
		std::string const & fgcolour(std::string_view const & c) {
			m_fgcolour = c;
			return m_fgcolour;
		}

		void equivEncrypt(std::shared_ptr<EquivClassification> const & equiv);
		void equivDecrypt(std::shared_ptr<EquivClassification> const & equiv);
		[[nodiscard]] std::unique_ptr<Label> encrypt(Label const &, std::string_view const &) const;
		// [[nodiscard]] std::unique_ptr<Label> decrypt(Label const &) const;

		[[nodiscard]] unsigned long hierarchy() const {
			return m_hierarchy;
		}
		[[nodiscard]] bool obsolete() const {
			return m_obsolete;
		}
		void obsolete(bool o) {
			m_obsolete = o;
		}
		[[nodiscard]] std::set<std::unique_ptr<CategoryGroup>> const & requiredCategoryGroups() const {
			return m_reqCats;
		}
		[[nodiscard]] std::map<std::string, std::shared_ptr<EquivClassification>> const & equivEncrypt() const {
			return m_equivEncrypt;
		}
		[[nodiscard]] std::map<std::string, std::shared_ptr<EquivClassification>> const & equivDecrypt() const {
			return m_equivDecrypt;
		}
	private:
		lacv_t m_lacv;
		std::string const m_name;
		std::string m_fgcolour;
		unsigned long m_hierarchy;
		bool m_obsolete;
		std::set<std::unique_ptr<CategoryGroup>> m_reqCats;
		std::unique_ptr<Markings> m_markings;
		std::map<std::string, std::shared_ptr<EquivClassification>> m_equivEncrypt;
		std::map<std::string, std::shared_ptr<EquivClassification>> m_equivDecrypt;
	};

	struct ClassificationHierarchyCompare {
		bool operator() (std::shared_ptr<Classification> const & l, std::shared_ptr<Classification> const & r) const {
			return l->hierarchy() < r->hierarchy();
		}
	};
}

#endif
