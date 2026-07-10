//=============================================================================
//
// file :        ramping.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_RAMPING_H
#define _TRESCONE_RAMPING_H

#include "trescone/device.h"
#include "trescone/thread.h"

namespace Trescone {

class RampingBase : private Thread
{
	public:
		RampingBase(Device *_trdev) : Thread(_trdev), trdev(_trdev) {
			characterization(0,0,0,0);
		}

		void characterization(double _endcurr, double _slopecurr,
			       double _steptime, double _acceptabledelta);

		virtual void writecurr(const double, struct timeval*) = 0;
		virtual double readcurr(struct timeval*) = 0;

		virtual void start(void);
		bool is_running(void);
		time_t get_countdown(void);

		bool is_previous_success(void);

	protected:
		virtual void operator()(void);
		virtual void estimate(unsigned int);
		void _start(void);
		void stop(void);
		double endcurr, slopecurr, steptime;
		double acceptabledelta;
		time_t started;
		time_t estimatedend;
		struct timeval timeout;
		bool previous;
		void write_current_and_wait(const double);
		Device *trdev;
};

class Ramping : public RampingBase
{
	public:
		Ramping(Device *_trdev) : RampingBase(_trdev) {}
};

} // namespace Trescone

#endif	// _TRESCONE_RAMPING_H
