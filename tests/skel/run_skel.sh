#!/bin/sh
# Build the trescone core + the skel device server + a given client, boot the
# server in -nodb mode, run the client against it, then tear the server down.
# Usage: run_skel.sh <client-source.cpp> [extra client args...]
set -e

CT=/home/alessio/Sources/git-trees/cppTango
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
HERE="$REPO/tests/skel"
WORK="${SKEL_WORK:-$(mktemp -d)}"
PORT="${SKEL_PORT:-12556}"
DEV="test/skel/1"

CLIENT_SRC="$1"; shift || true

TANGO_INC="-I $CT/src/include -I $CT/build/src/include $(pkg-config --cflags-only-I tango)"
TANGO_LIB="$(pkg-config --libs tango)"
CXX="g++ -std=c++17 -Wall -Wextra -I $REPO -I $REPO/skel/src $TANGO_INC"
LINK="-L $CT/build -Wl,-rpath,$CT/build $TANGO_LIB"

if [ ! -x "$WORK/skel_server" ]; then
	echo "== building skel server =="
	$CXX -c "$REPO/trescone/device.cpp"    -o "$WORK/device.o"
	$CXX -c "$REPO/trescone/real_main.cpp" -o "$WORK/real_main.o"
	$CXX -c "$REPO/skel/src/skel.cpp"      -o "$WORK/skel.o"
	$CXX -c "$REPO/skel/src/main.cpp"      -o "$WORK/skel_main.o"
	$CXX "$WORK"/*.o -o "$WORK/skel_server" $LINK
fi

echo "== building client $(basename "$CLIENT_SRC") =="
$CXX "$CLIENT_SRC" -o "$WORK/client" $LINK

echo "== launching skel server (nodb, port $PORT) =="
"$WORK/skel_server" TestInst -ORBendPoint giop:tcp::$PORT -nodb -dlist "$DEV" \
    >"$WORK/server.log" 2>&1 &
SRV=$!
trap 'kill $SRV 2>/dev/null; wait $SRV 2>/dev/null; [ -n "$SKEL_KEEP" ] || rm -rf "$WORK"' EXIT

for i in $(seq 1 50); do
	if grep -q "Ready to accept request" "$WORK/server.log" 2>/dev/null; then break; fi
	if ! kill -0 $SRV 2>/dev/null; then echo "server died:"; cat "$WORK/server.log"; exit 1; fi
	sleep 0.2
done

echo "== running client =="
set +e
"$WORK/client" "localhost:$PORT/$DEV#dbase=no" "$@"
rc=$?
set -e
if [ $rc -ne 0 ]; then echo "--- server log ---"; tail -30 "$WORK/server.log"; fi
exit $rc
