//=============================================================================
//
// file :        thread.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_THREAD_H
#define _TRESCONE_THREAD_H

#include "trescone/device.h"
#include <omnithread.h>

namespace Trescone {

class Thread : private omni_thread, public Tango::LogAdapter  {
	public :
		Thread(Device *);
		~Thread();
		void stop(void);
		void start(void);
		void get_time(long unsigned int*, long unsigned int*, long unsigned int, long unsigned int);

	protected:
		virtual void operator()(void) = 0;

	private :
		volatile bool proceed_to_exec;
		omni_mutex executing;
		volatile bool proceed_to_live;
		omni_mutex living;
		void* run_undetached(void*);
		void _stop(void);
		Device *trdev;
};

} // namespace Trescone

#endif // _TRESCONE_THREAD_H
