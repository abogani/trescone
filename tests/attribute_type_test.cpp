//=============================================================================
// Trescone::Attr<C,T> maps each backing-member type to its Tango data type
// through tango_type_traits, observable via the public Tango::Attr interface
// (get_type()/get_format()). The member vocabulary is the Tango one; the
// legacy quirks (int -> DEV_STATE, unsigned int -> DEV_LONG) are gone, so
// Tango::DevLong members now register as DEV_LONG like a Pogo device would.
//
// Expected values are literal Tango DEV_* enums from the Tango IDL.
//=============================================================================

#include <trescone/attribute.h>

#include <tango/tango.h>

#include <iostream>
#include <string>

using namespace Trescone;

// A stand-in device holding one backing member per supported type. Real
// devices derive from Tango::DeviceImpl; Attr::read/write cast to C, so the
// stand-in must too. Never instantiated here.
struct Dummy : Tango::DeviceImpl
{
	Tango::DevBoolean b;
	Tango::DevUChar   uc;
	Tango::DevShort   s;
	Tango::DevUShort  us;
	Tango::DevLong    l;
	Tango::DevULong   ul;
	Tango::DevLong64  l64;
	Tango::DevULong64 ul64;
	Tango::DevFloat   f;
	Tango::DevDouble  d;
	Tango::DevState   st;
	std::string       str;
	Tango::DevDouble  wave[8];
};

#define CHECK(expr) do { if (!(expr)) { \
	std::cerr << "FAIL: " #expr "\n"; failures++; } } while (0)

template<class T>
static long type_of(T Dummy::*m)
{
	Attr<Dummy, T> a("A", Tango::READ, m, Tango::OPERATOR);
	return a.get_type();
}

int main()
{
	int failures = 0;

	// The full scalar vocabulary, each on the plain-C++ type Tango aliases it
	// to (Tango::DevLong is int, Tango::DevBoolean is bool, ...).
	CHECK(type_of(&Dummy::b)    == Tango::DEV_BOOLEAN);
	CHECK(type_of(&Dummy::uc)   == Tango::DEV_UCHAR);
	CHECK(type_of(&Dummy::s)    == Tango::DEV_SHORT);
	CHECK(type_of(&Dummy::us)   == Tango::DEV_USHORT);
	CHECK(type_of(&Dummy::l)    == Tango::DEV_LONG);
	CHECK(type_of(&Dummy::ul)   == Tango::DEV_ULONG);
	CHECK(type_of(&Dummy::l64)  == Tango::DEV_LONG64);
	CHECK(type_of(&Dummy::ul64) == Tango::DEV_ULONG64);
	CHECK(type_of(&Dummy::f)    == Tango::DEV_FLOAT);
	CHECK(type_of(&Dummy::d)    == Tango::DEV_DOUBLE);
	CHECK(type_of(&Dummy::st)   == Tango::DEV_STATE);
	CHECK(type_of(&Dummy::str)  == Tango::DEV_STRING);

	// The former quirks, pinned dead at compile time: an int member is a
	// Tango::DevLong and registers as DEV_LONG (not DEV_STATE); an unsigned
	// int member is a Tango::DevULong and registers as DEV_ULONG.
	static_assert(std::is_same_v<Tango::DevLong, int>);
	static_assert(std::is_same_v<Tango::DevULong, unsigned int>);
	static_assert(Attr<Dummy, Tango::DevLong>::data_type  == Tango::DEV_LONG);
	static_assert(Attr<Dummy, Tango::DevULong>::data_type == Tango::DEV_ULONG);
	static_assert(Attr<Dummy, Tango::DevState>::data_type == Tango::DEV_STATE);

	// Spectrum: a C-array member keeps the element type and reports SPECTRUM.
	{
		Attr<Dummy, Tango::DevDouble[8]> a("W", Tango::READ, &Dummy::wave, Tango::OPERATOR);
		CHECK(a.get_type()   == Tango::DEV_DOUBLE);
		CHECK(a.get_format() == Tango::SPECTRUM);
		static_assert(Attr<Dummy, Tango::DevDouble[8]>::format == Tango::SPECTRUM);
	}

	if (failures) { std::cerr << failures << " check(s) failed\n"; return 1; }
	std::cout << "attribute_type_test: OK\n";
	return 0;
}
