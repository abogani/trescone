// Scenario 1 — decoupling under saturation (§S6.2.1). Run with COLLECTOR_TXN_MS
// =2000 and COLLECTOR_PERIOD_MS=100: the collector is always mid-transaction
// (2 s wire I/O, 100 ms period => no recovery). If the library held the device
// monitor across that I/O, every client request would stall ~2 s. It does not —
// the wire is behind the author's comm_lock, the monitor is free — so requests
// return in ~RTT. Assert every read/command latency < 1000 ms (>> RTT, << the
// 2000 ms a monitor-holding bug would show; margin >> 5x RTT, §S6.3).
#include <tango/tango.h>

#include <chrono>
#include <iostream>
#include <string>

using namespace std::chrono;

static const long BUDGET_MS = 1000;   // << the 2000 ms transaction
static const int  N = 20;             // reads/commands under saturation

int main(int argc, char *argv[])
{
	if (argc < 2) { std::cerr << "usage: decoupling_client <device-url>\n"; return 2; }

	int failures = 0;
	long worst_ms = 0;
	try {
		Tango::DeviceProxy dev(argv[1]);

		// Hammer a mix of reads and a command, back to back, while the collector
		// is saturated. Each call is timed; the worst must clear the budget.
		for (int i = 0; i < N; i++) {
			auto t0 = steady_clock::now();
			if (i % 4 == 3) {
				// A command round-trip (State) as well as attribute reads.
				dev.state();
			} else {
				Tango::DeviceAttribute r = dev.read_attribute("Counter");
				Tango::DevLong64 v = 0; r >> v;
			}
			long ms = duration_cast<milliseconds>(steady_clock::now() - t0).count();
			if (ms > worst_ms) worst_ms = ms;
			if (ms >= BUDGET_MS) {
				std::cerr << "FAIL: request " << i << " took " << ms
						<< " ms (>= " << BUDGET_MS << ", monitor held across I/O?)\n";
				failures++;
			}
		}
		std::cout << "worst request latency under saturation = " << worst_ms
				<< " ms (budget " << BUDGET_MS << ")\n";
	}
	catch (Tango::DevFailed &e) {
		std::cerr << "FAIL: DevFailed: " << e.errors[0].desc << "\n";
		return 1;
	}

	if (failures) return 1;
	std::cout << "decoupling_client: OK\n";
	return 0;
}
