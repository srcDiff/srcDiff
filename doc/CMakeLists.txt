# SPDX-License-Identifier: GPL-3.0-only
##
# @file CMakeLists.txt
# 
# @copyright Copyright (C) 2026-2026 SDML (www.srcDiff.org)
#
# This file is part of the srcDiff Infrastructure.
# 
# CMake files for documentation

# Turn ON/OFF building documentation
option(BUILD_ALL_DOCS       "Build all documentation"                         OFF)
option(BUILD_LIBSRCDIFF_DOC "Build libsrcdiff documentation"                  OFF)

if(BUILD_ALL OR BUILD_ALL_DOCS)
    set(BUILD_LIBSRCDIFF_DOC ON)
endif()

if(BUILD_LIBSRCDIFF_DOC)
    add_subdirectory(doxygen)
endif()
