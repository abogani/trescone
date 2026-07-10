//=============================================================================
//
// file :        ramping.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/ramping.h"
#include <cmath>

namespace Trescone {

void RampingBase::characterization(double _endcurr,	double _slopecurr,
		double _steptime, double _acceptabledelta)
{
	endcurr = _endcurr;
	slopecurr = _slopecurr;
	steptime = _steptime;
	acceptabledelta = _acceptabledelta;

	started = 0;
	estimatedend = 0;

	previous = true;
}

void RampingBase::_start(void)
{
	started = time(NULL);
	previous = false;
	Thread::start();
}

void RampingBase::start(void)
{
	if (endcurr == 0 || steptime == 0)
		trdev->throw_exception("Ramping is disabled");
	_start();
}

bool RampingBase::is_running(void)
{
	if (started)
		return true;
	return false;
}

time_t RampingBase::get_countdown(void)
{
	return estimatedend - time(NULL);
}

void RampingBase::stop(void)
{
	started = 0;
	estimatedend = 0;

	Thread::stop();
}

bool RampingBase::is_previous_success(void)
{
	return previous;
}

void RampingBase::estimate(unsigned int stepsnum)
{
	estimatedend = started + (stepsnum * steptime);
}

void RampingBase::write_current_and_wait(const double curr)
{
	if (slopecurr) {
		double startCurrent = readcurr(&timeout);

		const double currdiff = curr - startCurrent;
		const unsigned int stepsnum = (double)(fabs(currdiff) / slopecurr) / steptime;
		const double stepcurr = currdiff / stepsnum;

		if (! estimatedend)
			estimate(stepsnum);

		for (unsigned long step=1; step<=stepsnum; step++) {
			writecurr(startCurrent + (stepcurr*step), &timeout);

			trdev->msleep(steptime * 1000);
		}
	} else {
		double actualCurrent;
		writecurr(curr, &timeout);

		do {
			trdev->msleep(50);

			actualCurrent = readcurr(&timeout);

		} while (actualCurrent < (curr-acceptabledelta)
				|| actualCurrent > (curr+acceptabledelta));
	}
}

void RampingBase::operator()(void)
{
	timeout.tv_sec = 2;
	timeout.tv_usec = 0;

	try {
		write_current_and_wait(endcurr);
		stop();
		previous = true;
	}
	catch (...) {
		stop();
	}
}

} // namespace Trescone
