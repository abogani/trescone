#!/bin/sh
# Slice 3 tracer bullet runner: build the trescone core + a minimal device
# server + a client, boot the server in -nodb mode, drive it with the client,
# then tear the server down. Exit 0 only if the client round-trip passes.
set -e

CT=/home/alessio/Sources/git-trees/cppTango
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
HERE="$REPO/tests/tracer"
WORK="$(mktemp -d)"
PORT="${TRACER_PORT:-12456}"
DEV="test/tracer/1"

TANGO_INC="-I $CT/src/include -I $CT/build/src/include $(pkg-config --cflags-only-I tango)"
TANGO_LIB="$(pkg-config --libs tango)"
CXX="g++ -std=c++17 -Wall -Wextra -I $REPO $TANGO_INC"
LINK="-L $CT/build -Wl,-rpath,$CT/build $TANGO_LIB"

echo "== building server =="
$CXX -c "$REPO/trescone/device.cpp"    -o "$WORK/device.o"
$CXX -c "$REPO/trescone/real_main.cpp" -o "$WORK/real_main.o"
$CXX -c "$HERE/tracer_main.cpp"        -o "$WORK/tracer_main.o"
$CXX "$WORK"/*.o -o "$WORK/tracer_server" $LINK

echo "== building client =="
$CXX "$HERE/tracer_client.cpp" -o "$WORK/tracer_client" $LINK

echo "== launching server (nodb, port $PORT) =="
"$WORK/tracer_server" TestInst -ORBendPoint giop:tcp::$PORT -nodb -dlist "$DEV" \
    >"$WORK/server.log" 2>&1 &
SRV=$!
trap 'kill $SRV 2>/dev/null; wait $SRV 2>/dev/null; rm -rf "$WORK"' EXIT

# Wait for readiness (or server death).
for i in $(seq 1 50); do
	if grep -q "Ready to accept request" "$WORK/server.log" 2>/dev/null; then break; fi
	if ! kill -0 $SRV 2>/dev/null; then echo "server died:"; cat "$WORK/server.log"; exit 1; fi
	sleep 0.2
done

echo "== running client =="
set +e
"$WORK/tracer_client" "localhost:$PORT/$DEV#dbase=no"
rc=$?
set -e
if [ $rc -ne 0 ]; then echo "--- server log ---"; cat "$WORK/server.log"; fi
exit $rc
