#!/bin/sh
# Syntax-check the plugin sources against the stand-in headers (see README.md).
set -e
cd "$(dirname "$0")/../.."
status=0
# Transcription Framework's API header (sibling repo)
dbf="${TRF_INCLUDE:-../TranscriptionFramework/include}"
# Dynamic Book Framework's API header (the codex note)
book="${DBF_INCLUDE:-../NewMod/include}"
# lower-case <windows.h> alias for SKSEMenuFramework.h (case-sensitive file systems only)
alias=$(mktemp -d)
trap 'rm -rf "$alias"' EXIT
printf '#include "%s/tools/compilecheck/stubs/Windows.h"\n' "$(pwd)" > "$alias/windows.h"
for f in src/*.cpp src/engine/*.cpp src/features/*.cpp; do
    if ! g++ -std=c++23 -fsyntax-only -fshort-wchar -Wall -Wextra -Wno-unused-parameter -Wno-multichar -Wno-deprecated-declarations \
        -Itools/compilecheck/stubs -I"$alias" -Iinclude -I"$dbf" -I"$book" -Isrc -include include/PCH.h "$f"; then
        echo "FAILED: $f"
        status=1
    fi
done
[ $status -eq 0 ] && echo "compile check: all plugin sources OK"
exit $status
