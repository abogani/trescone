//=============================================================================
//
// file :        timer.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_TIMER_H
#define _TRESCONE_TIMER_H

#include "trescone/device.h"
#include <ctime>

namespace Trescone {

class Timer {
	public :
		Timer(Device*);
		void set_expiration(const unsigned long);
		bool is_expired(void);
		void update(void);
	private:
		struct timeval exp;
		struct timeval exp_margin;
		Device *trdev;
};

} // namespace Trescone

#endif // _TRESCONE_TIMER_H
