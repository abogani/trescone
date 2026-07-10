//=============================================================================
//
// file :        device.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_DEVICE_H
#define _TRESCONE_DEVICE_H

#include <tango.h>
#include "trescone/deviceclass.h"
#include "trescone/bridge.h"
#include "trescone/attribute.h"
#include "trescone/command.h"
#include "trescone/logging.h"

#include <devicestate.h>

namespace Trescone {

using Tango::DevState;
using Tango::AttReqType;
using Tango::AttrWriteType;
using Tango::AttrDataFormat;
using Tango::DevFailed;
using Tango::DispLevel;

#define READ Tango::READ
#define READ_WITH_WRITE Tango::READ_WITH_WRITE
#define WRITE Tango::WRITE
#define READ_WRITE Tango::READ_WRITE

#define READ_REQ Tango::READ_REQ
#define WRITE_REQ Tango::WRITE_REQ

#define FAULT Tango::FAULT
#define OFF Tango::OFF
#define ON Tango::ON
#define MOVING Tango::MOVING
#define STANDBY Tango::STANDBY
#define INIT Tango::INIT
#define ALARM Tango::ALARM
#define OPEN Tango::OPEN
#define CLOSE Tango::CLOSE

#define OPERATOR Tango::OPERATOR
#define EXPERT Tango::EXPERT

#define not_implemented_yet() not_implemented_yet_impl(__PRETTY__FUNCTION__)\

class _Data
{
	public:
		virtual ~_Data() {}
		virtual void is_allowed(Tango::AttReqType) {}
		Attribute *attr;
};

class Device;
template<class C> class Data : public _Data
{
	public:
		Data<C>(Attribute *_attr, C *_dev, void (C::*_fpt)(Tango::AttReqType))
		: dev(_dev), fpt(_fpt) { attr = _attr; }
		void is_allowed(Tango::AttReqType t) { (dev->*fpt)(t); }
		C *dev;
		void (C::*fpt)(Tango::AttReqType);
};

class Device : public Bridge, public Tango::CallBack
{
	public:
		Device(DeviceClass<void>*, const char*);
		~Device(void);

		virtual void is_default_allowed(AttReqType type = READ_REQ);
		map<string, _Data*> attribute;

		template<class T> void get_property(const string&, T&);
		template<class T> void put_property(const string&, T&);

	protected:
		virtual void is_init_allowed(void) {}
		virtual void init(void) {}
		virtual void always_executed(void) {}
		virtual void read_hardware(void) {}
		virtual void write_hardware(void) {}
		virtual void deinit(void) {}

		Device* local_bind(const string&);
		Device* local_bind(const string&, const string&);

		virtual void new_event(string&, stringstream&) {}

		void not_implemented_yet_impl(const char*);

		template<class C, class T> Attribute* add_attribute(const char*, enum AttrWriteType,
				T C::*, const char* = NULL, const char* = NULL, const char* = NULL,
				const char* = NULL, const char* = NULL, const DispLevel = OPERATOR);
		template<class C, class T> Attribute* add_attribute(const char*, enum AttrWriteType,
				T C::*, void (C::*)(AttReqType), const char* = NULL, const char* = NULL,
				const char* = NULL, const char* = NULL, const char* = NULL, const DispLevel = OPERATOR);

		template<class O, class C, class I> void add_command(const char*, O (C::*)(I&),
				void (C::*)(I&) = NULL, const char* = "", const char* = "");
		template<class C, class I> void add_command(const char*, void (C::*)(I&),
				void (C::*)(I&) = NULL, const char* = "", const char* = "");
		template<class O, class C> void add_command(const char*, O (C::*)(void),
				void (C::*)(void) = NULL, const char* = "", const char* = "");
		template<class C> void add_command(const char*, void (C::*)(void),
				void (C::*)(void) = NULL, const char* = "", const char* = "");

		void set_init(const string & = "The Device is in INIT state", const char * = NULL);
		void set_on(const string & = "The Device is in ON state", const char * = NULL);
		void set_fault(const string & = "The Device is in FAULT state", const char * = NULL);
		void set_off(const string & = "The Device is in OFF state", const char * = NULL);
		void set_moving(const string & = "The Device is in MOVING state", const char * = NULL);
		void set_standby(const string & = "The Device is in STANDBY state", const char * = NULL);
		void set_comm_fault(const string & = "The Device is in COMMUNICATION FAULT state", const char * = NULL);
		void set_alarm(const string & = "The Device is in ALARM state", const char * = NULL);
		void set_open(const string & = "The Device is in OPEN state", const char * = NULL);
		void set_close(const string & = "The Device is in CLOSE state", const char * = NULL);

