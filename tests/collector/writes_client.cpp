// Scenario 4 — writes (§S6.2.4). The collector is read-only; writes and commands
// stay request-side, under the device monitor, DevFailed propagated synchronously
// (§S4.2). Two modes, driven by the env knobs the runner boots the server with:
//
//   fast (default knobs)  (a) write Setpoint -> OK, and within <= 2 periods the
//                             read reflects it as truth resampled from a turn, not
//                             a bare echo (the member is undone to the last
//                             published value, then republished by the collector).
//                         (b) Break -> the write's wire transaction throws, so the
//                             client gets a synchronous DevFailed.
//   contended (TXN_MS bounded) (c) honest contention: a write blocks on the
//                             author's comm_lock behind an in-flight collector
//                             transaction — bounded by ONE transaction, never by a
//                             whole period or a monitor held across the wire —
//                             while concurrent reads stay under 1 s.
//
// Note on 4c and the device monitor: request-side reads AND writes both run under
// the device monitor (Tango BY_DEVICE serialization, §S4.2) — unlike the collector,
// which never holds it across I/O (that decoupling is scenario 1). So a write's
// hold on the monitor DOES serialize concurrent reads; the collector design bounds
// that hold to one comm-lock transaction, not a whole period. This scenario is run
// with a bounded transaction so the "reads < 1 s" invariant is demonstrable: were
// the transaction saturated (>> monitor timeout) the reads would rightly block
// behind the write — that coupling is between two REQUESTS, which the collector
// never claimed to break (only collector-vs-request, proven in scenario 1).
#include <tango/tango.h>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

using namespace std::chrono;

static double read_setpoint(Tango::DeviceProxy &dev)
{
	Tango::DeviceAttribute r = dev.read_attribute("Setpoint");
	double v = 0.0; r >> v;
	return v;
}

static void write_setpoint(Tango::DeviceProxy &dev, double v)
{
	Tango::DeviceAttribute w("Setpoint", v);
	dev.write_attribute(w);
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

static unsigned env_uint(const char *name, unsigned fallback)
{
	const char *v = std::getenv(name);
	if (!v || !*v) return fallback;
	return static_cast<unsigned>(std::strtoul(v, nullptr, 10));
}

static int mode_fast(const std::string &url)
{
	int failures = 0;
	Tango::DeviceProxy dev(url);

	// (a) A write reaches the wire and the collector resamples it: within a couple
	// periods the read reflects the written value (truth from the turn, echo undone).
	const double target = 3.0;
	write_setpoint(dev, target);              // must not throw
	auto t0 = steady_clock::now();
	bool reflected = wait_until(2000, [&] { return read_setpoint(dev) == target; });
	long took = duration_cast<milliseconds>(steady_clock::now() - t0).count();
	std::cout << "(a) write Setpoint=" << target << " reflected after " << took
			<< " ms" << (reflected ? "  OK\n" : "  FAIL\n");
	if (!reflected) { std::cerr << "FAIL: written Setpoint never resampled by a turn\n"; failures++; }

	// (b) A broken instrument makes the write transaction throw: the client gets a
	// synchronous DevFailed, not a swallowed error.
	dev.command_inout("Break");
	bool threw = false;
	try { write_setpoint(dev, 5.0); }
	catch (Tango::DevFailed &) { threw = true; }
	std::cout << "(b) write while broken threw DevFailed = "
			<< (threw ? "yes  OK\n" : "no  FAIL\n");
	if (!threw) { std::cerr << "FAIL: write on broken instrument did not throw\n"; failures++; }
	dev.command_inout("Fix");

	return failures;
}

static int mode_contended(const std::string &url)
{
	int failures = 0;
	const unsigned txn = env_uint("COLLECTOR_TXN_MS", 2000);
	// The write waits for at most the in-flight collector transaction plus its own
	// transaction (bounded by the comm-lock, never by a whole recovery); budget it
	// generously at ~2 transactions with margin. The point is it is BOUNDED.
	const long write_budget = static_cast<long>(2 * txn + 1500);
	const long read_budget  = 1000;   // reads never touch the wire -> must stay fast

	std::atomic<bool> write_done{false};
	std::atomic<long> write_ms{-1};
	std::atomic<bool> write_ok{false};
	std::string write_err;

	// Writer: contends for the comm-lock behind the saturated collector.
	std::thread writer([&] {
		try {
			Tango::DeviceProxy wdev(url);
			auto t0 = steady_clock::now();
			write_setpoint(wdev, 7.0);
			write_ms.store(duration_cast<milliseconds>(steady_clock::now() - t0).count());
			write_ok.store(true);
		} catch (Tango::DevFailed &e) {
			write_err = e.errors.length() ? std::string(e.errors[0].desc) : "empty DevFailed";
		} catch (std::exception &e) {
			write_err = e.what();
		}
		write_done.store(true);
	});

	// Concurrent reads must return promptly while the writer is blocked on the wire.
	// Each read guards its own exception so a transient never unwinds past the join
	// below (a joinable thread destroyed on unwind would std::terminate).
	long worst_read = 0;
	try {
		Tango::DeviceProxy rdev(url);
		for (int i = 0; i < 20 && !write_done.load(); i++) {
			auto t0 = steady_clock::now();
			try {
				Tango::DeviceAttribute r = rdev.read_attribute("Counter");
				Tango::DevLong64 v = 0; r >> v;
			} catch (Tango::DevFailed &e) {
				std::cerr << "FAIL: concurrent read " << i << " threw: "
						<< (e.errors.length() ? e.errors[0].desc : "empty") << "\n";
				failures++;
			}
			long ms = duration_cast<milliseconds>(steady_clock::now() - t0).count();
			if (ms > worst_read) worst_read = ms;
			if (ms >= read_budget) {
				std::cerr << "FAIL: read " << i << " took " << ms
						<< " ms during write contention (blocked on the monitor?)\n";
				failures++;
			}
			std::this_thread::sleep_for(milliseconds(50));
		}
	} catch (Tango::DevFailed &e) {
		std::cerr << "FAIL: read setup threw: "
				<< (e.errors.length() ? e.errors[0].desc : "empty") << "\n";
		failures++;
	}

	writer.join();
	if (!write_err.empty()) std::cerr << "writer error: " << write_err << "\n";
	std::cout << "(c) worst concurrent read = " << worst_read << " ms (budget "
			<< read_budget << "), write completed in " << write_ms.load()
			<< " ms (budget " << write_budget << ")\n";
	if (!write_ok.load()) { std::cerr << "FAIL: contended write never completed\n"; failures++; }
	if (write_ms.load() > write_budget) {
		std::cerr << "FAIL: contended write took " << write_ms.load()
				<< " ms (> budget " << write_budget << ")\n";
		failures++;
	}
	return failures;
}

int main(int argc, char *argv[])
{
	if (argc < 3) { std::cerr << "usage: writes_client <device-url> <fast|contended>\n"; return 2; }
	const std::string url = argv[1];
	const std::string mode = argv[2];

	int failures = 0;
	try {
		if (mode == "fast")            failures = mode_fast(url);
		else if (mode == "contended")  failures = mode_contended(url);
		else { std::cerr << "unknown mode: " << mode << "\n"; return 2; }
	}
	catch (Tango::DevFailed &e) {
		std::cerr << "FAIL: DevFailed: " << e.errors[0].desc << "\n";
		return 1;
	}

	if (failures) return 1;
	std::cout << "writes_client (" << mode << "): OK\n";
	return 0;
}
