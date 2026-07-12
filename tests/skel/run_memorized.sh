#!/bin/sh
# Slice 4b: verify native memorized-init. A file database seeds the Setpoint
# attribute's __value; on startup Tango's memorized-init phase must restore that
# write value into the backing member (via Attr::write). The client reads it
# back and checks the device came up ON (setpoint != 0 -> always_executed()).
set -e

CT=/home/alessio/Sources/git-trees/cppTango
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
HERE="$REPO/tests/skel"
WORK="$(mktemp -d)"
PORT="${MEM_PORT:-12566}"
DEV="test/skel/1"
SEED="${MEM_SEED:-7.5}"

TANGO_INC="-I $CT/src/include -I $CT/build/src/include $(pkg-config --cflags-only-I tango)"
TANGO_LIB="$(pkg-config --libs tango)"
CXX="g++ -std=c++17 -I $REPO -I $REPO/skel/src $TANGO_INC"
LINK="-L $CT/build -Wl,-rpath,$CT/build $TANGO_LIB"

echo "== building skel server (exec name 'skel') =="
$CXX -c "$REPO/trescone/device.cpp"    -o "$WORK/device.o"
$CXX -c "$REPO/trescone/real_main.cpp" -o "$WORK/real_main.o"
$CXX -c "$REPO/skel/src/skel.cpp"      -o "$WORK/skel.o"
$CXX -c "$REPO/skel/src/main.cpp"      -o "$WORK/skel_main.o"
$CXX "$WORK"/*.o -o "$WORK/skel" $LINK
$CXX "$HERE/skel_memorized_client.cpp" -o "$WORK/client" $LINK

# File database: declare the device and seed the memorized write value.
cat > "$WORK/skel.db" <<EOF
skel/TestInst/DEVICE/Skel: "$DEV"
$DEV/Setpoint->__value: $SEED
EOF

echo "== launching skel server (file-db, port $PORT) =="
"$WORK/skel" TestInst -ORBendPoint giop:tcp::$PORT -file="$WORK/skel.db" \
    >"$WORK/server.log" 2>&1 &
SRV=$!
trap 'kill $SRV 2>/dev/null; wait $SRV 2>/dev/null; rm -rf "$WORK"' EXIT

for i in $(seq 1 50); do
	if grep -q "Ready to accept request" "$WORK/server.log" 2>/dev/null; then break; fi
	if ! kill -0 $SRV 2>/dev/null; then echo "server died:"; cat "$WORK/server.log"; exit 1; fi
	sleep 0.2
done

echo "== running client (expect Setpoint restored to $SEED) =="
set +e
"$WORK/client" "localhost:$PORT/$DEV#dbase=no" "$SEED"
rc=$?
set -e
if [ $rc -ne 0 ]; then echo "--- server log ---"; tail -30 "$WORK/server.log"; fi
exit $rc
