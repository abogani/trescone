//=============================================================================
//
// file :        device.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#pragma once

#include <tango/tango.h>
#include "trescone/attribute.h"
#include "trescone/command.h"
#include "trescone/logging.h"

#include <atomic>
#include <condition_variable>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>

namespace Trescone {

using Tango::DevState;
using Tango::AttReqType;
using Tango::AttrWriteType;
using Tango::AttrDataFormat;
using Tango::DevFailed;
using Tango::DispLevel;

// Tango constants surface as names (not macros): the call-site is unchanged.
using Tango::READ;
using Tango::READ_WITH_WRITE;
using Tango::WRITE;
using Tango::READ_WRITE;

using Tango::READ_REQ;
using Tango::WRITE_REQ;

using Tango::FAULT;
using Tango::OFF;
using Tango::ON;
using Tango::MOVING;
using Tango::STANDBY;
using Tango::INIT;
using Tango::ALARM;
using Tango::OPEN;
using Tango::CLOSE;

using Tango::OPERATOR;
using Tango::EXPERT;

// Static per-attribute configuration, passed once at add_attribute() time.
// Every field is optional: a null const char* leaves that Tango property unset.
// Designated initialisers give named, order-tolerant call sites.
struct AttrProps
{
	const char *unit        = nullptr;
	const char *min_value   = nullptr;
	const char *max_value   = nullptr;
	const char *format      = nullptr;
	const char *description = nullptr;
	DispLevel   level       = OPERATOR;
	bool        memorized   = false;
};

// Author-facing helpers that capture the calling function for the error text.
#define throw_exception(x) throw_exception_impl(x, __PRETTY_FUNCTION__)
#define not_implemented_yet() not_implemented_yet_impl(__PRETTY_FUNCTION__)

// The single device base class: derives directly from Tango::Device_6Impl and
// overrides the framework hooks itself.
class Device : public Tango::Device_6Impl
{
	public:
		Device(Tango::DeviceClass*, const char*);
		~Device(void) override;   // backstop: stop + join the collector (§S4.4.4a)

		// Tango framework hooks. Public because the framework and the device
		// factory drive them.
		void init_device(void) override;
		void delete_device(void) override;
		void always_executed_hook(void) override;
		void read_attr_hardware(std::vector<long>&) override;
		void write_attr_hardware(std::vector<long>&) override;

		// The shared state/health gate: the fallback allow-function of every
		// attribute and command. Public because the Command template (which
		// stays decoupled from this header) calls it on the author's class.
		virtual void is_default_allowed(AttReqType type = READ_REQ);

	protected:
		// User lifecycle hooks.
		virtual void is_init_allowed(void) {}
		virtual void init(void) {}
		virtual void always_executed(void) {}
		virtual void read_hardware(void) {}
		virtual void write_hardware(void) {}
		virtual void deinit(void) {}

		// The collector: an optional, library-owned thread that refreshes
		// attribute members OUTSIDE the device monitor. Opt in from init() with
		// start_collector(); collect() runs one turn; values reach the members
		// only through publish(), state through the set_* helpers. See README
		// «The collector» and CONTEXT. (Surface only: the thread is wired in a
		// later lot — nothing here starts a collector yet.)
		virtual void collect(void) {}
		void start_collector(const unsigned int period_ms);
		void stop_collector(void);
		template<class F> void publish(F&&); // definition below

		void not_implemented_yet_impl(const char*);
		void throw_exception_impl(const std::string&, const char*);

		void sleep(const unsigned int);
		void msleep(const unsigned int);
		bool is_initialized(void);

		template<class C, class T> void add_attribute(const char*, AttrWriteType,
				T C::*, const AttrProps& = {});
		template<class C, class T> void add_attribute(const char*, AttrWriteType,
				T C::*, void (C::*)(AttReqType), const AttrProps& = {});

		template<class O, class C, class I> void add_command(const char*, O (C::*)(I&),
				void (C::*)(void) = nullptr, const char* = "", const char* = "");
		template<class O, class C> void add_command(const char*, O (C::*)(void),
				void (C::*)(void) = nullptr, const char* = "", const char* = "");

		// Device properties: the two-argument form throws if the property is
		// missing or empty, the three-argument form falls back to a default.
		template<class T> void get_property(const std::string&, T&);
		template<class T> void get_property(const std::string&, T&, const T&);
		template<class T> void put_property(const std::string&, T&);

		void set_init(const std::string & = "The Device is in INIT state", const char * = nullptr);
		void set_on(const std::string & = "The Device is in ON state", const char * = nullptr);
		void set_fault(const std::string & = "The Device is in FAULT state", const char * = nullptr);
		void set_off(const std::string & = "The Device is in OFF state", const char * = nullptr);
		void set_moving(const std::string & = "The Device is in MOVING state", const char * = nullptr);
		void set_standby(const std::string & = "The Device is in STANDBY state", const char * = nullptr);
		void set_comm_fault(const std::string & = "The Device is in COMMUNICATION FAULT state", const char * = nullptr);
		void set_alarm(const std::string & = "The Device is in ALARM state", const char * = nullptr);
		void set_open(const std::string & = "The Device is in OPEN state", const char * = nullptr);
		void set_close(const std::string & = "The Device is in CLOSE state", const char * = nullptr);

