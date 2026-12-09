// SPDX-License-Identifier: GPL-3.0-only
/**
 * @file edit_distance.hpp
 *
 * @copyright Copyright (C) 2026 SDML (www.srcDiff.org)
 *
 * This file is part of the srcDiff Infrastructure.
 */

#ifndef INCLUDED_EDIT_DISTANCE_HPP
#define INCLUDED_EDIT_DISTANCE_HPP

#include <cstdint>
#include <span>

namespace ses {

/**
 * Number of deletions plus insertions in a shortest edit script between two
 * sequences.
 *
 * Computes the same distance as shortest_edit_script, without building the script.
 */
int edit_distance(std::span<const std::uint32_t> sequence_one, std::span<const std::uint32_t> sequence_two);

}

#endif
