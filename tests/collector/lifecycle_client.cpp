// Scenario 6 — lifecycle (§S6.2.6). Reads the device's lifecycle log (COLLECTOR_LOG,
// one line per init/deinit/turn/publish) to assert the thread's birth, stop barrier,
// bounded re-init and orphan-free join — the observable shadow of §S4.4.
//
// Modes (the runner boots a fresh server with the right env for each):
//   armed      COLLECTOR_FAIL_INIT set: init() throws after arming, so the collector
//              must NEVER spawn -> zero "turn" lines (armed start, §S4.4.1).
//   lifecycle  a live collector: stop barrier (Standby -> no late publish, §S4.4.2),
//              bounded Init with a slow collect in flight (sync join, §S4.4.3),
//              double Init, and the orphan invariant below.
//
// Orphan invariant (§S4.4.3): deinit_once() joins the old collector BEFORE the
// author's deinit() runs, and the new collector spawns only AFTER init() returns.
// So in the log, no "turn" line may ever fall between a "deinit" and the next
// "init" — a turn there would be an orphan thread that outlived its join.
#include <tango/tango.h>

#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono;

// The event token of each log line (the word after the timestamp).
static std::vector<std::string> read_log(const std::string &path)
{
	std::vector<std::string> events;
	std::ifstream in(path);
	std::string line;
	while (std::getline(in, line)) {
		std::istringstream ls(line);
		long long ts; std::string what;
		if (ls >> ts >> what) events.push_back(what);
	}
	return events;
}

static int count_of(const std::vector<std::string> &ev, const std::string &what)
{
	int n = 0;
	for (const auto &e : ev) if (e == what) n++;
	return n;
}

template<class F>
static bool wait_until(int budget_ms, F pred)
{
	auto deadline = steady_clock::now() + milliseconds(budget_ms);
	do {
		if (pred()) return true;
		std::this_thread::sleep_for(milliseconds(10));
	} while (steady_clock::now() < deadline);
	return pred();
}

// No "turn" between a "deinit" and the following "init": the join is real.
static bool orphan_free(const std::vector<std::string> &ev)
{
	bool after_deinit = false;
	for (const auto &e : ev) {
		if (e == "deinit")      after_deinit = true;
		else if (e == "init")   after_deinit = false;
		else if (e == "turn" && after_deinit) return false;   // orphan turn
	}
	return true;
}

static int mode_armed(const std::string &log)
{
	int failures = 0;
	// The server booted with COLLECTOR_FAIL_INIT: give it a moment, then the log
	// must show init attempts but never a single collector turn.
	std::this_thread::sleep_for(milliseconds(500));
	auto ev = read_log(log);
	int inits = count_of(ev, "init");
	int turns = count_of(ev, "turn");
	std::cout << "(armed) init lines = " << inits << ", turn lines = " << turns
			<< ((inits >= 1 && turns == 0) ? "  OK\n" : "  FAIL\n");
	if (inits < 1) { std::cerr << "FAIL: init never ran\n"; failures++; }
	if (turns != 0) { std::cerr << "FAIL: collector spawned despite failed init (armed start broken)\n"; failures++; }
	return failures;
}

