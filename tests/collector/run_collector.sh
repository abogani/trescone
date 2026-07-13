#!/bin/sh
# Generic collector-suite runner (§S6.1): build the trescone core + the
# instrumented collector server + a given client, boot the server in -nodb mode,
# run the client against it, then tear the server down.
#
# Usage: run_collector.sh <client-source.cpp> [extra client args...]
#
# The device is shaped by the COLLECTOR_* env knobs (see collector_dev.h); set
# them in the caller's environment to reproduce a scenario by hand, e.g.
#   COLLECTOR_TXN_MS=2000 tests/collector/run_collector.sh <client>.cpp
set -e

CT=/home/alessio/Sources/git-trees/cppTango
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
HERE="$REPO/tests/collector"
# A caller (run_all.sh) may hand us a shared COLLECTOR_WORK to cache the server
# binary across scenarios; then the CALLER owns its lifetime. Only a work dir we
# created ourselves is ours to remove on exit.
if [ -n "$COLLECTOR_WORK" ]; then WORK="$COLLECTOR_WORK"; OWN_WORK=""; else WORK="$(mktemp -d)"; OWN_WORK=1; fi
PORT="${COLLECTOR_PORT:-12576}"
DEV="test/collector/1"

CLIENT_SRC="$1"; shift || true

TANGO_INC="-I $CT/src/include -I $CT/build/src/include $(pkg-config --cflags-only-I tango)"
TANGO_LIB="$(pkg-config --libs tango)"
CXX="g++ -std=c++17 -Wall -Wextra -I $REPO $TANGO_INC"
LINK="-L $CT/build -Wl,-rpath,$CT/build $TANGO_LIB"

if [ ! -x "$WORK/collector_server" ]; then
	echo "== building collector server =="
	$CXX -c "$REPO/trescone/device.cpp"      -o "$WORK/device.o"
	$CXX -c "$REPO/trescone/real_main.cpp"   -o "$WORK/real_main.o"
	$CXX -c "$HERE/collector_main.cpp"       -o "$WORK/collector_main.o"
	$CXX "$WORK"/*.o -o "$WORK/collector_server" $LINK
fi

echo "== building client $(basename "$CLIENT_SRC") =="
$CXX "$HERE/$CLIENT_SRC" -o "$WORK/client" $LINK

echo "== launching collector server (nodb, port $PORT) =="
"$WORK/collector_server" TestInst -ORBendPoint giop:tcp::$PORT -nodb -dlist "$DEV" \
    >"$WORK/server.log" 2>&1 &
SRV=$!
trap 'kill $SRV 2>/dev/null; wait $SRV 2>/dev/null; [ -z "$OWN_WORK" ] || [ -n "$COLLECTOR_KEEP" ] || rm -rf "$WORK"' EXIT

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
if [ $rc -ne 0 ]; then echo "--- server log ---"; tail -40 "$WORK/server.log"; fi
exit $rc
