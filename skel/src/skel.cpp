//=============================================================================
//
// file :        skel.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "skel.h"

Skel::Skel(Tango::DeviceClass *cl, const char *s) : Device(cl, s)
{
	DEBUG << "entering...";

	// Attributes: member <-> Tango attribute. Static config (unit, limits,
	// format) is passed once here; there is no runtime re-configuration.
	add_attribute("Current",  READ_WRITE, &Skel::current, &Skel::is_current_allowed, {.unit="A"});
	add_attribute("Counter",  READ,       &Skel::counter);

	// A memorized attribute: the framework persists and restores its write
	// value across restarts (native Tango, via the AttrProps memorized flag).
	add_attribute("Setpoint", READ_WRITE, &Skel::setpoint, {.unit="A", .memorized=true});

	// Commands: method + optional allow-function. Omit the allow-function to
	// fall back to the shared state/health gate (is_default_allowed).
	add_command("On",    &Skel::on,    &Skel::is_onoff_allowed);
	add_command("Off",   &Skel::off,   &Skel::is_onoff_allowed);
	add_command("Scale", &Skel::scale);
}

void Skel::init(void)
{
	DEBUG << "entering...";

	// Read device properties. The three-argument get_property falls back to
	// the given default when the property is unset or empty; the two-argument
	// form instead throws (propagating leaves the device in FAULT).
	get_property("CurrentLimit", currentlimit, 10.0);
	INFO << "current software-limited to " << currentlimit << " A";

	setpoint = 0.0;
	counter  = 0;
	set_on();
}

void Skel::deinit(void)
{
	DEBUG << "entering...";

	// Release whatever init() acquired. Called on Init / DevRestart, at most
	// once per init (idempotent). On process shutdown Tango 10.4 provides no
	// live-object hook, so cleanup there is left to the OS.
}

void Skel::always_executed(void)
{
	DEBUG << "entering...";

	// Refresh the reported state/status before each request is served.
	// Drive the device state from whatever you learn about the hardware; the
	// state setters also compose the status message.
	counter++;

	if (current > currentlimit) {
		set_fault("Current exceeds the configured limit");
		return;
	}

	if (setpoint == 0.0)
		set_standby();
	else
		set_on();

	append_status(" (setpoint " + std::to_string(setpoint) + " A)");
}

void Skel::read_hardware(void)
{
	DEBUG << "entering...";

	if (is_requested("Current")) {
		// current = ...read from hardware...
	}
}

void Skel::write_hardware(void)
{
	DEBUG << "entering...";

	if (is_requested("Current")) {
		// ...push `current` to hardware...
	}
}

void Skel::is_current_allowed(AttReqType req)
{
	DEBUG << "entering...";

	is_default_allowed(req);

	if (req == WRITE_REQ && get_state() == FAULT)
		throw_exception("Current cannot be written while the device is in FAULT");
}

void Skel::is_onoff_allowed(void)
{
	DEBUG << "entering...";

	if (get_state() == FAULT)
		throw_exception("On/Off is not allowed while the device is in FAULT");
}

void Skel::on(void)
{
	DEBUG << "entering...";
	set_on();
}

void Skel::off(void)
{
	DEBUG << "entering...";
	set_off();
}

Tango::DevDouble Skel::scale(Tango::DevDouble &factor)
{
	DEBUG << "entering...";
	return current * factor;
}
