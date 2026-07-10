//=============================================================================
//
// file :        timer.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/timer.h"

namespace Trescone {

Timer::Timer(Device *_trdev) : trdev(_trdev)
{
	exp.tv_sec = exp.tv_usec = 0;
	exp_margin.tv_sec = exp_margin.tv_usec = 0;
}

void Timer::update(void)
{
	gettimeofday(&exp, NULL);

	exp.tv_sec += exp_margin.tv_sec;
	exp.tv_usec += exp_margin.tv_usec;

	if (exp.tv_usec >= 1000000) {
		exp.tv_sec++;
		exp.tv_usec -= 1000000;
	}
}

void Timer::set_expiration(const unsigned long expiration_time_ms)
{
	exp_margin.tv_sec = expiration_time_ms / 1000;
	exp_margin.tv_usec = (expiration_time_ms - (exp_margin.tv_sec * 1000)) * 1000;
}

bool Timer::is_expired(void)
{
	struct timeval now;
	gettimeofday(&now, NULL);

	if (now.tv_sec < exp.tv_sec)
		return false;
	else if (now.tv_sec > exp.tv_sec)
		return true;
	else {
		/* now.tv_sec == exp.tv_sec */
		if (now.tv_usec <= exp.tv_usec)
			return false;
		else
			return true;
	}
}

} // namespace Trescone
