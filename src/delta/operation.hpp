// SPDX-License-Identifier: GPL-3.0-only
/**
 * @file operation.hpp
 *
 * @copyright Copyright (C) 2025-2025 SDML (www.srcDiff.org)
 *
 * This file is part of the srcDiff Infrastructure.
 */

#ifndef INCLUDED_OPERATION_HPP
#define INCLUDED_OPERATION_HPP

#include <string>

// <windows.h> defines DELETE as a macro
#ifdef DELETE
#undef DELETE
#endif

namespace srcdiff {

enum operation : int {
    NONE = 0,
    COMMON,
    DELETE,
    INSERT,
    CHANGE,
    MATCH,
    CONVERT,
    NEST,
    MOVE
};

operation string_to_operation(const std::string& str);

}

#endif