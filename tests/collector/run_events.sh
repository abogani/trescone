#!/bin/sh
# Scenario 5 — events (§S6.2.5). Events work in -nodb (the cppTango 10.4 catch2
# suite uses them so), so this is the generic runner with the events client and a
# brisk period; kept as a named script because the spec calls it out and to fix the
# scenario's period independent of the caller.
#
# A caller (run_all.sh) may pass COLLECTOR_WORK to share the cached server build.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
COLLECTOR_PERIOD_MS="${COLLECTOR_PERIOD_MS:-100}" exec "$HERE/run_collector.sh" events_client.cpp
