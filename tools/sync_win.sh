#!/bin/bash
# Copies the repo (without build outputs) to the Windows PC (C:\gmx\gmpiper\GMPiper).
# The big downloads are not copied every time: run tools/fetch_voices.py and tools/fetch_onnxruntime.py there once.
# Usage: tools/sync_win.sh [script under tools/windows to run there, e.g. pp_build.ps1 or pp_task.ps1]
set -e
cd "$(dirname "$0")/../.."
TAR="$(cygpath -u "${TMP:-/tmp}")/gmpiper_sync.tar"
tar cf "$TAR" --exclude=out --exclude=_dl --exclude='*.zip' --exclude='*.dylib' --exclude='*.so' --exclude='*.onnx' --exclude='*.dll' --exclude=iOSSourceFromMac GMPiper
ssh windowspc 'if not exist C:\gmx\gmpiper mkdir C:\gmx\gmpiper' >/dev/null 2>&1
scp -q "$TAR" windowspc:C:/gmx/gmpiper/gmpiper.tar
ssh windowspc 'cd C:\gmx\gmpiper && tar xf gmpiper.tar' 2>/dev/null
[ -n "${1:-}" ] && ssh windowspc "powershell -NoProfile -ExecutionPolicy Bypass -File C:\gmx\gmpiper\GMPiper\tools\windows\\$1" 2>/dev/null \
  | grep -v '^\*\*\*\*\|^Windows PowerShell\|^Start time\|^Username\|^RunAs\|^Configuration\|^Machine\|^Host Application\|^Process ID\|^PS\|^BuildVersion\|^CLRVersion\|^WSManStack\|^SerializationVersion\|^Transcript\|^End time'
exit 0
