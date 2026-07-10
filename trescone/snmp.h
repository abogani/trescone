//=============================================================================
//
// file :        snmp.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_SNMP_H
#define _TRESCONE_SNMP_H

#include "trescone/device.h"

namespace Trescone {

class Snmp : public Device {
	public :
		Snmp(DeviceClass<void>*, const char*);
		~Snmp();
		void check_and_reopen(void);
		void get(const string&, string&);
		template<typename T> void get(const string&, T&);
		void get(const string&, unsigned int, string&);
		template<typename T> void get(const string&, unsigned int, T&);
		template<typename T> void set(const string&, T&);
		template<typename T> void set(const string&, unsigned int, T&);

	private:
		void init(void);
		void deinit(void);

		void _get(const string&, stringstream&);
		void _get(const string&, unsigned int, stringstream&);
		void _set(const string&, const stringstream&);
		void _set(const string&, unsigned int, const string&);

		void *session;
		void *pdu;
		void *handle;
		bool connected;
		string extract(void*);
		void open(void);
		void close(void);
		void _open_v2(void);
		void _open_v3(void);
		void _open(void);
		void _close(void);
		void _ping(void);

		string hostname;
		string community;
		long timeout;
		string username;
		string password;
		string passphrase;
		unsigned short version;
};

template<typename T> void Snmp::get(const string &type_oid, T &ret)
{
	T newvalue;
	stringstream reply, reply2;
	_get(type_oid, reply);
	reply2.str(reply.str());
	reply >> newvalue;
	if (reply.fail()) {
		stringstream mesg;
		mesg << "Error converting result of " << type_oid
			<< " which is it " << reply2.str() << "!" << endl;
		throw_exception(mesg.str());
	}
	ret = newvalue;
}

template<typename T> void Snmp::get(const string &type_oid, unsigned int idx, T &ret)
{
	T newvalue;
	stringstream reply, reply2;
	_get(type_oid, idx, reply);
	reply2.str(reply.str());
	reply >> newvalue;
	if (reply.fail()) {
		stringstream mesg;
		mesg << "Error converting result of " << type_oid << idx
			<< " which is it " << reply2.str() << "!" << endl;
		throw_exception(mesg.str());
	}
	ret = newvalue;
}

template<typename T> void Snmp::set(const string &type_oid, T &val)
{
	stringstream value;
	value << val;
	_set(type_oid, value);
}

template<typename T> void Snmp::set(const string &type_oid, unsigned int idx, T &val)
{
	stringstream value;
	value << val;
	_set(type_oid, idx, value.str());
}

} // namespace Trescone

#endif // _TRESCONE_SNMP_H

