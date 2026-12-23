#!/bin/sh
# RISC OS port, copyright David Sharp 2026, GPL 2
# Times the benchmark demo under several V3DRender versions on one Pi 4, swapping
# the module in place (RMKill, RMLoad: nothing in !Boot changes; a restart, or
# the last version given, puts the machine back).
#   riscos/v3d-ab.sh <target> <dir> <version>... [-- cvar settings...]
# <dir> holds the modules as V3D<version> (V3D060 for 0.60), e.g.
#   riscos/v3d-ab.sh pi4-plato 'SDFS::RISCOSpi.$.code.v3dab' 060 064 060 064 -- r_customwidth 960 r_customheight 720
# Results go to bench-results.txt through bench.sh, labelled with the version.
set -e
RO=${RO:-$HOME/code/RORTH/tools/ro-run}
T=$1; D=$2; shift 2
V=""
while [ $# -gt 0 ] && [ "$1" != "--" ]; do V="$V $1"; shift; done
[ "$1" = "--" ] && shift
LABEL=${LABEL:-}
for v in $V; do
  $RO -t $T cmd 'RMKill V3DRender' >/dev/null 2>&1 || true
  $RO -t $T cmd "RMLoad $D.V3D$v" >/dev/null
  got=$($RO -t $T cmd 'Help Modules' | sed -n 's/^V3DRender[[:space:]]*\([0-9.]*\).*/\1/p')
  riscos/bench.sh $T "V3DRender $got $LABEL" "$@" | tail -1
done
