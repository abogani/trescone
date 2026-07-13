// The single instrumented device behind the whole tests/collector/ suite
// (§S6.1). One device drives every scenario; each scenario is a client .cpp
// plus the env knobs that shape this device's behaviour at boot:
//
//   COLLECTOR_PERIOD_MS  period handed to start_collector()          (def 100)
//   COLLECTOR_TXN_MS     duration of one fake-instrument transaction (def 0)
//   COLLECTOR_LOG        path of the lifecycle log, empty = off      (def off)
//   COLLECTOR_FAIL_INIT  if set, init() throws AFTER start_collector (armed
//                        start: the thread must never spawn)
//
// The "instrument" is a fake wire behind comm_lock: every access is a
// transaction of COLLECTOR_TXN_MS held under the lock, so the collector and the
// request-side I/O contend on the wire, never on the device monitor. Attributes:
//   Counter  DevLong64   monotone, +1 per collector turn
//   Wave     spectrum    every cell = the turn's counter, so a torn read of the
//                        member (marshalling outside the monitor) is detectable
//   Setpoint DevDouble   READ_WRITE through the instrument (write -> wire, the
//                        read value is the truth the collector last sampled)
//   Pushed   DevDouble   canonical manual change-event pushed inside publish()
#pragma once

#include <trescone/device.h>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <sstream>
#include <thread>

using namespace Trescone;

class CollectorDev : public Device
{
	public:
		static constexpr long WAVE_N = 64;

		CollectorDev(Tango::DeviceClass *cl, const char *s) : Device(cl, s)
		{
			add_attribute("Counter",  READ,       &CollectorDev::counter);
			add_attribute("Wave",     READ,       &CollectorDev::wave);
			// Memorized so scenario 7 can seed its write value from a file db and
			// watch the collector resample it; harmless to the other scenarios,
			// which seed nothing (nothing to restore).
			add_attribute("Setpoint", READ_WRITE, &CollectorDev::setpoint, {.memorized=true});
			add_attribute("Pushed",   READ,       &CollectorDev::pushed);

			// Manual change events on Pushed (implemented=true, detect=false): the
			// collector is the only source of the event, pushed from publish().
			set_change_event("Pushed", true, false);

			// Control commands carry a permissive allow: recovery and lifecycle
			// control must work while the device is in comm_fault, which the
			// default gate would reject.
			add_command("Break",   &CollectorDev::cmd_break,   &CollectorDev::always_allowed);
			add_command("Fix",     &CollectorDev::cmd_fix,     &CollectorDev::always_allowed);
			add_command("Standby", &CollectorDev::cmd_standby, &CollectorDev::always_allowed);
			add_command("Resume",  &CollectorDev::cmd_resume,  &CollectorDev::always_allowed);
		}

		// §S4.4.4c: stop the collector at the very top of the author's dtor so the
		// residual-window turn cannot touch members being destroyed.
		~CollectorDev(void) override { stop_collector(); }

		void init(void) override
		{
			// Read the knobs afresh on every (re)init so a DevRestart honours the
			// environment the server was launched with.
			period_ms = env_uint("COLLECTOR_PERIOD_MS", 100);
			txn_ms    = env_uint("COLLECTOR_TXN_MS", 0);
			log_path  = env_str("COLLECTOR_LOG");
			fail_init = env_str("COLLECTOR_FAIL_INIT") != nullptr;

			// Reset both the published members and the fake instrument so a
			// DevRestart starts every counter from a clean zero.
			{
				std::lock_guard<std::mutex> tx(comm_lock);
				hw_counter  = 0;
				hw_setpoint = 0.0;
			}
			counter = 0;
			setpoint = 0.0;
			published_setpoint = 0.0;
			pushed = 0.0;
			for (auto &w : wave)
				w = 0.0;
			broken.store(false);

			log("init");
			set_on();

			// Armed start: the thread spawns only once init() has succeeded. When
			// COLLECTOR_FAIL_INIT is set we throw right after arming, so the armed
			// start must be dropped — a spawned collect() here is a bug.
			start_collector(period_ms);
			if (fail_init)
				throw_exception("COLLECTOR_FAIL_INIT: init() failed after arming the collector");
		}

		void deinit(void) override { log("deinit"); }

