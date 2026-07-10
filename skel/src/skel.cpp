//=============================================================================
//
// file :        Skel.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "skel.h"
//#include <trescone/bitset.h>
//#include <trescone/socket.h>
//#include <trescone/serial.h>

#define LOG_PTR Tango::DeviceImpl::get_logger()

Skel::Skel(DeviceClass<void> *cl, const char *s) : Device(cl,s)//, Cycling(this)
{
	DEBUG << "entering...";
	
//	iface = NULL
//	chan = new omni_mutex();
//
//	current_attr = add_attribute("Current", READ_WRITE, &current, 1, &Skel::is_current_allowed, "A", "0");
//	currentset_attr = add_attribute("CurrentSet", READ, &currentset, 1, &Device::is_default_allowed, "A", "0");
//	voltage_attr = add_attribute("Voltage", READ_WRITE, &voltage, 1, &Skel::is_voltage_allowed, "V", "0");
//	voltageset_attr = add_attribute("VoltageSet", READ, &voltageset, 1, &Device::is_default_allowed, "V", "0");
//
//	add_attribute("IDN", READ, &idn);
//	add_attribute("PsStat", READ, status, 16);
//
//	add_command("On", &Skel::on, &Skel::is_onoffstandby_allowed);
//	add_command("Off", &Skel::off, &Skel::is_onoffstandby_allowed);
//	add_command("Standby", &Skel::standby, &Skel::is_onoffstandby_allowed);
//	add_command("Reset", &Skel::reset, &Skel::is_reset_allowed);
//	add_command("Abort", &Skel::abort, &Skel::is_abort_allowed);
//	add_command("StartCycling", &Skel::startcycling, &Skel::is_cycling_allowed);
//
//	temperature_history = new myhistory<float>();

#ifndef NDEBUG
//	add_command("SendCmd", &Skel::sendcmd);
#endif
}

//#ifndef NDEBUG
//string Skel::sendcmd(string cmd)
//{
//	string ret;
//	exec_query(ret, cmd);
//	return ret;
//}
//#endif

Skel::~Skel(void)
{
	DEBUG << "entering...";
	
//	delete chan;
//	delete temperature_history;
}

void Skel::deinit(void)
{
	DEBUG << "entering...";

//	if (iface) {
//		iface->close();
//		delete iface;
//		iface = NULL;
//	}
}

void Skel::init(void)
{
	DEBUG << "entering...";
	
//	// Retrieve configuration about cycling
//	double c1, c2, c3, c4, c5, c6;
//	unsigned long c7, c8;
//	get_property("CycStartCurr", c1);
//	get_property("CycEndCurr", c2);
//	get_property("CycMinCurr", c3);
//	get_property("CycMaxCurr", c4);
//	get_property("CycRampSlopeCurr", c5);
//	get_property("CycStepTime", c6);
//	get_property("CycNumTimes", c7);
//	get_property("CycWaitTime", c8);
//	Cycling::characterization(c1, c2, c3, c4, c5, c6, c7, c8, 0.01);
//
//	// Retrieve configuration about interface
//	get_property("interface", interface);
//	transform(interface.begin(), interface.end(), interface.begin(), ::tolower);
//
//	if (interface == "serial") {
//		get_property("serialline", serialline);
//		get_property("baudrate", baudrate);
//		get_property("charlength", charlength);
//		get_property("stopbits", stopbits);
//		get_property("parity", parity);
//
//		iface = new Serial(this);
//		dynamic_cast<Serial*>(iface)->open(serialline, baudrate, charlength, stopbits, parity, NONE);
//	} else if (interface == "ethernet") {
//		get_property("hostname", hostname);
//		get_property("port", port);
//
//		iface = new Socket(this);
//		dynamic_cast<Socket*>(iface)->open(hostname, port);
//	} else
//		throw_exception("Interface property isn't valid: Value has to be \"serial\" or \"ethernet\".");
//
//	// Select first channel: This has to be the first issued command!
//	exec_command("CH 1");
//
//	// Check the dip switches
//	Bitset<8> status_ds;
//	unsigned long tmp;
//	exec_query(tmp, "SE:DI:SW?");
//	status_ds = tmp;
//
//	if (status_ds[0] != 0 || status_ds[1] != 0 || status_ds[2] != 0
//			|| status_ds[3] != 1 || status_ds[4] != 1) {
//		throw_exception("Dip-switches are misconfigured");
//	}
//
//	// Retrieve limits
//	exec_query(hw_maxcurr, "SO:CU:MAX?");
//	currentset_attr->set_max_value(hw_maxcurr);
//	current_attr->set_max_value(hw_maxcurr);
//	exec_query(hw_maxvolt, "SO:VO:MAX?");
//	voltage_attr->set_max_value(hw_maxvolt);
//	voltageset_attr->set_max_value(hw_maxvolt);
//
//	try {
//		get_property("currentlimit", maxcurr);
//		double tmp = atof(maxcurr.c_str());
//		currentset_attr->set_max(tmp);
//		current_attr->set_max(tmp);
//		cout << "Current is software limited to " << maxcurr << endl;
//	}
//	catch (...) {
//		maxcurr = hw_maxcurr;
//		cout << "Current is hardware limited to " << maxcurr << endl;
//	}
//
//	try {
//		get_property( "voltagelimit", maxvolt);
//		double tmp = atof(maxvolt.c_str());
//		voltage_attr->set_max(tmp);
//		voltageset_attr->set_max(tmp);
//		cout << "Voltage is software limited to " << maxvolt << endl;
//	}
//	catch (...) {
//		maxvolt = hw_maxvolt;
//		cout << "Voltage is hardware limited to " << maxvolt << endl;
//	}
//
//	// Retrieve setpoints
//	double csetpoint, vsetpoint;
//	exec_query(csetpoint, "SO:CU?");
//	current_attr->set_write_value(csetpoint);
//	exec_query(vsetpoint, "SO:VO?");
//	voltage_attr->set_write_value(vsetpoint);
//
//	// Retrieve mode
//	string mode;
//	get_property("mode", mode);
//	transform(mode.begin(), mode.end(), mode.begin(), ::tolower);
//	if (mode == "cc") {
//		cc = true;
//	} else if (mode == "cv") {
//		cc = false;
//	} else
//		throw_exception("Mode property isn't valid: Value has to be \"cc\" or \"cv\".");
//	setmode();
}

