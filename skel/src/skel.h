//=============================================================================
//
// file :        skel.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _SKEL_H
#define _SKEL_H

#include <trescone/device.h>
//#include <trescone/cycling.h>
//#include <trescone/history.h>

using namespace Trescone;

class Skel : public Device//, public Cycling
{
	public:
		Skel(DeviceClass<void>*,const char*);
		~Skel();
		void deinit(void);
		void init(void);
		void always_executed(void);
		void read_hardware(void);
		void write_hardware(void);
//		void on(void);
//		void off(void);
//		void standby(void);
//		void reset(void);
//		void abort(void);
//		void startcycling(void);
//
//		void writecurr(const double, struct timeval* = NULL);
//		double readcurr(struct timeval* = NULL);
//		void writevolt(const double, struct timeval* = NULL);
//		double readvolt(struct timeval* = NULL);
#ifndef NDEBUG
//	string sendcmd(string);
#endif

	protected:
//		bool cc;
//		string maxcurr, hw_maxcurr, maxvolt, hw_maxvolt;
//
//		void is_currvolt_allowed(AttReqType);
//		void is_current_allowed(AttReqType);
//		void is_voltage_allowed(AttReqType);
//		void is_onoffstandby_allowed(void);
//		void is_cycling_allowed(void);
//		void is_reset_allowed(void);
//		void is_abort_allowed(void);
//		void is_init_allowed(void);
//
//		Attribute *current_attr, *voltage_attr, *currentset_attr, *voltageset_attr;
//		double current, currentset, voltage, voltageset;
//		bool status[16];
//		string idn;

	private:
//		string interface;
//		string serialline;
//		unsigned long baudrate;
//		unsigned short charlength;
//		unsigned short stopbits;
//		string parity;
//		string hostname;
//		unsigned short port;
//
//		Interface *iface;
//		omni_mutex *chan;
//		void _exec_command(const string&, struct timeval* = NULL);
//		void exec_command(const string&, struct timeval* = NULL);
//		template<class T>void exec_query(T&, const string&, struct timeval* = NULL);
//		void exec_query(string&, const string&, struct timeval* = NULL);
//
//		void retrieve_status(void);
//
//		void ack_interlock(void);
//		void zeroing(void);
//
//		void setmode(void);
//
//		History<double> *temperature_history;
};

#endif	// _SKEL_H
