//=============================================================================
//
// file :        device.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/device.h"

#include <algorithm>
#include <chrono>
#include <exception>
#include <iterator>
#include <thread>

namespace Trescone {

Device::Device(Tango::DeviceClass *cl, const char *s) : Tango::Device_6Impl(cl, s)
{
	comm_fault = false;
	initialized = false;

	// Give each log appender a Trescone conversion pattern. set_layout takes
	// ownership, so allocate one layout per appender (ceded to log4tango).
	log4tango::AppenderList apl = get_logger()->get_all_appenders();
	for (auto *app : apl) {
		log4tango::PatternLayout *pl = new log4tango::PatternLayout();
		pl->set_conversion_pattern("%R.%d{%l} %p %c %m");
		app->set_layout(pl);
	}
}

// Backstop for process shutdown (§S4.4.4a): the kernel destroys the devices
// without calling delete_device() (F9), so deinit_once()'s join never runs.
// Here the device monitor is free, so the join lasts at most one turn. A turn
// already in flight when the derived destructor has already run may still touch
// the author's members (declared limitation §S4.4.4c; mitigation: the author
// calls stop_collector() at the top of their own destructor).
Device::~Device(void)
{
	stop_and_join();
}

//-----------------------------------------------------------------------------
// Tango framework hooks: lifecycle
//-----------------------------------------------------------------------------

void Device::init_device(void)
{
	// in_init routes start_collector() to the armed-start path; a fresh entry
	// disarms any period a prior (failed) attempt left behind. A failed init
	// therefore leaves collector_armed_ms == 0: the thread is never spawned
	// (initialize() is not reached), so "init failed ⇒ collector never ran"
	// is structural (§S4.4.1).
	in_init = true;
	collector_armed_ms = 0;
	try {
		init();
		initialize();
		in_init = false;
	}
	catch (Tango::DevFailed &e) {
		in_init = false;
		collector_armed_ms = 0;
		set_impl(Tango::FAULT, __PRETTY_FUNCTION__, true,
				std::string("Initialization failed: ") + std::string(e.errors[0].desc));
	}
	catch (std::exception &e) {
		in_init = false;
		collector_armed_ms = 0;
		set_impl(Tango::FAULT, __PRETTY_FUNCTION__, true,
				std::string("Initialization failed: ") + e.what());
	}
	catch (...) {
		in_init = false;
		collector_armed_ms = 0;
		set_impl(Tango::FAULT, __PRETTY_FUNCTION__, true,
				"Initialization failed: unknown exception");
	}
}

// deinit() is anchored to the only 10.4 teardown site that calls a hook on the
// live device: delete_device(), invoked on Init / DevRestart. This idempotent
// helper runs deinit() at most once per successful init and never propagates.
//
// Note: Tango 10.4 offers no working hook to run the author's deinit() on
// process shutdown -- delete_dev is non-virtual, and a virtual call from the
// base destructor would resolve to the empty Device::deinit(). Shutdown
// resource release is therefore left to the OS (deliberate limitation).
void Device::deinit_once(void)
{
	if (!initialized)
		return;
	initialized = false;
	// Ordered teardown (§S4.4.3): stop + barrier + synchronous join BEFORE the
	// author's deinit(), so the connection is dismantled with the certainty
	// that no collect() is still touching it. On Init/DevRestart this runs
	// under the device monitor; a collector stuck acquiring it to publish is
	// bounded by the monitor's own 3.2 s timeout (its AutoTangoMonitor throws
	// API_CommandTimedOut, the loop sees the stop and exits).
	stop_and_join();
	try {
		deinit();
	}
	catch (Tango::DevFailed &e) {
		ERROR << e.errors[0].desc;
	}
	catch (std::exception &e) {
		ERROR << e.what();
	}
	catch (...) {
		ERROR << "unknown exception";
	}
}

void Device::delete_device(void)
{
	// Give the author a veto on teardown (Init / DevRestart): is_init_allowed()
	// denies by throwing, which propagates and aborts the restart. Only
	// meaningful while the device is up, so it is gated on the init state.
	if (is_initialized())
		is_init_allowed();
	deinit_once();
}

void Device::always_executed_hook(void)
{
	if (!is_initialized())
		return;

	try {
		always_executed();
	}
	catch (Tango::DevFailed &e) {
		set_impl(Tango::FAULT, __PRETTY_FUNCTION__, true, std::string(e.errors[0].desc));
	}
	catch (std::exception &e) {
		set_impl(Tango::FAULT, __PRETTY_FUNCTION__, true, std::string(e.what()));
	}
	catch (...) {
		set_impl(Tango::FAULT, __PRETTY_FUNCTION__, true, "unknown exception");
	}
}

//-----------------------------------------------------------------------------
// Tango framework hooks: attribute hardware access and request gating
//-----------------------------------------------------------------------------

void Device::_attr_hardware(std::vector<long> &attr_list_id, Tango::AttReqType req)
{
	if (!is_initialized())
		throw_exception("Device isn't properly initialized");

	attr_list.clear();
	for (unsigned long i = 0; i < attr_list_id.size(); i++)
		attr_list.insert(get_device_attr()->get_attr_by_ind(attr_list_id[i]).get_name());

	for (const auto &name : attr_list)
		is_attr_hardware_allowed(name, req);
}

void Device::read_attr_hardware(std::vector<long> &attr_list_id)
{
	_attr_hardware(attr_list_id, Tango::READ_REQ);
	read_hardware();
}

void Device::write_attr_hardware(std::vector<long> &attr_list_id)
{
	_attr_hardware(attr_list_id, Tango::WRITE_REQ);
	write_hardware();
}

void Device::is_attr_hardware_allowed(const std::string &name, Tango::AttReqType type)
{
	attribute.at(name)(type);
}

void Device::is_default_allowed(Tango::AttReqType type)
{
	DEBUG << "entering...";
	(void)type;

	if (comm_fault)
		throw_exception("Not allowed due communication failure");

	if (!is_initialized())
		throw_exception("Not allowed due failed initialization");

	if (get_state() == Tango::UNKNOWN)
		throw_exception("Not allowed due hardware never reached");
}

bool Device::_requested(std::set<std::string> &attr_req)
{
	if (std::includes(attr_list.begin(), attr_list.end(), attr_req.begin(), attr_req.end())) {
		std::set<std::string> ret;
		std::set_difference(attr_list.begin(), attr_list.end(), attr_req.begin(), attr_req.end(),
				std::inserter(ret, ret.begin()));
		attr_list = ret;
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// State machine
//-----------------------------------------------------------------------------

// True iff the caller is the collector thread AND the stop barrier is up: a
// publish()/set_* from a collector we have already told to stop is silently
// dropped (§S4.4.2), so no stale value or fault survives stop_collector().
// Outside the collector thread it is always false — a request-thread set_* or
// publish() is never discarded.
//
// The stop flag is tested FIRST: collector_tid is a plain member written at
// spawn under the device monitor, and it is read here only once the barrier is
// up. The stop is raised under the monitor (stop_collector) or before the join
// (stop_and_join), always after the spawn that wrote collector_tid; so any
// caller that observes collector_stop == true under the monitor also sees the
// established collector_tid — no torn read.
bool Device::collector_discard(void)
{
	return collector_stop.load() && std::this_thread::get_id() == collector_tid;
}

void Device::set_impl(Tango::DevState st, const char *pr_func, const bool is_comm_fault, const std::string &new_status)
{
	// Auto-locking (F7): set_on()/set_comm_fault()/… are safe even called bare
	// from collect(). Reentrant where the monitor is already held (skel's
	// always_executed under the device monitor).
	Tango::AutoTangoMonitor sync(this, true);
	if (collector_discard())
		return;

	std::string msgtolog;
	bool changed = false;

	comm_fault = is_comm_fault;

	if (get_state() != st) {
		set_state(st);
		msgtolog += "State changed to: " + std::string(Tango::DevStateName[st]) + " ";
		changed = true;
	}

	if (get_status() != new_status) {
		set_status(new_status);
		msgtolog += "Status changed to: " + new_status;
		changed = true;
	}

	if (changed) {
		switch (st) {
			case Tango::FAULT:
				ERROR_STREAM << pr_func << " " << msgtolog;
				break;
			default:
				DEBUG_STREAM << pr_func << " " << msgtolog;
				break;
		}
	}
}

void Device::set_init(const std::string &mesg, const char *pr_func)
{
	set_impl(INIT, pr_func == nullptr ? __PRETTY_FUNCTION__ : pr_func, false, mesg);
}

void Device::set_on(const std::string &mesg, const char *pr_func)
{
	set_impl(ON, pr_func == nullptr ? __PRETTY_FUNCTION__ : pr_func, false, mesg);
}

void Device::set_fault(const std::string &mesg, const char *pr_func)
{
	set_impl(FAULT, pr_func == nullptr ? __PRETTY_FUNCTION__ : pr_func, false, mesg);
}

void Device::set_off(const std::string &mesg, const char *pr_func)
{
	set_impl(OFF, pr_func == nullptr ? __PRETTY_FUNCTION__ : pr_func, false, mesg);
}

void Device::set_moving(const std::string &mesg, const char *pr_func)
{
	set_impl(MOVING, pr_func == nullptr ? __PRETTY_FUNCTION__ : pr_func, false, mesg);
}

void Device::set_standby(const std::string &mesg, const char *pr_func)
{
	set_impl(STANDBY, pr_func == nullptr ? __PRETTY_FUNCTION__ : pr_func, false, mesg);
}

void Device::set_comm_fault(const std::string &mesg, const char *pr_func)
{
	set_impl(FAULT, pr_func == nullptr ? __PRETTY_FUNCTION__ : pr_func, true, mesg);
}

void Device::set_alarm(const std::string &mesg, const char *pr_func)
{
	set_impl(ALARM, pr_func == nullptr ? __PRETTY_FUNCTION__ : pr_func, false, mesg);
}

void Device::set_open(const std::string &mesg, const char *pr_func)
{
	set_impl(OPEN, pr_func == nullptr ? __PRETTY_FUNCTION__ : pr_func, false, mesg);
}

void Device::set_close(const std::string &mesg, const char *pr_func)
{
	set_impl(CLOSE, pr_func == nullptr ? __PRETTY_FUNCTION__ : pr_func, false, mesg);
}

//-----------------------------------------------------------------------------
// Collector: opt-in, lifecycle and loop
//-----------------------------------------------------------------------------

void Device::start_collector(const unsigned int period_ms)
{
	if (period_ms == 0)
		throw_exception("Collector period must be greater than zero");

	// Already armed, or a thread that is running (spawned and not stopped):
	// changing the period is an explicit stop_collector() + start_collector().
	if (collector_armed_ms > 0 || (collector_thread.joinable() && !collector_stop.load()))
		throw_exception("Collector already armed or running");

	if (in_init) {
		collector_armed_ms = period_ms;   // armed start: spawn in initialize()
		return;
	}
	if (initialized) {
		spawn_collector(period_ms);        // post-init (e.g. a Resume command)
		return;
	}
	// Constructor, or a device whose init failed: no thread may be born.
	throw_exception("start_collector() is illegal from the constructor "
			"or on a device whose initialization failed");
}

void Device::stop_collector(void)
{
	// Signal + publication barrier under the device monitor, never a join
	// (§S4.4.2). The caller holds the monitor, so no collector publish is in
	// flight at the barrier instant; from here every publish()/set_* coming
	// from the collector thread is discarded. Idempotent, and disarms a
	// collector that was only armed (initialize() then finds nothing to spawn).
	Tango::AutoTangoMonitor sync(this, true);
	collector_armed_ms = 0;
	{
		std::lock_guard<std::mutex> lk(collector_cv_mutex);
		collector_stop.store(true);
	}
	collector_cv.notify_all();
}

// (Re)spawn the collector thread. A previous thread that was stopped but not
// yet joined (restart / the bounded patho case of §S4.4.3) is joined first —
// never deferred, or the old thread would do I/O during the new init(), and
// never detached, or the join has no safe "after". Then the stop flag is
// cleared, the arm consumed, and the thread registered together with its id.
void Device::spawn_collector(const unsigned int period_ms)
{
	if (collector_thread.joinable())
		collector_thread.join();
	collector_stop.store(false);
	collector_armed_ms = 0;
	collector_thread = std::thread(&Device::collector_loop, this, period_ms);
	collector_tid = collector_thread.get_id();
}

// Barrier + synchronous join, used by deinit_once() and the destructor. Unlike
// stop_collector() this waits for full termination, so no monitor is needed to
// close the publish window — the join is the stronger guarantee. Setting the
// flag under collector_cv_mutex is the barrier plus the no-lost-wakeup pairing
// with the loop's wait predicate.
void Device::stop_and_join(void)
{
	{
		std::lock_guard<std::mutex> lk(collector_cv_mutex);
		collector_stop.store(true);
	}
	collector_cv.notify_all();
	if (collector_thread.joinable())
		collector_thread.join();
}

// The error branch of the loop (§S4.3.2), exception-safe: if the stop is
// already up it is a no-op (the barrier discards it anyway); otherwise it
// faults the device with comm fault set, swallowing any exception — the
// pathological API_CommandTimedOut of §S4.4.3 must not escape the thread. The
// loop never exits by exception.
void Device::safe_fault(const std::string &msg)
{
	if (collector_stop.load())
		return;
	try {
		set_impl(Tango::FAULT, __PRETTY_FUNCTION__, true, msg);
	}
	catch (...) {
	}
}

void Device::collector_loop(const unsigned int period_ms)
{
	omni_thread::ensure_self es;   // omniORB identity for the thread's whole life (F4)
	const auto period = std::chrono::milliseconds(period_ms);
	auto next = std::chrono::steady_clock::now();
	for (;;) {
		// The kernel sets this before destroying the devices (F9): leave
		// without calling collect() so the backstop join returns at once.
		if (Tango::Util::instance()->is_svr_shutting_down())
			return;

		try {
			collect();
		}
		catch (Tango::DevFailed &e) { safe_fault(std::string(e.errors[0].desc)); }
		catch (std::exception &e)   { safe_fault(e.what()); }
		catch (...)                 { safe_fault("unknown exception"); }

		// Start-to-start cadence, no catch-up: a turn that overran the period
		// makes the next one start immediately (§S3).
		next = std::max(next + period, std::chrono::steady_clock::now());

		std::unique_lock<std::mutex> lk(collector_cv_mutex);
		if (collector_cv.wait_until(lk, next, [this] { return collector_stop.load(); }))
			return;   // stop requested: the barrier is up, the turn's result dies here
	}
}

//-----------------------------------------------------------------------------
// Exceptions, sleeps, init state
//-----------------------------------------------------------------------------

void Device::throw_exception_impl(const std::string &message, const char *pr_func)
{
	// Parenthesised so the function-like throw_exception macro does not fire.
	(Tango::Except::throw_exception)("Error", message, pr_func);
}

void Device::not_implemented_yet_impl(const char *pr_func)
{
	throw_exception_impl("Not implemented yet!", pr_func);
}

void Device::sleep(const unsigned int seconds)
{
	std::this_thread::sleep_for(std::chrono::seconds(seconds));
}

void Device::msleep(const unsigned int milliseconds)
{
	std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

bool Device::is_initialized(void)
{
	return initialized;
}

void Device::initialize(void)
{
	initialized = true;
	// Armed start (§S4.4.1): a start_collector() issued from init() only
	// recorded the period; now that init has succeeded the thread is born, with
	// its first collect() running right at spawn.
	if (collector_armed_ms > 0)
		spawn_collector(collector_armed_ms);
}

//-----------------------------------------------------------------------------
// Attribute and command registration internals
//-----------------------------------------------------------------------------

Tango::Attr* Device::get_attr(const char *name, AttrWriteType wtype, long dtype, AttrDataFormat format)
{
	Tango::MultiClassAttribute *mca = get_device_class()->get_class_attr();
	for (auto *a : mca->get_attr_list()) {
		if (a->get_name() == std::string(name)) {
			if (a->get_writable() != wtype || a->get_type() != dtype || a->get_format() != format)
				ERROR << "Two attribute with same name \"" << name
					<< "\" but different signature!";
			return a;
		}
	}
	return nullptr;
}

void Device::_add_attribute(Tango::Attr *attr_ptr, const AttrProps &props)
{
	Tango::UserDefaultAttrProp prop;
	if (props.unit) {
		prop.set_unit(props.unit);
		prop.set_display_unit(props.unit);
	}
	if (props.min_value)
		prop.set_min_value(props.min_value);
	if (props.max_value)
		prop.set_max_value(props.max_value);
	if (props.format)
		prop.set_format(props.format);
	if (props.description)
		prop.set_description(props.description);
	attr_ptr->set_default_properties(prop);

	if (props.memorized) {
		attr_ptr->set_memorized();
		attr_ptr->set_memorized_init(true);
	}

	Tango::DeviceImpl::add_attribute(attr_ptr);
}

Tango::Command* Device::get_command(const std::string &name, Tango::DeviceClass *tdc)
{
	for (auto *c : tdc->get_command_list())
		if (c->get_name() == name)
			return c;
	return nullptr;
}

void Device::_add_command(Tango::Command *new_cmd)
{
	Tango::DeviceClass *tdc = get_device_class();

	// Commands live at class level: the first device registers them, every
	// later registration (more devices, Init / DevRestart) is a no-op.
	if (get_command(new_cmd->get_name(), tdc) == nullptr)
		tdc->get_command_list().push_back(new_cmd);
	else
		delete new_cmd;
}

//-----------------------------------------------------------------------------
// Device properties
//-----------------------------------------------------------------------------

bool Device::_get_property(const std::string &name, Tango::DbData &dev_prop)
{
	dev_prop.push_back(Tango::DbDatum(name));

	if (Tango::Util::instance()->use_db())
		get_db_device()->get_property(dev_prop);

	return !dev_prop[0].is_empty() && dev_prop[0].value_string[0].length() != 0;
}

void Device::_put_property(const std::string &name, std::stringstream &val)
{
	Tango::DbDatum dbdatum_put(name);
	std::string tmp = val.str();
	dbdatum_put << tmp;

	Tango::DbData dbdata_put;
	dbdata_put.push_back(dbdatum_put);
	get_db_device()->put_property(dbdata_put);
}

} // namespace Trescone