		// True iff every named attribute is in the pending request set (and
		// consumes them). One variadic form covers any arity; is_requested is
		// the single-attribute spelling.
		template<class... Args> bool are_requested(const Args&... names) {
			std::set<std::string> attr_req{ std::string(names)... };
			return _requested(attr_req); };
		inline bool is_requested(const std::string &s1) { return are_requested(s1); };

		bool comm_fault;

	private:
		void initialize(void);
		void deinit_once(void);   // idempotent: runs deinit() at most once per init
		bool initialized;

		// Collector state (nomi liberi, semantica normativa §S5.1). Lock order:
		// device monitor → collector_cv_mutex; the loop takes collector_cv_mutex
		// only when it does not hold the monitor. collector_stop is atomic:
		// written under the monitor AND under collector_cv_mutex (barrier + no
		// lost wakeup), read by the barrier under the monitor and by the cv
		// predicate.
		void collector_loop(const unsigned int period_ms);  // the thread body
		void spawn_collector(const unsigned int period_ms); // (re)spawn: join a
						// stopped-but-unjoined thread, arm off, thread + tid
		void stop_and_join(void);       // barrier + synchronous join (deinit, dtor)
		void safe_fault(const std::string&);   // exception-safe error branch
		bool collector_discard(void);   // true: caller is the collector thread
						// and the stop barrier is up
		std::thread collector_thread;
		std::thread::id collector_tid;
		std::condition_variable collector_cv;
		std::mutex collector_cv_mutex;         // guards the cv predicate only
		std::atomic<bool> collector_stop{false};
		unsigned int collector_armed_ms = 0;   // armed period; 0 = not armed
		bool in_init = false;                  // init_device() in progress

		void is_attr_hardware_allowed(const std::string&, Tango::AttReqType);
		bool _requested(std::set<std::string>&);
		void _attr_hardware(std::vector<long>&, Tango::AttReqType);
		void set_impl(Tango::DevState, const char *, const bool, const std::string&);

		Tango::Attr* get_attr(const char*, AttrWriteType, long, AttrDataFormat);
		void _add_attribute(Tango::Attr*, const AttrProps&);
		Tango::Command* get_command(const std::string&, Tango::DeviceClass*);
		void _add_command(Tango::Command*);
		bool _get_property(const std::string&, Tango::DbData&);
		void _put_property(const std::string&, std::stringstream&);

		// Per-attribute allow-gate, keyed by attribute name.
		std::map<std::string, std::function<void(AttReqType)>> attribute;
		std::set<std::string> attr_list;
};

template<class C, class T> void Device::add_attribute(const char *name, AttrWriteType attr_type,
		T C::*data_ptr, const AttrProps &props)
{
	// The cast fixes C for deduction (a base member pointer converts to a
	// derived one, but conversions do not participate in deduction).
	add_attribute(name, attr_type, data_ptr,
			static_cast<void (C::*)(AttReqType)>(&Device::is_default_allowed), props);
}

template<class C, class T> void Device::add_attribute(const char *name, AttrWriteType attr_type,
		T C::*data_ptr, void (C::*allow_fpt)(AttReqType), const AttrProps &props)
{
	using A = Attr<C,T>;

	if (get_attr(name, attr_type, A::data_type, A::format) == nullptr)
		_add_attribute(new A(name, attr_type, data_ptr, props.level), props);

	attribute[name] = [this, allow_fpt](AttReqType type) {
		(static_cast<C*>(this)->*allow_fpt)(type);
	};
}

template<class O, class C, class I> void Device::add_command(const char *name, O (C::*exec_fpt)(I&),
		void (C::*allow_fpt)(void), const char *idesc, const char *odesc)
{
	_add_command(new Command<O,C,I>(name, exec_fpt, allow_fpt, idesc, odesc));
}

template<class O, class C> void Device::add_command(const char *name, O (C::*exec_fpt)(void),
		void (C::*allow_fpt)(void), const char *idesc, const char *odesc)
{
	_add_command(new Command<O,C,void>(name, exec_fpt, allow_fpt, idesc, odesc));
}

template<class T> void Device::get_property(const std::string &name, T &ret)
{
	Tango::DbData dev_prop;
	if (!_get_property(name, dev_prop))
		throw_exception("Missing or empty " + name + " device property");
	dev_prop[0] >> ret;
}

template<class T> void Device::get_property(const std::string &name, T &ret, const T &fallback)
{
	Tango::DbData dev_prop;
	if (_get_property(name, dev_prop))
		dev_prop[0] >> ret;
	else
		ret = fallback;
}

template<class T> void Device::put_property(const std::string &name, T &in)
{
	std::stringstream val;
	val << in;
	_put_property(name, val);
}

// The single gate for assigning members from outside the device monitor. The
// force=true monitor makes it correct even in NO_SYNC (F5); ensure_self is
// folded into the monitor, so it is correct from never-registered threads (F4).
// Reentrant where the lock is already held (write_hardware doing an echo). The
// collector_discard() barrier drops closures from a stopped collector thread.
template<class F> void Device::publish(F &&f)
{
	Tango::AutoTangoMonitor sync(this, true);
	if (collector_discard())
		return;
	std::forward<F>(f)();
}

} // namespace Trescone
