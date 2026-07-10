//=============================================================================
//
// file :        file.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_FILE_H
#define _TRESCONE_FILE_H

#include "trescone/device.h"
#include "trescone/interface.h"

namespace Trescone {

class File : public Device, public Interface {
	public :
		File(DeviceClass<void> *cl, const char *s)
			: Device(cl,s), Interface(this) {}
		void check_and_reopen(void);
		bool is_initialized(void);
		void throw_exception_impl(const string&, const char*);
		void wait_event(enum EVENT_TYPE, struct timeval*);

	private:
		void deinit(void);
		void init(void);

		void open();
		void is_open(void);
		void close(void);

		string filename;
		unsigned long restartafter;
};

}

#endif // _TRESCONE_FILE_H
