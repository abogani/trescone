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

//-----------------------------------------------------------------------------
// Tango framework hooks: lifecycle
//-----------------------------------------------------------------------------

void Device::init_device(void)
{
	try {
		init();
		initialize();
	}
	catch (Tango::DevFailed &e) {
		set_impl(Tango::FAULT, __PRETTY_FUNCTION__, true,
				std::string("Initialization failed: ") + std::string(e.errors[0].desc));
	}
	catch (std::exception &e) {
		set_impl(Tango::FAULT, __PRETTY_FUNCTION__, true,
				std::string("Initialization failed: ") + e.what());
	}
	catch (...) {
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

void Device::set_impl(Tango::DevState st, const char *pr_func, const bool is_comm_fault, const std::string &new_status)
{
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
