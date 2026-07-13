// Scenario 7 — memorized (§S6.2.7). A file database seeds Setpoint's memorized
// write value; on startup Tango restores it via a real write (§S4.4.5) — monitor +
// comm-lock, no special case. The collector does NOT assume the instrument is
// already restored: it reads the wire as-is, and the turn after the restore
// resamples the seeded value (readback = truth from the turn). So the restored
// value becomes visible in the read at most one period after the restore.
#include <tango/tango.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

using namespace std::chrono;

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

int main(int argc, char *argv[])
{
	if (argc < 3) { std::cerr << "usage: memorized_client <url> <seed>\n"; return 2; }
	const std::string url = argv[1];
	const double seed = std::atof(argv[2]);

	int failures = 0;
	try {
		Tango::DeviceProxy dev(url);

		// The restore is a write into the instrument; the collector resamples it
		// within a period. Poll well past one period (deadline + polling, §S6.3).
		bool restored = wait_until(2000, [&] {
			Tango::DeviceAttribute r = dev.read_attribute("Setpoint");
			double v = 0.0; r >> v;
			return v == seed;
		});
		Tango::DeviceAttribute r = dev.read_attribute("Setpoint");
		double v = 0.0; r >> v;
		std::cout << "Setpoint after restore = " << v << " (seed " << seed << ")"
				<< (restored ? "  OK\n" : "  FAIL\n");
		if (!restored) { std::cerr << "FAIL: memorized Setpoint never resampled to the seed\n"; failures++; }

		// The collector is alive and turning (a good turn asserts ON).
		if (dev.state() != Tango::ON) {
			std::cerr << "FAIL: expected ON (collector turning), got "
					<< Tango::DevStateName[dev.state()] << "\n";
			failures++;
		}
	}
	catch (Tango::DevFailed &e) {
		std::cerr << "FAIL: DevFailed: " << e.errors[0].desc << "\n";
		return 1;
	}

	if (failures) return 1;
	std::cout << "memorized_client: OK\n";
	return 0;
}