		inline bool are_requested(const string &s1, const string &s2, const string &s3, const string &s4, const string &s5) {
			set<string> attr_req; attr_req.insert(s1); attr_req.insert(s2);	attr_req.insert(s3); attr_req.insert(s4);
			attr_req.insert(s5); return _requested(attr_req); };
		inline bool are_requested(const string &s1, const string &s2, const string &s3, const string &s4) {
			set<string> attr_req; attr_req.insert(s1); attr_req.insert(s2);	attr_req.insert(s3); attr_req.insert(s4);
			return _requested(attr_req); };
		inline bool are_requested(const string &s1, const string &s2, const string &s3) {
			set<string> attr_req; attr_req.insert(s1); attr_req.insert(s2);	attr_req.insert(s3); return _requested(attr_req); };
		inline bool are_requested(const string &s1, const string &s2) {
			set<string> attr_req; attr_req.insert(s1); attr_req.insert(s2);	return _requested(attr_req); };
		inline bool is_requested(const string &s1) { set<string> attr_req; attr_req.insert(s1);	return _requested(attr_req); };
//		void get_all_requests(vector<string>&);

	private:
		Tango::Attr* get_attr(const char*, AttrWriteType, long, AttrDataFormat);
		Tango::Attribute* get_attribute(const char*, AttrWriteType);
		void _add_attribute(Tango::Attr*, const char*, const char*, const char*, const char*, const char*);
		Tango::Command* get_command(const string&, DeviceClass<void>*);
		void _add_command(Tango::Command*);
		void _get_property(const string&, Tango::DbData&);
		void _put_property(const string&, stringstream&);

		void is_attr_hardware_allowed(const string&, Tango::AttReqType);

		void push_event(Tango::EventData*);
		Device* bind_fail(const string&);

		void pre_init(void);
		void pre_read_hardware(void);
		void post_write_hardware(set<string>&);
		Attribute *ds;
		unsigned short devicestate;
		void always_allowed(AttReqType req) { (void)req; }

		friend class Device_3ImplExt2;

		map<string, _Data*>::const_iterator attr_cit;
};

template<class C, class T> Attribute* Device::add_attribute(const char *name, enum AttrWriteType attr_type,
		T C::*data_ptr, const char *unit, const char *min_value, const char *max_value,
		const char *format, const char *description, const DispLevel level)
{

	return add_attribute(name, attr_type, data_ptr, (void (C::*)(AttReqType))&Device::is_default_allowed,
			unit, min_value, max_value, format, description, level);
}

template<class C, class T> Attribute* Device::add_attribute(const char *name, enum AttrWriteType attr_type,
		T C::*data_ptr, void (C::*allow_fpt)(AttReqType), const char *unit,
		const char *min_value, const char *max_value, const char *format, const char *description, const DispLevel level)
{
	Tango::Attr *tattr_ptr;
	Attr<C,T> *attr_ptr = new Attr<C,T>(name, attr_type, data_ptr, level);
	long data_type = attr_ptr->data_type;
	Tango::AttrDataFormat tformat = attr_ptr->dim_x > 1? Tango::SPECTRUM : Tango::SCALAR;

	if ((tattr_ptr = get_attr(name, attr_type, data_type, tformat)) == NULL)
		_add_attribute(attr_ptr, unit, min_value, max_value, format, description);
	else
		delete attr_ptr;

	AttributeExt<T> *ptr = new AttributeExt<T>((Tango::DeviceImpl*)this, get_attribute(name, attr_type));

	Data<C> *d = new Data<C>(ptr, (C*)this, allow_fpt);
	attribute[name] = d;

	return ptr;
}

template<class O, class C, class I> void Device::add_command(const char *name, O (C::*exec_fpt)(I&),
		void (C::*allow_fpt)(I&), const char *idesc, const char *odesc)
{
	_add_command(new Command<O,C,I>(name, exec_fpt, allow_fpt, idesc, odesc));
}

template<class C, class I> void Device::add_command(const char *name, void (C::*exec_fpt)(I&),
		void (C::*allow_fpt)(I&), const char *idesc, const char *odesc)
{
	_add_command(new Command<void,C,I>(name, exec_fpt, allow_fpt, idesc, odesc));
}

template<class O, class C> void Device::add_command(const char *name, O (C::*exec_fpt)(void),
		void (C::*allow_fpt)(void), const char *idesc, const char *odesc)
{
	_add_command(new Command<O,C,void>(name, exec_fpt, allow_fpt, idesc, odesc));
}

template<class C> void Device::add_command(const char *name, void (C::*exec_fpt)(void),
		void (C::*allow_fpt)(void), const char *idesc, const char *odesc)
{
	_add_command(new Command<void,C,void>(name, exec_fpt, allow_fpt, idesc, odesc));
}

template<typename T> void Device::get_property(const string &name, T &ret)
{
	Tango::DbData dev_prop;
	_get_property(name, dev_prop);
	dev_prop[0] >> ret;
}

template<typename T> void Device::put_property(const string &name, T &in)
{
	stringstream val;
	val << in;
	_put_property(name, val);
}

class Device_3ImplExt2 : public Tango::Device_3ImplExt
{
	public:
		Device_3ImplExt2(Device *d) : td(d) {}
		void delete_dev() {
			td->deinit();
		}
	private:
		Device *td;
};

} // namespace Trescone

#endif	// _TRESCONE_DEVICE_H

