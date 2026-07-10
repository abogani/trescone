//=============================================================================
//
// file :        bridge.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include <csignal>
#include "trescone/bridge.h"
#include "trescone/attribute.h"
#include "trescone/logging.h"

namespace Trescone {

#define LOG_PTR Tango::DeviceImpl::get_logger()

extern volatile bool interrupted;
Bridge::Bridge(Tango::DeviceClass *cl, const char *s)
	: Tango::Device_4Impl(cl, s)
{
	comm_fault = false;
	initialized = false;

	Tango::DbData   prop_rw;
	prop_rw.push_back(Tango::DbDatum("Host"));
	prop_rw.push_back(Tango::DbDatum("Port"));
	get_db_device()->get_dbase()->get_property("Database", prop_rw);
	prop_rw[0] >> host_rw;
	prop_rw[1] >> port_rw;

	patternLayout = new log4tango::PatternLayout();
	patternLayout->set_conversion_pattern("%R.%d{%l} %p %c %m");

	log4tango::AppenderList::const_iterator cit;
	log4tango::AppenderList apl = get_logger()->get_all_appenders();
	for(cit = apl.begin(); cit != apl.end(); ++cit)
		(*cit)->set_layout(patternLayout);

	set_py_device(true);

	register_signal(SIGINT);
}

Bridge::~Bridge(void)
{
	unregister_signal(SIGINT);
}

void Bridge::delete_device(void)
{
	if (initialized)
		is_init_allowed();
	try {
		interrupt();
		deinitialize();
		deinit();
	}
	catch (Tango::DevFailed &e) {
		ERROR << e.errors[0].desc;
	}
}

void Bridge::init_device(void)
{
	try {
		uninterrupt();
		deinitialize();
		pre_init();
		init();
		initialize();
	}
	catch (Tango::DevFailed &e) {
		set_impl(Tango::FAULT, __PRETTY_FUNCTION__, 1,
				string("Initialization failed: ") + string(e.errors[0].desc));
	}
}

void Bridge::always_executed_hook(void)
{
	if (! is_initialized())
		return;

	try {
		always_executed();
	}
	catch (Tango::DevFailed &e) {
		set_impl(Tango::FAULT, __PRETTY_FUNCTION__, 1, string(e.errors[0].desc));
	}
}

void Bridge::_attr_hardware(vector<long> &attr_list_id, Tango::AttReqType req)
{
	if (! is_initialized())
		throw_exception("Device isn't properly initialized");

	attr_list.clear();
	for (unsigned long i=0; i<attr_list_id.size(); i++)
		attr_list.insert(get_device_attr()->get_attr_by_ind(attr_list_id[i]).get_name());

	set<string>::const_iterator cit;
	for (cit = attr_list.begin(); cit != attr_list.end(); ++cit)
		is_attr_hardware_allowed((*cit), req);
}

void Bridge::read_attr_hardware(vector<long> &attr_list_id)
{
	_attr_hardware(attr_list_id, Tango::READ_REQ);
	pre_read_hardware();
	read_hardware();
/*	if (! attr_list.empty()) {
		ERROR << "This is/there are attribute(s) reading(s) which isn't/aren't satisfied!";
		set<string>::iterator it;
		for (it = attr_list.begin(); it != attr_list.end(); ++it)
			ERROR << (*it);
	} */
}

void Bridge::write_attr_hardware(vector<long> &attr_list_id)
{
	_attr_hardware(attr_list_id, Tango::WRITE_REQ);

	set<string> copy_of_attr_list = attr_list;

	write_hardware();
	post_write_hardware(copy_of_attr_list);
/*	if (! attr_list.empty()) {
		ERROR << "This is/there are attribute(s) writing(s) which isn't/aren't satisfied!";
		set<string>::iterator it;
		for (it = attr_list.begin(); it != attr_list.end(); ++it)
			ERROR << (*it);
	} */
}

void Bridge::set_impl(Tango::DevState st, const char *pr_func, const bool is_comm_fault, const string& new_status)
{
	string msgtolog;
	bool changed = false;

	comm_fault = is_comm_fault;

	if (get_state() != st) {
		set_state(st);
		msgtolog += "State changed to: " + string(Tango::DevStateName[st]) + " ";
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

void Bridge::throw_exception_impl(const string& message, const char *pr_func)
{
#undef throw_exception
	Tango::Except::throw_exception("Error", message, pr_func);
#define throw_exception(x) throw_exception_impl(x,__PRETTY_FUNCTION__)
}

bool Bridge::_requested(set<string> &attr_req)
{
	if (includes(attr_list.begin(), attr_list.end(), attr_req.begin(), attr_req.end())) {
		set<string> ret;
		set_difference(attr_list.begin(), attr_list.end(), attr_req.begin(), attr_req.end(), inserter(ret, ret.begin()));
		attr_list = ret;
		return true;
	}
	return false;
}

void Bridge::sleep(const unsigned int seconds)
{
	msleep(seconds*1000);
}

void Bridge::msleep(const unsigned int milliseconds)
{
	for (unsigned int i=0; i <milliseconds; i++) {
		if (is_interrupted())
			throw_exception("Sleep interrupted!");
		else
			omni_thread::self()->sleep(0, 1000000);
	}
}

Tango::Database* Bridge::get_writeable_database(void)
{
	return new Tango::Database(host_rw, port_rw);
}

/*void Bridge::_get_all_requests(vector<string> &data)
{
	copy(attr_list.begin(), attr_list.end(), back_inserter(data));
	attr_list.clear();
}*/

bool Bridge::is_initialized(void)
{
	return initialized;
}

void Bridge::initialize(void)
{
	initialized = true;
}

void Bridge::deinitialize(void)
{
	initialized = false;
}

bool Bridge::is_interrupted(void)
{
	return interrupted;
}

extern int interrupt_pipefd[2];
void Bridge::interrupt(void)
{
	DEBUG << "entering...";

	if (! is_interrupted()) {
		interrupted = true;
		int d = 1; 
		if (int ret = ::write(interrupt_pipefd[1], &d, sizeof(d)) == -1)
			ERROR << "interrupt() error: " << ret;
	}
}

void Bridge::uninterrupt(void)
{
	DEBUG << "entering...";

 	if (is_interrupted()) {
		interrupted = false;
		int d;
		ssize_t ret = ::read(interrupt_pipefd[0], &d, sizeof(d));
		(void)ret;
	}
}

/*long Bridge::get_attribute_polling_period(string &name)
{
	vector<Tango::PollObj *>::iterator it = get_polled_obj_by_type_name(Tango::POLL_ATTR, name);
	return (*it)->get_upd_i();
}*/

void Bridge::signal_handler(long signo)
{
	DEBUG << "Handling signal n. " << signo;

	if (signo == 2) {
		deinitialize();
	}
}

} // namespace Trescone