void Skel::always_executed(void)
{
	DEBUG << "entering...";

//	if (Cycling::is_running()) {
//		stringstream mesg;
//		mesg << "Cycling in progress: Time to go " << Cycling::get_countdown() << " seconds." << endl;
//		set_moving(mesg.str());
//		return;
//	}
//
//	iface->check_and_reopen();
//
//	retrieve_status();
//
//	unsigned int faults = 0;
//	string mesg;
//
//	if (status[CONSTCURR]) { if (! cc && voltageset > 0) { faults++; mesg += " Unable to supply requested voltage"; } }
//	if (status[LMSTAT]) {}
//	if (status[DCF]) { if (! cc) { faults++; mesg += " DC fail"; } }
//	if (status[ACF]) { faults++; mesg += " AC fail"; }
//	if (status[OTEMP]) { faults++; mesg += " Over temperature"; }
//	if (status[PSOVER]) { faults++; mesg += " Power sink overload"; }
//	if (! status[REMCV]) { faults++; mesg += " Local CV "; }
//	if (! status[REMCC]) { faults++; mesg += " Local CC"; }
//	if (status[HTEMP]) { faults++; mesg += " High temperature"; }
//	if (status[INTLK]) { faults++; mesg += " Magnet fault"; }
//	if (status[CCLIM]) {}
//	if (status[CVLIM]) {}
//	if (status[CONSTVOLT]) { if (cc && currentset > 0) { faults++; mesg += " Unable to supply requested current"; } }
//	if (status[FPLOCK]) {}
//
//	if (faults > 0) {
//		set_fault("The Device is in FAULT state due:" + mesg + ".");
//	} else {
//		if (status[RSD])
//			set_off();
//		else {
//			if (status[OUTPUT])
//				set_on();
//			else
//				set_standby();
//		}
//
//		if (cc)
//			append_status(" and operating in CC mode");
//		else
//			append_status(" and operating in CV mode");
//	}
//
//	if (! Cycling::is_previous_success())
//		append_status(" (last cycling failed)");
}

//void Skel::is_current_allowed(AttReqType req)
//{
//	DEBUG << "entering...";
//	
//	is_currvolt_allowed(req);
//
//	if (req == WRITE_REQ && cc != true)
//		throw_exception("Current couldn't be written if device is in CV");
//}

void Skel::read_hardware()
{
	DEBUG << "entering...";

//	if (is_requested("Current")) {
//		// Retrieve current data from hardware
//	}
}

void Skel::write_hardware()
{
	DEBUG << "entering...";

//	if (is_requested("Current")) {
//		// Write current data to hardware
//	}
}

//void Skel::is_onoffstandby_allowed(void)
//{
//	DEBUG << "entering...";
//	
//	is_default_allowed();
//
//	if (get_state() == FAULT || get_state() == MOVING)
//		throw_exception("The command could be executed only when device isn't in FAULT or MOVING state");
//}

//void Skel::off(void)
//{
//	DEBUG << "entering...";
//}

//void Skel::on(void)
//{
//	DEBUG << "entering...";
//}


//void Skel::_exec_command(const string& cmd, struct timeval *tout)
//{
//	stringstream tmp;
//	tmp << cmd << endl;
//	iface->write_all(tmp, tout);
//}

//void Skel::exec_command(const string& cmd, struct timeval *tout)
//{
//	DEBUG << "executing '" << cmd << "' ...";
//
//	chan->lock();
//	try {
//		_exec_command(cmd, tout);
//	}
//	catch (...) {
//		chan->unlock();
//		throw;
//	}
//	chan->unlock();
//}

//template<class T>void Skel::exec_query(T& ret, const string& qry, struct timeval* tout)
//{
//	DEBUG << "executing '" << qry << "' ...";
//	stringstream discard, rep;
//
//	chan->lock();
//	try {
//		_exec_command(qry, tout);
//		iface->read_until(rep, '\n', tout);
//		iface->read_for(discard, 2, tout);
//		rep >> ret;
//	}
//	catch (...) {
//		chan->unlock();
//		throw;
//	}
//	chan->unlock();
//
//	DEBUG << "replying with '" << rep.str() << "' ...";
//}

//void Skel::exec_query(string& ret, const string& qry, struct timeval* tout)
//{
//	DEBUG << "executing '" << qry << "' ...";
//	stringstream discard, rep;
//
//	chan->lock();
//	try {
//		_exec_command(qry, tout);
//		iface->read_until(rep, '\04', tout);
//		ret = rep.str();
//		ret.erase(ret.rfind("\n"), 2);
//	}
//	catch (...) {
//		chan->unlock();
//		throw;
//	}
//	chan->unlock();
//
//	DEBUG << "replying with '" << ret << "' ...";
//}

