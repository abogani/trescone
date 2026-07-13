#!/bin/sh
# Scenario 7 — memorized (§S6.2.7). Unlike the generic runner (which boots -nodb),
# this one needs a file database: it seeds Setpoint's memorized __value, and Tango
# restores it into the instrument on startup via a real write. The collector then
# resamples the seeded value within a period (readback = truth from the turn), so
# the client sees the restored value at most one period after the restore.
#
# Env: MEM_SEED (seeded Setpoint value, def 4.25), COLLECTOR_PERIOD_MS honoured by
# the device. A caller may pass COLLECTOR_WORK to cache the server build.
set -e

CT=/home/alessio/Sources/git-trees/cppTango
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
HERE="$REPO/tests/collector"
if [ -n "$COLLECTOR_WORK" ]; then WORK="$COLLECTOR_WORK"; OWN_WORK=""; else WORK="$(mktemp -d)"; OWN_WORK=1; fi
PORT="${COLLECTOR_MEM_PORT:-12577}"
DEV="test/collector/1"
SEED="${MEM_SEED:-4.25}"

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

echo "== building memorized client =="
$CXX "$HERE/memorized_client.cpp" -o "$WORK/mem_client" $LINK

# File database: declare the device and seed the memorized Setpoint write value.
cat > "$WORK/collector.db" <<EOF
collector_server/TestInst/DEVICE/CollectorDev: "$DEV"
$DEV/Setpoint->__value: $SEED
EOF

echo "== launching collector server (file-db, port $PORT, seed $SEED) =="
"$WORK/collector_server" TestInst -ORBendPoint giop:tcp::$PORT -file="$WORK/collector.db" \
    >"$WORK/mem_server.log" 2>&1 &
SRV=$!
trap 'kill $SRV 2>/dev/null; wait $SRV 2>/dev/null; [ -z "$OWN_WORK" ] || [ -n "$COLLECTOR_KEEP" ] || rm -rf "$WORK"' EXIT

for i in $(seq 1 50); do
	if grep -q "Ready to accept request" "$WORK/mem_server.log" 2>/dev/null; then break; fi
	if ! kill -0 $SRV 2>/dev/null; then echo "server died:"; cat "$WORK/mem_server.log"; exit 1; fi
	sleep 0.2
done

echo "== running client (expect Setpoint resampled to $SEED) =="
set +e
"$WORK/mem_client" "localhost:$PORT/$DEV#dbase=no" "$SEED"
rc=$?
set -e
if [ $rc -ne 0 ]; then echo "--- server log ---"; tail -40 "$WORK/mem_server.log"; fi
exit $rc
