## SPDX-License-Identifier: GPL-3.0-only
#
# @file portfile.cmake
#
# @copyright Copyright (C) 2024-2024 SDML (www.srcDiff.org)
#
# This file is part of the srcDiff Infrastructure.
#

vcpkg_from_github(
  OUT_SOURCE_PATH SOURCE_PATH
  REPO srcML/srcML
  REF bee7aa489255f3963815836b5d0563ddd9d83b14
  SHA512 73167ea2dd3a9926a0311c093cd641dacb0c997cd0bc649572211ab012ed846b951754be572a004ee767c4b1f588ef823222464b6089f28a50f97be9ab088a15
  HEAD_REF main
  PATCHES "libsrcml-only.patch" "fix-free.patch"
)

vcpkg_cmake_configure(
  SOURCE_PATH "${SOURCE_PATH}"
  OPTIONS
    -DBUILD_CLIENT=OFF
    # fix the fact that vcpkg disables FetchContent in packages' build scripts
    # by default (https://github.com/microsoft/vcpkg/issues/28386)
    -DFETCHCONTENT_FULLY_DISCONNECTED=OFF
)

vcpkg_cmake_install()
vcpkg_cmake_config_fixup(CONFIG_PATH share/cmake/srcml)

# fix warning about missing license
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/COPYING.txt")

# fix warnings about unexpected files
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include")
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/share")