static int mode_lifecycle(const std::string &url, const std::string &log)
{
	int failures = 0;
	Tango::DeviceProxy dev(url);
	// Re-init is bounded but, in the pathological case (§S4.4.3) where the collector
	// enters the monitor-wait to publish exactly as the Init joiner takes the
	// monitor, it resolves only when the monitor's 3.2 s timeout fires. Give the
	// client call comfortably more than that ceiling so a legitimate slow re-init
	// is not mistaken for a hang by the default 3 s CORBA timeout.
	dev.set_timeout_millis(8000);

	// The collector is turning: wait for turns to accumulate.
	bool turning = wait_until(3000, [&] { return count_of(read_log(log), "turn") >= 2; });
	if (!turning) { std::cerr << "FAIL: collector never turned at boot\n"; failures++; }

	// --- stop barrier (§S4.4.2): Standby stops the collector and sets STANDBY under
	// the monitor. After it returns no collector publish may flip the state or append
	// a "publish" line — even a turn caught mid-transaction is discarded.
	dev.command_inout("Standby");
	int publishes_at_barrier = count_of(read_log(log), "publish");
	std::this_thread::sleep_for(milliseconds(800));   // > several periods+txn
	int publishes_after = count_of(read_log(log), "publish");
	bool state_held = (dev.state() == Tango::STANDBY);
	std::cout << "(stop barrier) publishes at/after barrier = " << publishes_at_barrier
			<< "/" << publishes_after << ", state = " << Tango::DevStateName[dev.state()]
			<< ((publishes_after == publishes_at_barrier && state_held) ? "  OK\n" : "  FAIL\n");
	if (publishes_after != publishes_at_barrier) { std::cerr << "FAIL: a late publish crossed the stop barrier\n"; failures++; }
	if (!state_held) { std::cerr << "FAIL: state left STANDBY after the barrier (late publish?)\n"; failures++; }

	// --- bounded re-init (§S4.4.3): Init with a slow collect in flight must return
	// in bounded time (the sync join waits at most one transaction), and a fresh
	// collector must be alive afterwards. Resume first so a collect really IS in
	// flight when Init lands (Standby left the collector stopped); with txn >= period
	// the collector is always mid-transaction, so the join takes the documented
	// pathological path (publish blocked on the monitor held by the joiner, resolved
	// by the 3.2 s monitor timeout) — bounded, not hung.
	dev.command_inout("Resume");
	int resumed_turns = count_of(read_log(log), "turn");
	if (!wait_until(3000, [&] { return count_of(read_log(log), "turn") > resumed_turns; }))
		{ std::cerr << "FAIL: collector did not resume before re-init\n"; failures++; }
	auto t0 = steady_clock::now();
	dev.command_inout("Init");
	long init_ms = duration_cast<milliseconds>(steady_clock::now() - t0).count();
	bool bounded = init_ms < 4000;   // <= the 3.2 s monitor-timeout ceiling (§S4.4.3)
	std::cout << "(re-init) Init returned in " << init_ms << " ms"
			<< (bounded ? "  OK\n" : "  FAIL\n");
	if (!bounded) { std::cerr << "FAIL: Init did not complete in bounded time\n"; failures++; }
	int turns_before = count_of(read_log(log), "turn");
	bool alive = wait_until(3000, [&] { return count_of(read_log(log), "turn") > turns_before; });
	std::cout << "(re-init) new collector alive = " << (alive ? "yes  OK\n" : "no  FAIL\n");
	if (!alive) { std::cerr << "FAIL: no collector after Init (respawn failed)\n"; failures++; }
	if (dev.state() != Tango::ON) { std::cerr << "FAIL: not ON after re-init\n"; failures++; }

	// --- double Init: two re-inits back to back, both bounded, no crash.
	for (int i = 0; i < 2; i++) {
		auto d0 = steady_clock::now();
		dev.command_inout("Init");
		long ms = duration_cast<milliseconds>(steady_clock::now() - d0).count();
		if (ms >= 4000) { std::cerr << "FAIL: double-Init pass " << i << " took " << ms << " ms\n"; failures++; }
	}
	bool alive2 = wait_until(3000, [&] { return count_of(read_log(log), "turn") > 0; });
	std::cout << "(double Init) collector alive after = " << (alive2 ? "yes  OK\n" : "no  FAIL\n");
	if (!alive2) { std::cerr << "FAIL: no collector after double Init\n"; failures++; }

	// --- orphan invariant across every re-init above.
	auto ev = read_log(log);
	bool clean = orphan_free(ev);
	std::cout << "(orphan check) no turn between a deinit and the next init = "
			<< (clean ? "yes  OK\n" : "no  FAIL\n")
			<< "  (init=" << count_of(ev, "init") << " deinit=" << count_of(ev, "deinit")
			<< " turn=" << count_of(ev, "turn") << ")\n";
	if (!clean) { std::cerr << "FAIL: a turn survived a join (orphan collector thread)\n"; failures++; }

	return failures;
}

int main(int argc, char *argv[])
{
	if (argc < 4) { std::cerr << "usage: lifecycle_client <url> <logpath> <armed|lifecycle>\n"; return 2; }
	const std::string url = argv[1];
	const std::string log = argv[2];
	const std::string mode = argv[3];

	int failures = 0;
	try {
		if (mode == "armed")          failures = mode_armed(log);
		else if (mode == "lifecycle") failures = mode_lifecycle(url, log);
		else { std::cerr << "unknown mode: " << mode << "\n"; return 2; }
	}
	catch (Tango::DevFailed &e) {
		std::cerr << "FAIL: DevFailed: " << (e.errors.length() ? e.errors[0].desc : "empty") << "\n";
		return 1;
	}

	if (failures) return 1;
	std::cout << "lifecycle_client (" << mode << "): OK\n";
	return 0;
}
