//=============================================================================
//
// file :        history.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_HISTORY_H
#define _TRESCONE_HISTORY_H

#include "trescone/device.h"
#include <deque>

namespace Trescone {

template<typename T> class History {
	public :
		History<T>(Device*);
		void lapse(time_t);
		void lapse(unsigned long);
		void push_back(const T&);
		void clear(void);
		T get_average();
		void get_average(T&);
		T get_rate();
		void get_rate(T&);
		bool is_valid(void) {
			return valid;
		}
		void set_valid(bool _valid) {
			valid = _valid;
		}
	private:
		deque< pair<T,time_t> > data;
		typename deque< pair<T,time_t> >::iterator it;
		time_t since_time;
		unsigned long since_number;
		bool valid;
		Device *trdev;
};

template<class T> History<T>::History(Device *_trdev)
	: valid(false), trdev(_trdev) {
		since_time = 0;
		since_number = 0;
	}

template<class T> void History<T>::lapse(time_t _since)
{
	since_time = _since;
	since_number = 0;
}

template<class T> void History<T>::lapse(unsigned long _since)
{
	since_time = 0;
	since_number = _since;
}

template<class T> void History<T>::push_back(const T& x)
{
	if (since_time == 0 && since_number == 0)
		return;

	time_t now = time(NULL);
	data.push_back(pair<T,time_t>(x, now));

	if (since_time != 0) {
		time_t limit = now - since_time;

		// Is there enough data available?
		if (data.front().second > limit) {
			set_valid(false);
			return;
		}
		
		// Looking for extra data
		for (it=data.begin(); it != data.end(); it++) {
			if ((*it).second > limit)
				break;
		}

		// Remove extra data
		if (it - data.begin() > 1)
			data.erase(data.begin(), --it);

		set_valid(true);
	} else { // since_number != 0
		// Is there enough data available?
		if (data.size() < since_number) {
			set_valid(false);
			return;
		}
		while(data.size() > since_number)
			data.erase(data.begin());
		set_valid(true);
	}


}

template<class T> void History<T>::clear(void)
{
	data.clear();
}

template<class T> T History<T>::get_average()
{
	T ret;
	get_average(ret);
	return ret;
}

template<class T> void History<T>::get_average(T &ret)
{
	if (! is_valid())
		trdev->throw_exception("This average isn't available yet!");

	ret = 0;
	for (it=data.begin(); it != data.end(); it++) {
		ret += (*it).first;
	}
	ret /= data.size();
}

template<class T> T History<T>::get_rate()
{
	T ret;
	get_rate(ret);
	return ret;
}

template<class T> void History<T>::get_rate(T &ret)
{
	if (! is_valid())
		trdev->throw_exception("This rate isn't available yet!");

	T dv = data.back().first - data.front().first;
	long dt = data.back().second - data.front().second;
	if (dt == 0)
		dt = 1;
	ret = dv/dt;
}


} // namespace Trescone

#endif // _TRESCONE_HISTORY_H

