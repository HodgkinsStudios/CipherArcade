#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ ! -x build/CipherArcade ]; then
    echo 'CipherArcade is not built. Run ./build.sh first.' >&2
    exit 1
fi
exec ./build/CipherArcade "$@"
