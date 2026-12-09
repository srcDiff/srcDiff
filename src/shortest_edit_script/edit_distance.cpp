// SPDX-License-Identifier: GPL-3.0-only
/**
 * @file edit_distance.cpp
 *
 * @copyright Copyright (C) 2026 SDML (www.srcDiff.org)
 *
 * This file is part of the srcDiff Infrastructure.
 */

#include <edit_distance.hpp>

#include <cstddef>
#include <vector>

namespace ses {

int edit_distance(std::span<const std::uint32_t> sequence_one, std::span<const std::uint32_t> sequence_two) {

  const std::uint32_t * one = sequence_one.data();
  const std::uint32_t * two = sequence_two.data();
  std::ptrdiff_t n = sequence_one.size();
  std::ptrdiff_t m = sequence_two.size();

  // strip common prefix and suffix
  while(n > 0 && m > 0 && *one == *two) {
    ++one;
    ++two;
    --n;
    --m;
  }

  while(n > 0 && m > 0 && one[n - 1] == two[m - 1]) {
    --n;
    --m;
  }

  if(n == 0) return m;
  if(m == 0) return n;

  /*
    Forward pass of Myers' greedy algorithm.
  */
  const std::ptrdiff_t max_distance = n + m;
  const std::ptrdiff_t offset = max_distance + 1;

  thread_local std::vector<std::ptrdiff_t> furthest_buffer;
  if(furthest_buffer.size() < static_cast<std::size_t>(2 * offset + 1)) furthest_buffer.resize(2 * offset + 1);
  std::ptrdiff_t * furthest = furthest_buffer.data() + offset;

  furthest[1] = 0;
  for(std::ptrdiff_t distance = 0; distance <= max_distance; ++distance) {

    for(std::ptrdiff_t diagonal = -distance; diagonal <= distance; diagonal += 2) {

      std::ptrdiff_t x;
      if(diagonal == -distance || (diagonal != distance && furthest[diagonal - 1] < furthest[diagonal + 1])) {
        x = furthest[diagonal + 1];
      } else {
        x = furthest[diagonal - 1] + 1;
      }

      std::ptrdiff_t y = x - diagonal;
      while(x < n && y < m && one[x] == two[y]) {
        ++x;
        ++y;
      }

      furthest[diagonal] = x;

      if(x >= n && y >= m) return distance;

    }

  }

  // Unreachable, but distance n + m always suffices
  return max_distance;

}

}
