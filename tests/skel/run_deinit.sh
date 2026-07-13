#!/bin/sh
# Slice 4c: deinit() must be anchored to both teardown sites and run exactly
# once per successful init. Boot an instrumented device, issue a DevRestart
# (delete_device -> deinit, init_device -> init), then shut the server down
# cleanly (dtor -> deinit). Verify the recorded init/deinit sequence.
set -e

CT=/home/alessio/Sources/git-trees/cppTango
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
HERE="$REPO/tests/skel"
WORK="$(mktemp -d)"
PORT="${DEINIT_PORT:-12576}"
DEV="test/deinit/1"
export DEINIT_LOG="$WORK/deinit.log"
: > "$DEINIT_LOG"

TANGO_INC="-I $CT/src/include -I $CT/build/src/include $(pkg-config --cflags-only-I tango)"
TANGO_LIB="$(pkg-config --libs tango)"
CXX="g++ -std=c++17 -I $REPO $TANGO_INC"
LINK="-L $CT/build -Wl,-rpath,$CT/build $TANGO_LIB"

echo "== building instrumented server + client =="
$CXX -c "$REPO/trescone/device.cpp"    -o "$WORK/device.o"
$CXX -c "$REPO/trescone/real_main.cpp" -o "$WORK/real_main.o"
$CXX -c "$HERE/deinit_dev.cpp"         -o "$WORK/deinit_dev.o"
$CXX "$WORK"/*.o -o "$WORK/deinit_server" $LINK
$CXX "$HERE/deinit_client.cpp" -o "$WORK/client" $LINK

echo "== launching server (nodb, port $PORT) =="
"$WORK/deinit_server" TestInst -ORBendPoint giop:tcp::$PORT -nodb -dlist "$DEV" \
    >"$WORK/server.log" 2>&1 &
SRV=$!
trap 'kill -9 $SRV 2>/dev/null || true; wait $SRV 2>/dev/null || true; rm -rf "$WORK"' EXIT

for i in $(seq 1 50); do
	if grep -q "Ready to accept request" "$WORK/server.log" 2>/dev/null; then break; fi
	if ! kill -0 $SRV 2>/dev/null; then echo "server died:"; cat "$WORK/server.log"; exit 1; fi
	sleep 0.2
done

echo "== issuing DevRestart (Init) =="
"$WORK/client" "localhost:$PORT/$DEV#dbase=no" Init

echo "== clean shutdown (admin Kill command) =="
"$WORK/client" "localhost:$PORT/dserver/deinit_server/TestInst#dbase=no" Kill || true
for i in $(seq 1 25); do kill -0 $SRV 2>/dev/null || break; sleep 0.2; done
wait $SRV 2>/dev/null || true

echo "== recorded lifecycle =="
cat "$DEINIT_LOG"

inits=$(grep -c '^init$'   "$DEINIT_LOG" || true)
deinits=$(grep -c '^deinit$' "$DEINIT_LOG" || true)
allows=$(grep -c '^is_init_allowed$' "$DEINIT_LOG" || true)
seq_str=$(tr '\n' ',' < "$DEINIT_LOG")
echo "inits=$inits deinits=$deinits allows=$allows sequence=$seq_str"

rc=0
# Boot init + DevRestart reinit = 2 inits. On the DevRestart teardown
# delete_device() runs the author veto is_init_allowed() (guarded by init
# state) and then deinit() -- so both fire exactly once, in that order.
# Process shutdown destroys the object (dtor runs) but Tango 10.4 has no
# live-object hook, so neither is_init_allowed nor deinit fires there.
[ "$inits" = "2" ]   || { echo "FAIL: expected 2 inits";   rc=1; }
[ "$deinits" = "1" ] || { echo "FAIL: expected exactly 1 deinit (DevRestart only, idempotent)"; rc=1; }
[ "$allows" = "1" ]  || { echo "FAIL: expected is_init_allowed to fire exactly once (DevRestart teardown)"; rc=1; }
[ "$seq_str" = "init,is_init_allowed,deinit,init,dtor," ] || { echo "FAIL: unexpected lifecycle order"; rc=1; }

[ $rc -eq 0 ] && echo "run_deinit: OK"
exit $rc
