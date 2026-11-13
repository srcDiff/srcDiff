// SPDX-License-Identifier: GPL-3.0-only
/**
 * @file construct.hpp
 *
 * @copyright Copyright (C) 2023-2024 SDML (www.srcDiff.org)
 *
 * This file is part of the srcDiff Infrastructure.
 */

#ifndef INCLUDED_CONSTRUCT_HPP
#define INCLUDED_CONSTRUCT_HPP

#include <output_stream.hpp>
#include <operation.hpp>
#include <nodes.hpp>
#include <construct_utils.hpp>

#include <nest/rule_checker.hpp>
#include <convert/rule_checker.hpp>

#include <measurer.hpp>

#include <optional>
#include <cstdint>
#include <vector>
#include <memory>
#include <span>

class construct {

public:

    typedef std::vector<std::shared_ptr<const construct>> construct_list;
    typedef std::span<const std::shared_ptr<const construct>> construct_list_view;

    typedef std::function<bool (std::size_t& node_pos, const srcML::nodes& node_list, const void * context)> construct_filter;

    static bool is_non_white_space(std::size_t& node_pos, const srcML::nodes& node_list, const void * context);
    static bool is_match(std::size_t& node_pos, const srcML::nodes& nodes, const void* context);

    construct_list get_descendents(std::size_t start_pos, std::size_t end_pos,
                                   construct_filter filter = is_non_white_space,
                                   const void* context = nullptr) const;

    construct(const srcML::nodes& node_list, std::shared_ptr<srcdiff::output_stream> out = std::shared_ptr<srcdiff::output_stream>());

    construct(const construct* parent, std::size_t& start);

    template <class nest_rule_checker, class convert_rule_checker>
    void set_rule_checkers();

    construct(const construct& that) = delete;
    construct& operator=(construct that) = delete;

    virtual ~construct() {}

    bool operator==(const construct& that) const;
    bool operator!=(const construct& that) const;

    friend std::ostream& operator<<(std::ostream& out, const construct& that);

    const construct* parent() const;

    const std::shared_ptr<srcdiff::output_stream> output() const;
    std::shared_ptr<srcdiff::output_stream> output();

    void expand_children() const;

    const construct_list& children() const;
    construct_list& children();

    /// term access api ///
    std::size_t size() const;

    bool empty() const;

    const std::shared_ptr<srcML::node>& term(std::size_t pos) const;

    const std::vector<int>& get_terms() const;
    // @todo possibly remove this
    std::vector<int>& get_terms();

    const std::shared_ptr<srcML::node>& last_term() const;

    /// position info of element
    int start_position() const;
    int end_position() const;

    const srcML::nodes& nodes() const;
    const std::shared_ptr<srcML::node>& root_term() const;
    const std::string& term_name(std::size_t pos) const;
    const std::string& root_term_name() const;
    const std::shared_ptr<srcML::node> parent_term() const;
    const std::string& parent_term_name() const;


    std::size_t hash() const;

    /**
     * Interned ids (srcML::node::interned_id) of the text a text_measurer compares
     * for this construct, cached per important_only mode.  nullptr if some of that
     * text can not be interned, in which case node comparison must be used.
     */
    const std::vector<std::uint32_t>* text_ids(bool important_only) const;
    virtual std::string to_string(bool skip_whitespace = false) const;

    std::shared_ptr<const construct> find_child(const std::string& name) const;
    construct_list find_descendents(std::shared_ptr<srcML::node> element) const;
    std::shared_ptr<const construct> find_best_descendent(const construct& match_construct) const;

 protected:
    std::shared_ptr<srcdiff::output_stream> out;

    const srcML::nodes& node_list;

    std::vector<int> terms;
    mutable std::optional<std::size_t> hash_value;

    const construct* parent_construct;
    mutable std::optional<construct_list> child_constructs;

    mutable std::unordered_map<int, std::shared_ptr<srcdiff::measurer>> measures;

    struct interned_text {
        bool computed = false;
        bool valid = false;
        std::vector<std::uint32_t> ids;
    };
    // indexed by important_only
    mutable interned_text interned_texts[2];

public:
   // Differencing Rules
    const std::shared_ptr<srcdiff::measurer>& measure(const construct& modified) const;
    bool is_similar(const construct& modified) const;
    bool is_text_similar(const construct& modified) const;
    bool is_syntax_similar(const construct& modified) const;
    virtual bool is_syntax_similar_impl(const construct& modified) const;

    enum srcdiff::operation can_refine_difference(const construct& modified, bool test_nest = false) const;

    // Matchable Rules
    bool is_matchable(const construct& modified) const;
    virtual bool is_matchable_impl(const construct& modified) const;
    bool is_match_similar(const construct& modified) const;

    // Convert Rules
    bool is_tag_convertable(const construct& modified) const;
    bool is_convertable(const construct& modified) const;

    // Nest Rules
    bool can_nest(const construct& modified) const;
    virtual bool check_nest(const construct& modified) const;

protected:
    // Delegates rule object(s)
    std::shared_ptr<nest::rule_checker>    nest_checker;
    std::shared_ptr<convert::rule_checker> convert_checker;

};

#include <construct.txx>

#endif
