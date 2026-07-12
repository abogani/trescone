//=============================================================================
// Seam 3 (Slice 1): Trescone::Command<O,C,I> derives the correct Tango
// CmdArgType for its in/out arguments, observable through the public
// Tango::Command::get_in_type()/get_out_type() interface.
//
// Expected values are literal Tango CmdArgType enums taken from the Tango IDL
// (the independent source of truth), NOT recomputed via tango_type_traits.
//=============================================================================

#include <trescone/command.h>

#include <tango/tango.h>

#include <cassert>
#include <iostream>

using namespace Trescone;

// A stand-in device type. Real Trescone devices always derive from
// Tango::DeviceImpl (via Device_6Impl); Command::execute static_casts to C, so
// the stand-in must model that. It is never instantiated here.
struct Dummy : Tango::DeviceImpl
{
    Tango::DevDouble scale(Tango::DevDouble &a) { return a; }   // O=DevDouble, I=DevDouble
    Tango::DevLong   inc(Tango::DevLong &a)     { return a; }   // O=DevLong,   I=DevLong   (32-bit)
    Tango::DevLong64 wide(Tango::DevLong64 &a)  { return a; }   // O=DevLong64, I=DevLong64 (64-bit)
    Tango::DevState  st(Tango::DevState &a)     { return a; }   // O=DevState,  I=DevState
    void             sink(Tango::DevDouble &)   {}              // O=void,      I=DevDouble
    Tango::DevDouble source(void)               { return 0.0; } // O=DevDouble, I=void
    void             ping(void)                 {}              // O=void,      I=void
    void             allow(void)                {}              // allow is always void(void)

    // Real devices provide this shared state/health gate; the command
    // is_allowed body (a virtual, so instantiated with the class) calls it.
    void is_default_allowed(Tango::AttReqType) {}
};

#define CHECK(expr) do { if (!(expr)) { \
    std::cerr << "FAIL: " #expr "\n"; failures++; } } while (0)

int main()
{
    int failures = 0;

    Command<Tango::DevDouble, Dummy, Tango::DevDouble> c_dd("Scale", &Dummy::scale);
    CHECK(c_dd.get_in_type()  == Tango::DEV_DOUBLE);
    CHECK(c_dd.get_out_type() == Tango::DEV_DOUBLE);

    Command<Tango::DevLong, Dummy, Tango::DevLong> c_ll("Inc", &Dummy::inc);
    CHECK(c_ll.get_in_type()  == Tango::DEV_LONG);   // int-width command stays 32-bit
    CHECK(c_ll.get_out_type() == Tango::DEV_LONG);

    Command<Tango::DevLong64, Dummy, Tango::DevLong64> c_l64("Wide", &Dummy::wide);
    CHECK(c_l64.get_in_type()  == Tango::DEV_LONG64); // long-width command is 64-bit
    CHECK(c_l64.get_out_type() == Tango::DEV_LONG64);

    Command<Tango::DevState, Dummy, Tango::DevState> c_st("St", &Dummy::st);
    CHECK(c_st.get_in_type()  == Tango::DEV_STATE);
    CHECK(c_st.get_out_type() == Tango::DEV_STATE);

    Command<void, Dummy, Tango::DevDouble> c_sink("Sink", &Dummy::sink);
    CHECK(c_sink.get_in_type()  == Tango::DEV_DOUBLE);
    CHECK(c_sink.get_out_type() == Tango::DEV_VOID);

    Command<Tango::DevDouble, Dummy, void> c_src("Source", &Dummy::source);
    CHECK(c_src.get_in_type()  == Tango::DEV_VOID);
    CHECK(c_src.get_out_type() == Tango::DEV_DOUBLE);

    Command<void, Dummy, void> c_ping("Ping", &Dummy::ping);
    CHECK(c_ping.get_in_type()  == Tango::DEV_VOID);
    CHECK(c_ping.get_out_type() == Tango::DEV_VOID);

    // The allow-function is always void(C::*)(void), decoupled from arity.
    Command<void, Dummy, void> c_allow("Ping2", &Dummy::ping, &Dummy::allow);
    CHECK(c_allow.get_in_type()  == Tango::DEV_VOID);
    CHECK(c_allow.get_out_type() == Tango::DEV_VOID);

    if (failures) { std::cerr << failures << " check(s) failed\n"; return 1; }
    std::cout << "command_type_test: OK\n";
    return 0;
}
