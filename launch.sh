#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ -x build/CipherArcade ]; then
    exec ./build/CipherArcade "$@"
elif [ -x bin/CipherArcade ]; then
    exec ./bin/CipherArcade "$@"
fi
echo 'CipherArcade is not built. Run ./build.sh first.' >&2
exit 1
