//=============================================================================
//
// file :        command.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_COMMAND_H
#define _TRESCONE_COMMAND_H

#include <tango.h>
#include <command.h>

namespace Trescone {

template<class T> class Command_base{};

template<> class Command_base<bool>
{
public:
	Command_base<bool>() : data_type(Tango::DEV_BOOLEAN) {}
	void cast_input() { data = raw; }
	void cast_output() { raw = data; }
	Tango::CmdArgType data_type;
	Tango::DevBoolean raw;
	bool data;
};

template<> class Command_base<vector<bool> >
{
public:
	Command_base<vector<bool> >() : data_type(Tango::DEVVAR_BOOLEANARRAY) {}
	void cast_input() { data << raw; }
	void cast_output() { raw << data; }
	Tango::CmdArgType data_type;
	Tango::DevVarBooleanArray raw;
	vector<bool> data;
};

template<> class Command_base<float>
{
public:
	Command_base<float>() : data_type(Tango::DEV_FLOAT) {}
	void cast_input() { data = raw; }
	void cast_output() { raw = data; }
	Tango::CmdArgType data_type;
	Tango::DevFloat raw;
	float data;
};

template<> class Command_base<vector<float> >
{
public:
	Command_base<vector<float> >() : data_type(Tango::DEVVAR_FLOATARRAY) {}
	void cast_input() { data << raw; }
	void cast_output() { raw << data; }
	Tango::CmdArgType data_type;
	Tango::DevVarFloatArray raw;
	vector<float> data;
};

template<> class Command_base<double>
{
public:
	Command_base<double>() : data_type(Tango::DEV_DOUBLE) {}
	void cast_input() { data = raw; }
	void cast_output() { raw = data;  }
	Tango::CmdArgType data_type;
	Tango::DevDouble raw;
	double data;
};

template<> class Command_base<vector<double> >
{
public:
	Command_base<vector<double> >() : data_type(Tango::DEVVAR_DOUBLEARRAY) {}
	void cast_input() { data << raw; }
	void cast_output() { raw << data; }
	Tango::CmdArgType data_type;
	Tango::DevVarDoubleArray raw;
	vector<double> data;
};

template<> class Command_base<long>
{
public:
	Command_base<long>() : data_type(Tango::DEV_LONG) {}
	void cast_input() { data = raw; }
	void cast_output() { raw = data; }
	Tango::CmdArgType data_type;
	Tango::DevLong raw;
	long data;
};
/*
template<> class Command_base<vector<long> >
{
public:
	Command_base<vector<long> >() : data_type(Tango::DEVVAR_LONGARRAY) {}
	void cast_input() { data << raw; }
	void cast_output() { raw << data; }
	Tango::CmdArgType data_type;
	Tango::DevVarLongArray raw;
	vector<long> data;
};
*/
template<> class Command_base<unsigned long>
{
public:
	Command_base<unsigned long>() : data_type(Tango::DEV_ULONG) {}
	void cast_input() { data = raw; }
	void cast_output() { raw = data; }
	Tango::CmdArgType data_type;
	Tango::DevULong raw;
	unsigned long data;
};
/*
template<> class Command_base<vector<unsigned long> >
{
public:
	Command_base<vector<unsigned long> >() : data_type(Tango::DEVVAR_ULONGARRAY) {}
	void cast_input() { data << raw; }
	void cast_output() { raw << data; }
	Tango::CmdArgType data_type;
	Tango::DevVarULongArray raw;
	vector<unsigned long> data;
};

template<> class Command_base<long long>
{
public:
	Command_base<long long>() : data_type(Tango::DEV_LONG64) {}
	void cast_input() { data = raw; }
	void cast_output() { raw = data; }
	Tango::CmdArgType data_type;
	Tango::DevLong64 raw;
	long long data;
};

template<> class Command_base<vector<long long> >
{
public:
	Command_base<vector<long long> >() : data_type(Tango::DEVVAR_LONG64ARRAY) {}
	void cast_input() { data << raw; }
	void cast_output() { raw << data; }
	Tango::CmdArgType data_type;
	Tango::DevVarLong64Array raw;
	vector<long long> data;
};

template<> class Command_base<unsigned long long>
{
public:
	Command_base<unsigned long long>() : data_type(Tango::DEV_ULONG64) {}
	void cast_input() { data = raw; }
	void cast_output() { raw = data; }
	Tango::CmdArgType data_type;
	Tango::DevULong64 in;
	unsigned long long data;
};

template<> class Command_base<vector<unsigned long long> >
{
public:
	Command_base<vector<unsigned long long> >() : data_type(Tango::DEVVAR_ULONG64ARRAY) {}
	void cast_input() { data << raw; }
	void cast_output() { raw << data; }
	Tango::CmdArgType data_type;
	Tango::DevVarULong64Array raw;
	vector<unsigned long long> data;
};
*/
template<> class Command_base<short>
{
public:
	Command_base<short>() : data_type(Tango::DEV_SHORT) {}
	void cast_input() { data = raw; }
	void cast_output() { raw = data; }
	Tango::CmdArgType data_type;
	Tango::DevShort raw;
	short data;
};

template<> class Command_base<vector<short> >
{
public:
	Command_base<vector<short> >() : data_type(Tango::DEVVAR_SHORTARRAY) {}
	void cast_input() { data << raw; }
	void cast_output() { raw << data; }
	Tango::CmdArgType data_type;
	Tango::DevVarShortArray raw;
	vector<short> data;
};

template<> class Command_base<unsigned short>
{
public:
	Command_base<unsigned short>() : data_type(Tango::DEV_USHORT) {}
	void cast_input() { data = raw; }
	void cast_output() { raw = data; }
	Tango::CmdArgType data_type;
	Tango::DevUShort raw;
	unsigned short data;
};

template<> class Command_base<vector<unsigned short> >
{
public:
	Command_base<vector<unsigned short> >() : data_type(Tango::DEVVAR_USHORTARRAY) {}
	void cast_input() { data << raw; }
	void cast_output() { raw << data; }
	Tango::CmdArgType data_type;
	Tango::DevVarUShortArray raw;
	vector<unsigned short> data;
};

template<> class Command_base<unsigned char>
{
public:
	Command_base<unsigned char>() : data_type(Tango::DEV_UCHAR) {}
	void cast_input() { data = raw; }
	void cast_output() { raw = data; }
	Tango::CmdArgType data_type;
	Tango::DevUChar raw;
	unsigned char data;
};
/*
template<> class Command_base<vector<char> >
{
public:
	Command_base<vector<char> >() : data_type(Tango::DEVVAR_CHARARRAY) {}
	void cast_input() { data << raw; }
	void cast_output() { raw << data; }
	Tango::CmdArgType data_type;
	Tango::DevVarCharArray raw;
	vector<char> data;
};
*/
template<> class Command_base<int>
{
public:
	Command_base<int>() : data_type(Tango::DEV_STATE) {}
	void cast_input() { data = raw; }
	void cast_output() { raw = (DevState)data; }
	Tango::CmdArgType data_type;
	Tango::DevState raw;
	int data;
};

template<> class Command_base<string>
{
public:
	Command_base<string>() : data_type(Tango::DEV_STRING) { raw = NULL; }
	void cast_input() { data = raw; }
	void cast_output() { raw = CORBA::string_alloc(data.size()); strcpy(raw, data.c_str()); }
	Tango::CmdArgType data_type;
	Tango::DevString raw;
	string data;
};

template<> class Command_base<vector<string> >
{
public:
	Command_base<vector<string> >() : data_type(Tango::DEVVAR_STRINGARRAY) {}
	void cast_input() { data << raw; }
	void cast_output() { raw << data; }
	Tango::CmdArgType data_type;
	Tango::DevVarStringArray raw;
	vector<string> data;
};
/*
template<> class Command_base<const string>
{
public:
	Command_base<const string>() : data_type(Tango::CONST_DEV_STRING) { raw = NULL; }
	void cast_input() { data = raw; }
	void cast_output() { raw = CORBA::string_alloc(data.size()); strcpy(raw, data.c_str()); }
	Tango::CmdArgType data_type;
	Tango::ConstDevString raw;
	string data;
};
*/
template<class T> class Command_base_in : public Command_base<T> {};
template<class T> class Command_base_out : public Command_base<T> {};

template<class O, class D, class I> class Command
	: public Command_base_in<I>, public Command_base_out<O>, public Tango::Command
{
public:
	Command<O,D,I>(const char *_name, O (D::*_exec_fpt)(I&),
			void (D::*_allow_fpt)(I&) = NULL, const char *_idesc = "", const char *_odesc = "")
		: Tango::Command(_name, Command_base_in<I>::data_type, Command_base_out<O>::data_type, _idesc, _odesc, Tango::OPERATOR),
		exec_fpt(_exec_fpt), allow_fpt(_allow_fpt) {}

	O (D::*exec_fpt)(I&);
	void (D::*allow_fpt)(I&);

	bool is_allowed(Tango::DeviceImpl *dev, const CORBA::Any &in_any)
	{
		extract(in_any, Command_base_in<I>::raw);
		Command_base_in<I>::cast_input();

		if (allow_fpt == NULL) {
			((D*)dev)->is_default_allowed(Tango::READ_REQ);
			return true;
		}

		((D*)dev->*allow_fpt)(Command_base_in<I>::data);
		return true;
	}

	CORBA::Any* execute(Tango::DeviceImpl *dev, const CORBA::Any &in_any)
	{
		(void)in_any;
		Command_base_out<O>::data = ((D*)dev->*exec_fpt)(Command_base_in<I>::data);
		Command_base_out<O>::cast_output();

		return insert(Command_base_out<O>::raw);
	}
};

template<class D, class I> class Command<void,D,I>
	: public Command_base_in<I>, public Tango::Command
{
public:
	Command<void,D,I>(const char *_name, void (D::*_exec_fpt)(I&),
			void (D::*_allow_fpt)(I&) = NULL, const char *_idesc = "", const char *_odesc = "")
		: Tango::Command(_name, Command_base_in<I>::data_type, Tango::DEV_VOID, _idesc, _odesc, Tango::OPERATOR), 
		exec_fpt(_exec_fpt), allow_fpt(_allow_fpt) {}

	void (D::*exec_fpt)(I&);
	void (D::*allow_fpt)(I&);

	bool is_allowed(Tango::DeviceImpl *dev, const CORBA::Any &in_any)
	{
		extract(in_any, Command_base_in<I>::raw);
		Command_base_in<I>::cast_input();

		if (allow_fpt == NULL) {
			((D*)dev)->is_default_allowed(Tango::READ_REQ);
			return true;
		}

		((D*)dev->*allow_fpt)(Command_base_in<I>::data);
		return true;
	}

	CORBA::Any* execute(Tango::DeviceImpl *dev, const CORBA::Any &in_any)
	{
		(void)in_any;
		((D*)dev->*exec_fpt)(Command_base_in<I>::data);
		return new CORBA::Any();
	}
};

template<class O, class D> class Command<O,D,void>
	: public Command_base_out<O>, public Tango::Command
{
public:
	Command<O,D,void>(const char *_name, O (D::*_exec_fpt)(void),
			void (D::*_allow_fpt)(void) = NULL, const char *_idesc = "", const char *_odesc = "")
		: Tango::Command(_name, Tango::DEV_VOID, Command_base_out<O>::data_type, _idesc, _odesc, Tango::OPERATOR),
		exec_fpt(_exec_fpt), allow_fpt(_allow_fpt) {}

	O (D::*exec_fpt)(void);
	void (D::*allow_fpt)(void);

	bool is_allowed(Tango::DeviceImpl *dev, const CORBA::Any &in_any) {
		(void)in_any;
		if (allow_fpt == NULL) {
			((D*)dev)->is_default_allowed(Tango::READ_REQ);
			return true;
		}

		((D*)dev->*allow_fpt)();
		return true;
	}

	CORBA::Any* execute(Tango::DeviceImpl *dev, const CORBA::Any &in_any) {
		(void)in_any;
		Command_base_out<O>::data = ((D*)dev->*exec_fpt)();
		Command_base_out<O>::cast_output();

		return insert(Command_base_out<O>::raw);
	}
};

template<class D> class Command<void,D,void>
	: public Tango::Command
{
public:
	Command<void,D,void>(const char *_name, void (D::*_exec_fpt)(void),
			void (D::*_allow_fpt)(void) = NULL, const char *_idesc = "", const char *_odesc = "")
		: Tango::Command(_name, Tango::DEV_VOID, Tango::DEV_VOID, _idesc, _odesc, Tango::OPERATOR),
		exec_fpt(_exec_fpt), allow_fpt(_allow_fpt) {}

	void (D::*exec_fpt)(void);
	void (D::*allow_fpt)(void);

	bool is_allowed(Tango::DeviceImpl *dev, const CORBA::Any &in_any) {
		(void)in_any;
		if (allow_fpt == NULL) {
			((D*)dev)->is_default_allowed(Tango::READ_REQ);
			return true;
		}

		((D*)dev->*allow_fpt)();
		return true;
	}

	CORBA::Any* execute(Tango::DeviceImpl *dev, const CORBA::Any &in_any) {
		(void)in_any;
		((D*)dev->*exec_fpt)();
		return new CORBA::Any();
	}
};

} // namespace Trescone

#endif // _TRESCONE_COMMAND_H

