// Scenario 2 — round-trip + spectrum stress, the deterministic body of the gate
// race (§S6.2.2, §S7.3). Run with COLLECTOR_PERIOD_MS=10 (dense publishing).
//
//   Phase A (round-trip): two Counter reads spaced past the period advance — the
//     collector really is turning on its own.
//   Phase B (gate race): one thread read-hammers Wave and asserts every spectrum
//     is internally coherent (all cells equal — a torn read from marshalling
//     outside the monitor would show a mix); a second thread fires Init over and
//     over, re-initialising the device (deinit_once stop+join, then respawn)
//     while collect() is publishing. The release=true copy (§S6.2.2) must keep
//     every observed spectrum coherent through the churn.
//
// The runner repeats this whole client to form the gate race loop (§S7.3).
#include <tango/tango.h>

#include <atomic>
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

// Poll a predicate until true or the deadline lapses (deadline+polling, §S6.3).
template<class F>
static bool wait_until(int budget_ms, F pred)
{
	auto deadline = steady_clock::now() + milliseconds(budget_ms);
	do {
		if (pred()) return true;
		std::this_thread::sleep_for(milliseconds(5));
	} while (steady_clock::now() < deadline);
	return pred();
}

int main(int argc, char *argv[])
{
	if (argc < 2) { std::cerr << "usage: roundtrip_spectrum_client <device-url>\n"; return 2; }
	const std::string url = argv[1];

	int failures = 0;
	try {
		// Phase A — round-trip: the loop advances Counter on its own.
		{
			Tango::DeviceProxy dev(url);
			Tango::DevLong64 c0 = read_counter(dev);
			bool advanced = wait_until(2000, [&] { return read_counter(dev) > c0; });
			std::cout << "phase A: counter advanced from " << c0
					<< (advanced ? "  OK\n" : "  FAIL\n");
			if (!advanced) { std::cerr << "FAIL: collector did not advance Counter\n"; failures++; }
		}

		// Phase B — gate race: hammer Wave for coherence while Init churns the
		// device underneath. Each thread owns its DeviceProxy.
		std::atomic<bool> stop{false};
		std::atomic<int>  torn{0};        // incoherent spectra observed (must stay 0)
		std::atomic<long> reads{0};       // coherent Wave reads (progress witness)
		std::atomic<int>  inits{0};       // Init round-trips completed

		std::thread hammer([&] {
			Tango::DeviceProxy dev(url);
			while (!stop.load()) {
				try {
					Tango::DeviceAttribute r = dev.read_attribute("Wave");
					std::vector<double> w; r >> w;
					if (!w.empty()) {
						bool coherent = true;
						for (double x : w)
							if (x != w[0]) { coherent = false; break; }
						if (coherent) reads.fetch_add(1);
						else           torn.fetch_add(1);
					}
				}
				catch (Tango::DevFailed &) {
					// Transient during a re-init window: no data, not a torn read.
				}
			}
		});

		std::thread initer([&] {
			Tango::DeviceProxy dev(url);
			while (!stop.load()) {
				try {
					dev.command_inout("Init");
					inits.fetch_add(1);
				}
				catch (Tango::DevFailed &) {}
				std::this_thread::sleep_for(milliseconds(40));
			}
		});

		std::this_thread::sleep_for(milliseconds(2500));
		stop.store(true);
		hammer.join();
		initer.join();

		std::cout << "phase B: coherent Wave reads = " << reads.load()
				<< ", Init round-trips = " << inits.load()
				<< ", torn spectra = " << torn.load()
				<< ((torn.load() == 0 && reads.load() > 0 && inits.load() > 0) ? "  OK\n" : "  FAIL\n");
		if (torn.load() != 0) { std::cerr << "FAIL: observed a torn spectrum (marshalling raced publish)\n"; failures++; }
		if (reads.load() == 0) { std::cerr << "FAIL: no coherent Wave read landed (device never usable)\n"; failures++; }
		if (inits.load() == 0) { std::cerr << "FAIL: no Init completed (re-init path never exercised)\n"; failures++; }
	}
	catch (Tango::DevFailed &e) {
		std::cerr << "FAIL: DevFailed: " << e.errors[0].desc << "\n";
		return 1;
	}

	if (failures) return 1;
	std::cout << "roundtrip_spectrum_client: OK\n";
	return 0;
}
