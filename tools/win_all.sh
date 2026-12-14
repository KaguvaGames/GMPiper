#!/bin/bash
# Builds GMPiper.dll on the Windows PC, brings it here, then runs the demo's autotest there and its screenshots back to _dl/.
cd "$(dirname "$0")/.."
bash tools/sync_win.sh pp_build.ps1 | grep -iE "error|warning|FAILED|GMPiper.dll "
scp -q windowspc:C:/gmx/gmpiper/GMPiper/source/GMPiper_gml/extensions/GMPiper/GMPiper.dll source/GMPiper_gml/extensions/GMPiper/ 2>/dev/null
bash tools/sync_win.sh pp_task.ps1 > _dl/win.log 2>&1
scp -q 'windowspc:C:/gmx/gmpiper/work/out/gmpiper_autotest_*' _dl/ 2>/dev/null
grep -v "^PASS\|^SUM" _dl/win.log
