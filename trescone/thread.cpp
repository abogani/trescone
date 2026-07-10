//=============================================================================
//
// file :        thread.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/thread.h"

namespace Trescone {

#define LOG_PTR Tango::LogAdapter::get_logger()


void Thread::get_time(long unsigned int *a, long unsigned int *b,
		long unsigned int c, long unsigned int d)
{
	omni_thread::get_time(a, b, c, d);
}

void Thread::start(void)
{
	DEBUG << "entering...";

	if (! proceed_to_exec) {
		proceed_to_exec = true;
		executing.unlock();
	}
}

void Thread::_stop(void)
{
	if (proceed_to_exec) {
		proceed_to_exec = false;
		executing.lock();
	}
}

void Thread::stop(void)
{
	DEBUG << "entering...";
	_stop();
}

Thread::Thread(Device *_trdev)
	: omni_thread(), Tango::LogAdapter(_trdev), proceed_to_exec(true),
	proceed_to_live(true), trdev(_trdev)
{
	living.lock();
	_stop();
	omni_thread::start_undetached();
}

Thread::~Thread()
{
	proceed_to_live = false;
	executing.unlock();
	living.lock();
	living.unlock();
}

void* Thread::run_undetached(void*)
{
	while (proceed_to_live) {
		executing.lock();
		if (proceed_to_exec)
			operator()();
		executing.unlock();
		yield();
	}

	living.unlock();
	return NULL;
}

} // namespace Trescone
