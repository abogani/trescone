#!/bin/sh
# The whole collector verification plan as a single command (§S7.1): build once,
# then run every scenario with the env knobs that shape it, aggregating the exit
# code and stopping at the first failure.
#
# This lot (i5) wires scenarios 1-3 and the gate race; i6 appends scenarios 4-7.
#
# Knobs:
#   COLLECTOR_RACE_ITERS  how many times the gate race repeats scenario 2 (§S7.3)
set -e

HERE="$(cd "$(dirname "$0")" && pwd)"
# One shared build/run dir so the server binary is compiled once and reused; the
# per-scenario env knobs are read by the server at boot, so the same binary
# serves every scenario.
export COLLECTOR_WORK="$(mktemp -d)"
export COLLECTOR_PORT="${COLLECTOR_PORT:-12576}"
RACE_ITERS="${COLLECTOR_RACE_ITERS:-10}"

trap 'rm -rf "$COLLECTOR_WORK"' EXIT

fail=0
run() {   # run <label> <client.cpp> [args...]  — generic -nodb runner
	label="$1"; shift
	echo
	echo "########## $label ##########"
	if "$HERE/run_collector.sh" "$@"; then
		echo ">>> $label: PASS"
	else
		echo ">>> $label: FAIL"
		fail=1
		return 1
	fi
}

run_script() {   # run_script <label> <script> [args...]  — a scenario's own runner
	label="$1"; shift
	script="$1"; shift
	echo
	echo "########## $label ##########"
	if "$HERE/$script" "$@"; then
		echo ">>> $label: PASS"
	else
		echo ">>> $label: FAIL"
		fail=1
		return 1
	fi
}

# Scenario 1 — decoupling under saturation: a 2 s transaction every 100 ms means
# the collector is always mid-collect; client reads must still return well under
# the transaction time (the monitor is never held across the wire I/O).
COLLECTOR_TXN_MS=2000 COLLECTOR_PERIOD_MS=100 \
	run "scenario 1 - decoupling (saturation)" decoupling_client.cpp

# Scenario 2 — round-trip + spectrum stress (the deterministic body of the gate
# race): dense publishing, a Wave read-hammer asserting per-read coherence, and
# repeated Init during collect.
COLLECTOR_PERIOD_MS=10 \
	run "scenario 2 - round-trip + spectrum stress" roundtrip_spectrum_client.cpp

# Scenario 3 — fault cycle: Break faults the device and gates reads, Fix recovers
# and the loop is proven never to have died.
COLLECTOR_PERIOD_MS=100 \
	run "scenario 3 - fault cycle" fault_cycle_client.cpp

# Scenario 4 — writes (§S6.2.4). Two runs: (a,b) fast knobs — a write is resampled
# by a turn and a broken write throws synchronously; (c) a bounded transaction so
# the contended write stays bounded by the comm-lock while concurrent reads stay
# under 1 s (saturation is deliberately NOT used here — it would block reads on the
# device monitor, the request-vs-request coupling the collector never claimed to
# break; see the client header).
COLLECTOR_PERIOD_MS=100 \
	run "scenario 4a/b - writes (fast)" writes_client.cpp fast
COLLECTOR_TXN_MS=300 COLLECTOR_PERIOD_MS=100 \
	run "scenario 4c - writes (contended)" writes_client.cpp contended

# Scenario 5 — events (§S6.2.5): kernel-driven change events, canonical push on
# Pushed, and the unpolled-State subscribe refusal.
run_script "scenario 5 - events" run_events.sh

# Scenario 6 — lifecycle (§S6.2.6): armed start, stop barrier, bounded re-init with
# a slow collect in flight, double Init, orphan-free joins (read from COLLECTOR_LOG).
run_script "scenario 6 - lifecycle" run_lifecycle.sh

# Scenario 7 — memorized (§S6.2.7, file-db): a seeded Setpoint is resampled by the
# collector within a period of the restore.
run_script "scenario 7 - memorized" run_collector_memorized.sh

# Gate race (§S7.3): repeat scenario 2 to shake out marshalling/re-init races.
echo
echo "########## gate race - scenario 2 x $RACE_ITERS ##########"
i=1
while [ "$i" -le "$RACE_ITERS" ]; do
	printf 'race iter %d/%d ... ' "$i" "$RACE_ITERS"
	if COLLECTOR_PERIOD_MS=10 "$HERE/run_collector.sh" roundtrip_spectrum_client.cpp >"$COLLECTOR_WORK/race.log" 2>&1; then
		echo ok
	else
		echo FAIL
		echo "--- race iter $i log ---"
		tail -40 "$COLLECTOR_WORK/race.log"
		fail=1
		break
	fi
	i=$((i + 1))
done
[ "$fail" -eq 0 ] && echo ">>> gate race: PASS"

echo
if [ "$fail" -eq 0 ]; then
	echo "collector suite: ALL GREEN"
else
	echo "collector suite: FAILURES"
fi
exit $fail
