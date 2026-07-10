//=============================================================================
//
// file :        serial.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_SERIAL_H
#define _TRESCONE_SERIAL_H

#include "trescone/device.h"
#include "trescone/interface.h"

namespace Trescone {

class Serial : public Device, public Interface {
	public :
		Serial(DeviceClass<void> *cl, const char *s)
			: Device(cl,s), Interface(this), connected(false) {
			baudrate = databits = stopbits = 0;
		}
		void check_and_reopen(void);
		bool is_initialized(void);
		void write_syncing_with_byte_echo(const std::stringstream&, struct timeval*, unsigned int* = NULL);
		void write_syncing_with_byte_echo(const unsigned char*, const int, struct timeval*, unsigned int* = NULL);
		void throw_exception_impl(const string&, const char*);

	private:
		void deinit(void);
		void init(void);

		void open();
		void close(void);

		bool connected;
		string serialline;
		unsigned long baudrate;
		unsigned short databits;
		unsigned short stopbits;
		string parity;
		string flowcontrol;
};

}

#endif // _TRESCONE_SERIAL_H
