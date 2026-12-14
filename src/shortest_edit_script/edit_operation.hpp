// SPDX-License-Identifier: GPL-3.0-only
/**
 * @file edit_operation.hpp
 *
 * @copyright Copyright (C) 2025-2025 SDML (www.srcDiff.org)
 *
 * This file is part of the srcDiff Infrastructure.
 */

#ifndef INCLUDED_EDIT_OPERATION_HPP
#define INCLUDED_EDIT_OPERATION_HPP

// <windows.h> defines DELETE as a macro
#ifdef DELETE
#undef DELETE
#endif

namespace ses {

enum edit_operation { COMMON, DELETE, INSERT, CHANGE };

}

#endif