		void collect(void) override
		{
			log("turn");

			Tango::DevLong64 c;
			double sp;
			double wv[WAVE_N];
			{
				// One wire transaction under the author-owned comm lock, never held
				// across publish() (anti-ABBA, §S4.2.2). A failed instrument throws
				// here -> loop catch -> safe_fault -> FAULT + comm_fault.
				std::lock_guard<std::mutex> tx(comm_lock);
				if (broken.load())
					throw_exception("instrument transaction failed (broken)");
				txn_delay();
				c  = ++hw_counter;
				sp = hw_setpoint;
				for (long i = 0; i < WAVE_N; i++)
					wv[i] = static_cast<double>(c);
			}

			// One coherent batch under the monitor. The whole spectrum lands in a
			// single publish, so a reader either sees the old turn or the new one,
			// never a mix (the release=true copy defends the marshalling, §S6.2.2).
			publish([&] {
				counter = c;
				setpoint = sp;
				published_setpoint = sp;
				for (long i = 0; i < WAVE_N; i++)
					wave[i] = wv[i];
				pushed = static_cast<double>(c);
				set_on();   // a good turn asserts ON, clearing any lingering fault
				log("publish");
				// Best-effort canonical push (§S6.2.5b): the event is the only
				// source for Pushed, but the collector loop must never fault on the
				// event system — the first armed-start turn runs during server_init,
				// before events are ready, and there may be no subscribers. A
				// subscriber that never sees the event still fails scenario 5.
				try {
					push_change_event("Pushed", &pushed);
				} catch (Tango::DevFailed &) {}
			});
		}

		void write_hardware(void) override
		{
			// Request-side write of Setpoint. The framework has already copied the
			// written value into the member; push it to the wire, then restore the
			// member to the last value the collector sampled so the read reflects
			// the truth from a turn, not a bare echo (§S6.2.4a). The collector
			// republishes the new instrument value within a period or two.
			if (is_requested("Setpoint")) {
				const double w = setpoint;
				{
					std::lock_guard<std::mutex> tx(comm_lock);
					if (broken.load())
						throw_exception("instrument write failed (broken)");
					txn_delay();
					hw_setpoint = w;
				}
				setpoint = published_setpoint;
			}
		}

		// Control commands. always_allowed bypasses the state/health gate.
		void always_allowed(void) {}
		void cmd_break(void) { broken.store(true); }
		void cmd_fix(void)   { broken.store(false); }
		// The stop-barrier idiom (§S4.4.2): after this returns no collector publish
		// may flip the state back off STANDBY.
		void cmd_standby(void) { stop_collector(); set_standby(); }
		void cmd_resume(void)  { start_collector(period_ms); }

	protected:
		Tango::DevLong64 counter;
		Tango::DevDouble wave[WAVE_N];
		Tango::DevDouble setpoint;
		Tango::DevDouble pushed;

		// Author-owned wire lock: serialises the collector's reads and the
		// request-side writes on the fake instrument, held only around one
		// transaction, never across publish()/set_*().
		std::mutex comm_lock;

	private:
		// Fake-instrument state, guarded by comm_lock (the "wire").
		Tango::DevLong64 hw_counter = 0;
		double hw_setpoint = 0.0;
		std::atomic<bool> broken{false};

		// Last Setpoint the collector published; used to undo the write echo.
		// Written inside publish() and read in write_hardware(), both under the
		// device monitor.
		double published_setpoint = 0.0;

		unsigned int period_ms = 100;
		unsigned int txn_ms = 0;
		const char *log_path = nullptr;
		bool fail_init = false;

		std::mutex log_mutex;   // serialises the lifecycle log across threads

		void txn_delay(void)
		{
			if (txn_ms)
				std::this_thread::sleep_for(std::chrono::milliseconds(txn_ms));
		}

		// Lifecycle log in the style of deinit_dev: one timestamped line per event
		// (init/deinit/turn/publish), so a client can assert on turn counts, late
		// publishes and armed-start suppression (§S6.2.6). Off unless COLLECTOR_LOG
		// names a file.
		void log(const char *what)
		{
			if (!log_path)
				return;
			using namespace std::chrono;
			const auto now = duration_cast<milliseconds>(
					steady_clock::now().time_since_epoch()).count();
			std::ostringstream line;
			line << now << ' ' << what << '\n';
			std::lock_guard<std::mutex> g(log_mutex);
			std::ofstream(log_path, std::ios::app) << line.str();
		}

		static const char *env_str(const char *name) { return std::getenv(name); }
		static unsigned int env_uint(const char *name, unsigned int fallback)
		{
			const char *v = std::getenv(name);
			if (!v || !*v)
				return fallback;
			return static_cast<unsigned int>(std::strtoul(v, nullptr, 10));
		}
};
