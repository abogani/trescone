//=============================================================================
//
// file :        skel.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#pragma once

#include <trescone/device.h>

#include <mutex>

using namespace Trescone;

// A minimal device server: extend Device, register attributes and commands in
// the constructor, implement the lifecycle hooks. Everything outside the core
// (transport, protocols, cycling, history, ...) is the device author's job.
class Skel : public Device
{
	public:
		Skel(Tango::DeviceClass*, const char*);

		// Lifecycle hooks (called by the framework).
		void init(void) override;              // one-time setup on Init
		void deinit(void) override;            // teardown on Init / DevRestart
		void always_executed(void) override;   // before every request: refresh state
		void read_hardware(void) override;     // service pending attribute reads
		void write_hardware(void) override;    // service pending attribute writes
		void collect(void) override;           // one collector turn: slow I/O off the monitor

		// Commands: raw Tango types in and out.
		void on(void);
		void off(void);
		Tango::DevDouble scale(Tango::DevDouble&);

	protected:
		// Allow-functions. Return normally to permit, throw to deny.
		// Attribute gates take the request direction; command gates are void(void).
		void is_current_allowed(AttReqType);
		void is_onoff_allowed(void);

		// Derive the reported state/status from the member values. Request-side
		// logic with no I/O, so it is safe both under the monitor
		// (always_executed) and inside a publish() closure (collect).
		void refresh_state(void);

		// Attribute backing members (bound by pointer-to-member). The member
		// type is the Tango vocabulary: Tango::DevXxx scalars or std::string.
		Tango::DevDouble current;
		Tango::DevDouble setpoint;
		Tango::DevLong   counter;

		// Collector-covered attribute: refreshed off the monitor by collect(),
		// published under the device lock, never read straight from hardware.
		Tango::DevDouble temperature;

		// Author-owned lock, lives next to the connection it protects. Serialises
		// wire transactions between the collector and the request-side I/O; held
		// only around one transaction, never across publish()/set_*().
		std::mutex comm_lock;

		// Configuration read from device properties at init().
		Tango::DevDouble currentlimit;
};
