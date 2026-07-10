//=============================================================================
//
// file :        modbusrtulight.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_MODBUSRTULIGHT_H
#define _TRESCONE_MODBUSRTULIGHT_H

#include "trescone/device.h"
#include "trescone/interface.h"

namespace Trescone {

#define MODBUS_REGISTER_SIZE 2 /* Bytes for every register i.e. 16 bit regs */
#define CRC_SIZE 2 /* CRC 16 Modbus */
#define MODBUS_COMMAND_SIZE 8
#define MODBUS_REPLY_PAYLOAD 5
#define MODBUS_REPLY_HEADER (MODBUS_REPLY_PAYLOAD - CRC_SIZE)

class ModbusRTULight : public Device {
	public :
		ModbusRTULight(DeviceClass<void> *cl, const char *s)
			: Device(cl,s) {}

		void read(unsigned char*, const size_t, const unsigned short, struct timeval*);

		void init(void);

		void check_and_reopen();
		bool is_initialized(void);
		void throw_exception_impl(const string&, const char*);

	private:
		string devicename;
		unsigned short address;
		Interface *iface;

		void send_command(unsigned char*, const int, const unsigned char*, struct timeval*);
		void make_command(unsigned char*, const unsigned short, const size_t);
		bool check_crc(const unsigned short*, const unsigned char*, unsigned short);
		unsigned short crc16(const unsigned char*, unsigned short);
};

}

#endif // _TRESCONE_MODBUSRTULIGHT_H
