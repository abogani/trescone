#!/bin/sh
# Scenario 6 — lifecycle (§S6.2.6). Drives the collector's birth/stop/join through
# the lifecycle log (COLLECTOR_LOG). Two boots, because the armed-start phase needs
# a server whose init() fails, which must be its own process:
#
#   boot 1 (COLLECTOR_FAIL_INIT): the collector must never spawn -> zero turns.
#   boot 2 (live, slow txn):      stop barrier, bounded re-init, double Init and the
#                                 orphan invariant, all read from the log.
#
# A caller (run_all.sh) may pass COLLECTOR_WORK to share the cached server build.
set -e

CT=/home/alessio/Sources/git-trees/cppTango
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
HERE="$REPO/tests/collector"
if [ -n "$COLLECTOR_WORK" ]; then WORK="$COLLECTOR_WORK"; OWN_WORK=""; else WORK="$(mktemp -d)"; OWN_WORK=1; fi
PORT="${COLLECTOR_LIFE_PORT:-12578}"
DEV="test/collector/1"

TANGO_INC="-I $CT/src/include -I $CT/build/src/include $(pkg-config --cflags-only-I tango)"
TANGO_LIB="$(pkg-config --libs tango)"
CXX="g++ -std=c++17 -Wall -Wextra -I $REPO $TANGO_INC"
LINK="-L $CT/build -Wl,-rpath,$CT/build $TANGO_LIB"

if [ ! -x "$WORK/collector_server" ]; then
	echo "== building collector server =="
	$CXX -c "$REPO/trescone/device.cpp"    -o "$WORK/device.o"
	$CXX -c "$REPO/trescone/real_main.cpp" -o "$WORK/real_main.o"
	$CXX -c "$HERE/collector_main.cpp"     -o "$WORK/collector_main.o"
	$CXX "$WORK"/device.o "$WORK"/real_main.o "$WORK"/collector_main.o \
		-o "$WORK/collector_server" $LINK
fi

echo "== building lifecycle client =="
$CXX "$HERE/lifecycle_client.cpp" -o "$WORK/life_client" $LINK

SRV=""
stop_server() { [ -n "$SRV" ] && kill $SRV 2>/dev/null; [ -n "$SRV" ] && wait $SRV 2>/dev/null; SRV=""; }
trap 'stop_server; [ -z "$OWN_WORK" ] || [ -n "$COLLECTOR_KEEP" ] || rm -rf "$WORK"' EXIT

# boot <logfile> [extra server env already exported] ; sets SRV, waits for ready.
boot() {
	logf="$1"
	: > "$logf"   # fresh log per boot
	"$WORK/collector_server" TestInst -ORBendPoint giop:tcp::$PORT -nodb -dlist "$DEV" \
	    >"$WORK/life_server.log" 2>&1 &
	SRV=$!
	for i in $(seq 1 50); do
		if grep -q "Ready to accept request" "$WORK/life_server.log" 2>/dev/null; then return 0; fi
		if ! kill -0 $SRV 2>/dev/null; then echo "server died:"; cat "$WORK/life_server.log"; return 1; fi
		sleep 0.2
	done
	return 0
}

fail=0

# --- boot 1: armed start (init fails). Zero turns must reach the log.
echo "== boot 1: armed start (COLLECTOR_FAIL_INIT) =="
export COLLECTOR_LOG="$WORK/armed.log"
export COLLECTOR_FAIL_INIT=1
export COLLECTOR_PERIOD_MS=100
boot "$COLLECTOR_LOG" || fail=1
set +e
"$WORK/life_client" "localhost:$PORT/$DEV#dbase=no" "$COLLECTOR_LOG" armed
[ $? -ne 0 ] && fail=1
set -e
stop_server
unset COLLECTOR_FAIL_INIT

# --- boot 2: live collector with a slow transaction so a collect is in flight when
# Standby/Init land, exercising the discard and the sync join.
echo "== boot 2: live lifecycle (stop barrier, re-init, double Init, orphans) =="
export COLLECTOR_LOG="$WORK/life.log"
export COLLECTOR_PERIOD_MS=100
export COLLECTOR_TXN_MS=300
boot "$COLLECTOR_LOG" || fail=1
set +e
"$WORK/life_client" "localhost:$PORT/$DEV#dbase=no" "$COLLECTOR_LOG" lifecycle
[ $? -ne 0 ] && fail=1
set -e
stop_server

if [ $fail -ne 0 ]; then echo "--- last server log ---"; tail -40 "$WORK/life_server.log"; fi
exit $fail
