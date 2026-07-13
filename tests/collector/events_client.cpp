// Scenario 5 — events (§S6.2.5). The library adds no event sugar; config and push
// are native (§S4.5). Three assertions:
//
//   (a) kernel-driven: native polling on a covered attribute (Counter) yields
//       change events that advance, and a fresh read is never far ahead of the
//       last event (data age ~ period + poll, §S4.3.1 / §S4.5.1).
//   (b) canonical push on Pushed: the collector pushes the event from inside
//       publish(); a subscriber receives it and a following read is coherent with
//       the pushed value (§S4.5.2).
//   (c) limit: subscribing to change events on State — which the library never
//       polls and never pushes — fails at subscribe, a deterministic witness of
//       "the library never pushes events" (§S4.5.4, §S8.2).
#include <tango/tango.h>

#include <atomic>
#include <chrono>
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

// Collects the latest DevLong64 change-event value and a running count.
class LongCb : public Tango::CallBack
{
	public:
		std::atomic<int>  events{0};
		std::atomic<long long> last{-1};
		void push_event(Tango::EventData *ev) override
		{
			if (ev->err || !ev->attr_value) return;
			try {
				Tango::DevLong64 v = 0; *ev->attr_value >> v;
				last.store(v);
				events.fetch_add(1);
			} catch (Tango::DevFailed &) {}
		}
};

class DoubleCb : public Tango::CallBack
{
	public:
		std::atomic<int>    events{0};
		std::atomic<double> last{-1.0};
		void push_event(Tango::EventData *ev) override
		{
			if (ev->err || !ev->attr_value) return;
			try {
				double v = 0.0; *ev->attr_value >> v;
				last.store(v);
				events.fetch_add(1);
			} catch (Tango::DevFailed &) {}
		}
};

int main(int argc, char *argv[])
{
	if (argc < 2) { std::cerr << "usage: events_client <device-url>\n"; return 2; }
	const std::string url = argv[1];

	int failures = 0;
	try {
		Tango::DeviceProxy dev(url);

		// (a) Kernel-driven: start native polling on Counter, ask for change events
		// on any change, subscribe. The collector advances Counter every period, so
		// each poll observes a change and the kernel pushes an event.
		dev.poll_attribute("Counter", 100);
		{
			Tango::AttributeInfoEx ai = dev.get_attribute_config("Counter");
			ai.events.ch_event.abs_change = "1";
			std::vector<Tango::AttributeInfoEx> cfg{ai};
			dev.set_attribute_config(cfg);
		}
		LongCb counter_cb;
		int sub_a = dev.subscribe_event("Counter", Tango::CHANGE_EVENT, &counter_cb);

		bool advanced = wait_until(3000, [&] { return counter_cb.events.load() >= 3; });
		long long ev_val = counter_cb.last.load();
		std::cout << "(a) kernel-driven Counter change events = " << counter_cb.events.load()
				<< ", last = " << ev_val << (advanced ? "  OK\n" : "  FAIL\n");
		if (!advanced) { std::cerr << "FAIL: no advancing kernel-driven change events on Counter\n"; failures++; }

		// Data age is bounded: a fresh read sits within a small number of periods of
		// the last event value (no unbounded staleness; §S4.3.1).
		Tango::DeviceAttribute r = dev.read_attribute("Counter");
		Tango::DevLong64 read_now = 0; r >> read_now;
		long long gap = static_cast<long long>(read_now) - ev_val;
		std::cout << "(a) read=" << read_now << " last_event=" << ev_val
				<< " gap=" << gap << (gap >= 0 && gap <= 20 ? "  OK\n" : "  FAIL\n");
		if (gap < 0 || gap > 20) { std::cerr << "FAIL: read/event gap out of bound (stale or inconsistent)\n"; failures++; }

		dev.unsubscribe_event(sub_a);

		// (b) Canonical push on Pushed: implemented=true lets subscribe pass the gate
		// without polling; the collector pushes from inside publish(). Receive an
		// event, then read coherently.
		DoubleCb pushed_cb;
		int sub_b = dev.subscribe_event("Pushed", Tango::CHANGE_EVENT, &pushed_cb);
		// The first (synchronous) event on subscribe carries the current value; wait
		// for a genuine pushed update beyond it.
		int base = pushed_cb.events.load();
		bool pushed = wait_until(3000, [&] { return pushed_cb.events.load() > base + 1; });
		double pv = pushed_cb.last.load();
		std::cout << "(b) pushed events = " << pushed_cb.events.load()
				<< ", last pushed = " << pv << (pushed ? "  OK\n" : "  FAIL\n");
		if (!pushed) { std::cerr << "FAIL: no canonical push received on Pushed\n"; failures++; }

		// A read after the push is coherent: Pushed tracks Counter (both set from the
		// same turn's counter c), so a fresh Pushed read is >= the last pushed value.
		Tango::DeviceAttribute rp = dev.read_attribute("Pushed");
		double read_pv = 0.0; rp >> read_pv;
		bool coherent = read_pv >= pv;
		std::cout << "(b) read Pushed = " << read_pv << " (>= last pushed " << pv << ")"
				<< (coherent ? "  OK\n" : "  FAIL\n");
		if (!coherent) { std::cerr << "FAIL: read after push not coherent with pushed value\n"; failures++; }
		dev.unsubscribe_event(sub_b);

		// (c) State is never polled and never pushed by the library: a non-stateless
		// subscribe must fail at subscribe time — the deterministic assertion of
		// "the library never pushes events".
		bool refused = false;
		DoubleCb state_cb;
		try {
			int sub_c = dev.subscribe_event("State", Tango::CHANGE_EVENT, &state_cb, false);
			dev.unsubscribe_event(sub_c);   // unreachable if the subscribe throws
		} catch (Tango::DevFailed &) {
			refused = true;
		}
		std::cout << "(c) subscribe to unpolled State refused = "
				<< (refused ? "yes  OK\n" : "no  FAIL\n");
		if (!refused) { std::cerr << "FAIL: subscribe on unpolled State did not fail\n"; failures++; }
	}
	catch (Tango::DevFailed &e) {
		std::cerr << "FAIL: DevFailed: " << (e.errors.length() ? e.errors[0].desc : "empty") << "\n";
		return 1;
	}

	if (failures) return 1;
	std::cout << "events_client: OK\n";
	return 0;
}
