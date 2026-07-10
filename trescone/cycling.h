//=============================================================================
//
// file :        cycling.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_CYCLING_H
#define _TRESCONE_CYCLING_H

#include "trescone/ramping.h"

namespace Trescone {

class Cycling : public RampingBase
{
public:
	Cycling(Device *_trdev) : RampingBase(_trdev) {
		characterization(0,0,0,0,0,0,0,0,0);
		ncycles = 0;
	}

	void characterization(double _startcurr, double _endcurr, double _mincurr,
		double _maxcurr, double _slopecurr, double _steptime, unsigned long _numtimes,
		unsigned long _waittime, double _acceptabledelta);
	
	void start(void);

private:
	double startcurr, mincurr, maxcurr;
	unsigned long numtimes, waittime;
	unsigned long ncycles;
	void estimate(unsigned int);
	void operator()(void);
};

} // namespace Trescone

#endif	// _TRESCONE_CYCLING_H
