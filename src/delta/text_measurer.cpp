// SPDX-License-Identifier: GPL-3.0-only
/**
 * @file text_measurer.cpp
 *
 * @copyright Copyright (C) 2016-2024 SDML (www.srcDiff.org)
 *
 * This file is part of the srcDiff Infrastructure.
 */

#include <text_measurer.hpp>


#include <shortest_edit_script_utility.hpp>
#include <edit_distance.hpp>
#include <constants.hpp>

#include <algorithm>
#include <cassert>

namespace srcdiff {

text_measurer::text_measurer(const construct & set_original, const construct & set_modified, bool important_only) 
  : measurer(set_original, set_modified),
    set_original_text(),
    set_modified_text(),
    important_only(important_only),
    text_collected(false) {}

void text_measurer::allocate_text() {

  if(!set_original_text) set_original_text = std::make_shared<construct>(set_original.nodes());
  if(!set_modified_text) set_modified_text = std::make_shared<construct>(set_modified.nodes());

}

void text_measurer::collect_all_text(const construct & set, construct & set_text) {

  std::size_t length = set.size();

  for(std::size_t i = 0; i < length; ++i) {
    if(set.term(i)->is_text() && !set.term(i)->is_whitespace()) {
      set_text.get_terms().push_back(set.get_terms().at(i));
    }
  }

}

void text_measurer::collect_text() {

  text_collected = true;

  allocate_text();
  collect_all_text(set_original, *set_original_text);
  collect_all_text(set_modified, *set_modified_text);

  original_len = set_original_text->size();
  modified_len = set_modified_text->size();

}

void text_measurer::collect_text_element(const construct & set, construct & set_text) {

  std::size_t length = set.size();

  for(unsigned int i = 0; i < length; ++i) {

    if(set.term(i)->get_name() == "operator"
      || set.term(i)->get_name() == "modifier") {

      if(set.term(i)->get_parent() && set.term(i)->get_parent()->get_name() != "name") continue;
      // comparison of signed vs unsigned
      if((std::size_t)(set.get_terms().at(i) + 1) < set.nodes().size() && set.nodes().at(set.get_terms().at(i) + 1)->is_text()
        && (*set.nodes().at(set.get_terms().at(i) + 1)->get_content() == "::")) continue;

      while(set.term(i)->get_type() != srcML::node_type::END) {
        ++i;
      }

    }

    const std::shared_ptr<srcML::node> & node = set.term(i);

    bool is_text = node->is_text() && !node->is_whitespace() && node->get_content();
    bool is_operator = node->get_parent() && node->get_parent()->get_name() == "operator";

    if(is_operator && is_text
        && (*node->get_content() == "."
          || *node->get_content() == "->"
          || *node->get_content() == ".*"
          || *node->get_content() == "->*"))
        continue;

    if(is_text 
      && (is_operator
        ||   (*node->get_content() != "("
          && *node->get_content() != ")"
          && *node->get_content() != "{"
          && *node->get_content() != "}"
          && *node->get_content() != "["
          && *node->get_content() != "]"
          && *node->get_content() != ":"
          && *node->get_content() != ";"
          && *node->get_content() != ",")))
      set_text.get_terms().push_back(set.get_terms().at(i));

  }


}
 
bool text_measurer::collect_interned_text(const construct & set, bool important_only, std::vector<std::uint32_t> & ids) {

  construct set_text(set.nodes());
  if(important_only) {
    collect_text_element(set, set_text);
  } else {
    collect_all_text(set, set_text);
  }

  ids.reserve(set_text.size());
  for(std::size_t i = 0; i < set_text.size(); ++i) {

    // interned ids only stand in for node equality when there are no attributes
    if(!set_text.term(i)->get_attributes().empty()) {
      ids.clear();
      return false;
    }

    ids.push_back(set_text.term(i)->interned_id());

  }

  return true;

}

void text_measurer::collect_important_text() {

  text_collected = true;

  allocate_text();
  collect_text_element(set_original, *set_original_text);
  collect_text_element(set_modified, *set_modified_text);

  original_len = set_original_text->size();
  modified_len = set_modified_text->size();

}

/// @todo this is not really used, and it seems like it was always wrong even before
/// construct refactoring
void text_measurer::unigrams(construct & collected_set_original,
                                    construct & collected_set_modified) {

  std::sort(collected_set_original.get_terms().begin(), collected_set_original.get_terms().end());
  std::sort(collected_set_modified.get_terms().begin(), collected_set_modified.get_terms().end());

  int i = 0, j = 0;
  while(i < original_len && j < modified_len) {

   if(collected_set_original.get_terms().at(i) == collected_set_modified.get_terms().at(j)) {

     ++a_similarity;
     ++i;
     ++j;

   } else {

     if(collected_set_original.get_terms().at(i) < collected_set_modified.get_terms().at(j)) {
       ++i;
       ++a_original_difference;      
     }
     else {
       ++j;
       ++a_modified_difference;      
     }

    }

  }

}

void text_measurer::compute() {

  if(computed) return;

  computed = true;

  if(set_original.term(0)->get_type() != srcML::node_type::START
     || set_modified.term(0)->get_type() != srcML::node_type::START
     || (*set_original.term(0) != *set_modified.term(0)
        && !set_original.is_tag_convertable(set_modified)
        && (!set_original.can_nest(set_modified))
        && (!set_modified.can_nest(set_original))
        && (set_original.term(0)->get_name() != "block" || set_modified.term(0)->get_name() != "block"))) {

    a_similarity = MAX_INT;
    a_original_difference = MAX_INT;
    a_modified_difference = MAX_INT;

    return;

  }

  if(!text_collected) {

    // Only the edit distance between the two text sequences is needed.
    const std::vector<std::uint32_t> * original_ids = set_original.text_ids(important_only);
    const std::vector<std::uint32_t> * modified_ids = set_modified.text_ids(important_only);
    if(original_ids && modified_ids) {

      original_len = original_ids->size();
      modified_len = modified_ids->size();
      process_edit_distance(ses::edit_distance(*original_ids, *modified_ids));
      return;

    }

    if(important_only) {
      collect_important_text();
    }
    else {
      collect_text();
    }

  }

  process_edit_script(shortest_edit_script_utility::compute(set_original_text, set_modified_text));
}

int text_measurer::number_match_beginning() {

      collect_important_text();
      computed = true;

      std::size_t count = 0;
      while((count < set_original_text->size() && count < set_modified_text->size())
        && *set_original_text->term(count) == *set_modified_text->term(count)) {
        ++count;
      }

      return count;

}

}
