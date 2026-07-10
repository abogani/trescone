//=============================================================================
//
// file :        socket.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_SOCKET_H
#define _TRESCONE_SOCKET_H

#include "trescone/device.h"
#include "trescone/interface.h"

namespace Trescone {

class Socket : public Device, public Interface {
	public:
		Socket(DeviceClass<void> *cl, const char *s)
			: Device(cl,s), Interface(this) { port = 0; }
		void check_and_reopen(void);
		bool is_initialized(void);
		void throw_exception_impl(const string&, const char*);

	private:
		void deinit(void);
		void init(void);

		void open(void);
		void is_open(void);
		void close(void);

		string hostname;
		unsigned short port;
};

} // namespace Trescone

#endif // _TRESCONE_SOCKET_H
