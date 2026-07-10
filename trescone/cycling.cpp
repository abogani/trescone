//=============================================================================
//
// file :        cycling.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/cycling.h"

namespace Trescone {

void Cycling::characterization(double _startcurr, double _endcurr, double _mincurr, double _maxcurr,
	double _slopecurr, double _steptime, unsigned long _numtimes,
	unsigned long _waittime, double _acceptabledelta)
{
	RampingBase::characterization(_endcurr, _slopecurr, _steptime, _acceptabledelta);
	startcurr = _startcurr;
	mincurr = _mincurr;
	maxcurr = _maxcurr;
	numtimes = _numtimes;
	waittime = _waittime;
	ncycles = _numtimes * 2;
}

void Cycling::start(void)
{
	if (numtimes < 1 || maxcurr == 0 || steptime == 0 || waittime == 0 )
			trdev->throw_exception("Cycling is disabled");

	ncycles = 0;
	RampingBase::_start();
}

void Cycling::estimate(unsigned int stepsnum)
{
	estimatedend = started + ((waittime * numtimes) * 2) + ((stepsnum * steptime) * numtimes * 2) + numtimes;
}

void Cycling::operator()(void)
{
	timeout.tv_sec = 2;
	timeout.tv_usec = 0;

	try {
		if (ncycles == 0)
			writecurr(startcurr, &timeout);

		if (ncycles < numtimes*2) {
			write_current_and_wait((ncycles % 2) ? mincurr : maxcurr);

			trdev->msleep(waittime*1000);

			ncycles++;
		} else {
			previous = true;
			trdev->throw_exception("");
		}
	}
	catch (...) {
		try {
			writecurr(endcurr, &timeout);
			stop();
		} catch (...) {}
	}
}

} // namespace Trescone
