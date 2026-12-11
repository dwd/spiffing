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

#ifndef SPIFFING_LABEL_H
#define SPIFFING_LABEL_H

#include <string>
#include <spiffing/constants.h>
#include <spiffing/categoryref.h>
#include <memory>
#include <set>

namespace Spiffing {
	class Label {
	public:
		Label(std::string const & label, Format fmt);
		Label(std::shared_ptr<Spif> const & policy);
		Label(std::shared_ptr<Spif> const & policy, lacv_t cls);
		void parse(std::string const & label, Format fmt);
		void write(Format fmt, std::string & output) const;

		Classification const & classification() const {
			return *m_class;
		}
		std::string const & policy_id() const {
			return m_policy_id;
		}
		// ADatP-4774 confidentiality metadata. These are only read/written by the
		// NATO (ADatP-4774) XML format (parse_xml_nato/write_xml_nato); other
		// formats (debug XML, BER/DER) neither read nor write them, so a label
		// round-tripped through those formats will silently lose this metadata.
		std::string const & creationDateTime() const {
			return m_creation_date_time;
		}
		std::string const & reviewDateTime() const {
			return m_review_date_time;
		}
		std::string const & originatorID() const {
			return m_originator_id;
		}
		std::string const & privacyMark() const {
			return m_privacy_mark;
		}
		void setCreationDateTime(std::string const & v) {
			m_creation_date_time = v;
		}
		void setReviewDateTime(std::string const & v) {
			m_review_date_time = v;
		}
		void setOriginatorID(std::string const & v) {
			m_originator_id = v;
		}
		void setPrivacyMark(std::string const & v) {
			m_privacy_mark = v;
		}
		std::set<CategoryRef> const & categories() const {
			return m_cats;
		}
		bool hasCategory(CategoryRef const & c) const;
		Spif const & policy() const {
			return *m_policy;
		}

		[[nodiscard]] bool valid() const;
		[[nodiscard]] bool canSetClassification(Classification const & cls) const;
		[[nodiscard]] bool canSetClassification(std::shared_ptr<Classification> const & cls) const;
		[[nodiscard]] bool canAddCategory(Category const & cat) const;
		[[nodiscard]] bool canAddCategory(std::shared_ptr<Category> const & cat) const;
		[[nodiscard]] bool canAddCategory(CategoryRef const & cat) const;

		[[nodiscard]] std::set<CategoryRef> requiredCategoriesFor(Classification const & cls) const;
		[[nodiscard]] std::set<CategoryRef> requiredCategoriesFor(std::shared_ptr<Classification> const & cls) const;
		[[nodiscard]] std::set<CategoryRef> missingCategoriesFor(Classification const & cls) const;
		[[nodiscard]] std::set<CategoryRef> missingCategoriesFor(std::shared_ptr<Classification> const & cls) const;

		void addCategory(std::shared_ptr<Category> const & cat);
		void removeCategory(Category const & cat);
		void removeCategory(std::shared_ptr<Category> const & cat);
		void removeCategory(CategoryRef const & cat);

		void setClassification(Classification const & cls);
		void setClassification(std::shared_ptr<Classification> const & cls);
		void setClassification(lacv_t cls);

		std::unique_ptr<Label> encrypt(std::string_view const & policy_id) const;
	private:
		void parse_ber(std::string const & label);
		void parse_xml(std::string const & label);
		void parse_xml_debug(std::string const & label);
		void parse_xml_nato(std::string const & label);
		void parse_any(std::string const & label);

		void write_ber(std::string &) const;
		void write_xml_debug(std::string &) const;
		void write_xml_nato(std::string &) const;

		std::shared_ptr<Spif> m_policy;
		std::string m_policy_id;
		std::shared_ptr<Classification> m_class;
		std::set<CategoryRef> m_cats;
		std::string m_creation_date_time;
		std::string m_review_date_time;
		std::string m_originator_id;
		std::string m_privacy_mark;
	};
}

#endif
