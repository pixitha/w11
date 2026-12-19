#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later

set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
tcl_prefix=$(brew --prefix tcl-tk@8)

export RETROBASE="$root"
export TCLINC="$tcl_prefix/include"
export TCLLIB="$tcl_prefix/lib"
export TCLLIBNAME=tcl8.6
export PATH="$root/tools/bin:$tcl_prefix/bin:$PATH"
export DYLD_LIBRARY_PATH="$root/tools/lib${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"

make -C "$root/tools/src" -j"$(getconf _NPROCESSORS_ONLN)"
(
  cd "$root/tools/tcl"
  ./setup_packages
)

if (($#)); then
  exec "$@"
fi
