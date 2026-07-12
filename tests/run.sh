#!/bin/sh
# Build & run a single Trescone test against the local Tango 10.4 tree.
# Usage: tests/run.sh <test-source.cpp>
set -e

CT=/home/alessio/Sources/git-trees/cppTango
REPO="$(cd "$(dirname "$0")/.." && pwd)"

TANGO_INC="-I $CT/src/include -I $CT/build/src/include $(pkg-config --cflags-only-I tango)"
TANGO_LIB="$(pkg-config --libs tango)"

src="$1"
out="$(mktemp -d)/$(basename "$src" .cpp)"

g++ -std=c++17 -Wall -Wextra \
    -I "$REPO" $TANGO_INC \
    "$src" -o "$out" \
    -L "$CT/build" -Wl,-rpath,"$CT/build" $TANGO_LIB

"$out"
