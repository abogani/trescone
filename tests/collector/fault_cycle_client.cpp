// Scenario 3 — fault cycle (§S6.2.3). Break makes every collect() transaction
// throw: within a period the loop's catch flips the device to FAULT + comm_fault
// and the gate rejects reads. Fix clears it: the device returns to ON, reads are
// served again, and Counter climbs past its pre-fault value — proof the loop
// SURVIVED the exceptions and was never killed.
#include <tango/tango.h>

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

using namespace std::chrono;

static Tango::DevLong64 read_counter(Tango::DeviceProxy &dev)
{
	Tango::DeviceAttribute r = dev.read_attribute("Counter");
	Tango::DevLong64 v = 0; r >> v;
	return v;
}

template<class F>
static bool wait_until(int budget_ms, F pred)
{
	auto deadline = steady_clock::now() + milliseconds(budget_ms);
	do {
		if (pred()) return true;
		std::this_thread::sleep_for(milliseconds(20));
	} while (steady_clock::now() < deadline);
	return pred();
}

int main(int argc, char *argv[])
{
	if (argc < 2) { std::cerr << "usage: fault_cycle_client <device-url>\n"; return 2; }

	int failures = 0;
	try {
		Tango::DeviceProxy dev(argv[1]);

		// Baseline: ON and the loop advancing.
		if (dev.state() != Tango::ON) { std::cerr << "FAIL: expected ON at boot\n"; failures++; }
		Tango::DevLong64 c0 = read_counter(dev);
		bool advanced = wait_until(2000, [&] { return read_counter(dev) > c0; });
		if (!advanced) { std::cerr << "FAIL: loop not advancing before Break\n"; failures++; }
		Tango::DevLong64 pre_fault = read_counter(dev);

		// Break -> within a period, FAULT and the read gate closes.
		dev.command_inout("Break");
		bool faulted = wait_until(2000, [&] { return dev.state() == Tango::FAULT; });
		std::cout << "after Break state = " << Tango::DevStateName[dev.state()]
				<< (faulted ? "  OK\n" : "  FAIL\n");
		if (!faulted) { std::cerr << "FAIL: Break did not fault the device\n"; failures++; }

		bool gated = false;
		try { read_counter(dev); } catch (Tango::DevFailed &) { gated = true; }
		std::cout << "read during fault rejected = " << (gated ? "yes  OK\n" : "no  FAIL\n");
		if (!gated) { std::cerr << "FAIL: comm_fault gate did not reject the read\n"; failures++; }

		// Fix -> ON, read served, and Counter climbs past the pre-fault value: the
		// loop was never killed by the exceptions.
		dev.command_inout("Fix");
		bool recovered = wait_until(3000,
				[&] { return dev.state() == Tango::ON && read_counter(dev) > pre_fault; });
		std::cout << "after Fix state = " << Tango::DevStateName[dev.state()]
				<< " counter = " << (recovered ? read_counter(dev) : -1)
				<< (recovered ? "  OK\n" : "  FAIL\n");
		if (!recovered) { std::cerr << "FAIL: loop did not recover after Fix (thread died?)\n"; failures++; }
	}
	catch (Tango::DevFailed &e) {
		std::cerr << "FAIL: DevFailed: " << e.errors[0].desc << "\n";
		return 1;
	}

	if (failures) return 1;
	std::cout << "fault_cycle_client: OK\n";
	return 0;
}
