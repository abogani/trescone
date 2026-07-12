// Slice 4a: attributes, typed/void commands, and allow-gates on the skel
// device, driven through DeviceProxy.
#include <tango/tango.h>

#include <iostream>
#include <string>

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::cerr << "FAIL: " << msg << "\n"; failures++; } } while (0)

static double read_double(Tango::DeviceProxy &d, const char *name)
{
	Tango::DeviceAttribute da = d.read_attribute(name);
	double v = 0.0; da >> v; return v;
}

static long read_long(Tango::DeviceProxy &d, const char *name)
{
	Tango::DeviceAttribute da = d.read_attribute(name);
	Tango::DevLong v = 0; da >> v; return v;   // Counter is DEV_LONG (32-bit)
}

int main(int argc, char *argv[])
{
	if (argc < 2) { std::cerr << "usage: client <url>\n"; return 2; }
	Tango::DeviceProxy dev(argv[1]);

	try {
		// Counter is a read-only DEV_LONG that always_executed() advances on
		// each served request. Issue a command between reads to advance it.
		long c1 = read_long(dev, "Counter");
		dev.command_inout("On");
		dev.command_inout("On");
		long c2 = read_long(dev, "Counter");
		CHECK(c2 > c1, "Counter should advance across requests (" << c1 << " -> " << c2 << ")");

		// Writable Current round-trips within the limit.
		Tango::DeviceAttribute w("Current", (Tango::DevDouble)5.0);
		dev.write_attribute(w);
		CHECK(read_double(dev, "Current") == 5.0, "Current write/read round-trip");

		// Typed command Scale returns current * factor.
		Tango::DeviceData in, out;
		in << (Tango::DevDouble)2.0;
		out = dev.command_inout("Scale", in);
		Tango::DevDouble scaled = 0.0; out >> scaled;
		CHECK(scaled == 10.0, "Scale(2.0) should be current*2 = 10.0, got " << scaled);

		// Void command On is permitted while healthy.
		bool on_ok = true;
		try { dev.command_inout("On"); } catch (Tango::DevFailed &) { on_ok = false; }
		CHECK(on_ok, "On command should be allowed while healthy");
	}
	catch (Tango::DevFailed &e) {
		std::cerr << "FAIL (healthy path threw): " << e.errors[0].desc << "\n";
		failures++;
	}

	// Drive the device into FAULT (Current above CurrentLimit=10) and confirm
	// the allow-gates deny by throwing. Every value written here stays > limit
	// so the device remains faulted throughout.
	try {
		Tango::DeviceAttribute w("Current", (Tango::DevDouble)20.0);
		dev.write_attribute(w);
		Tango::DevState st = dev.state();   // runs always_executed() -> FAULT
		CHECK(st == Tango::FAULT, "device should be FAULT after Current exceeds limit, got "
				<< Tango::DevStateName[st]);

		bool on_denied = false;
		try { dev.command_inout("On"); } catch (Tango::DevFailed &) { on_denied = true; }
		CHECK(on_denied, "On command should be denied while FAULT");

		bool write_denied = false;
		try {
			Tango::DeviceAttribute w2("Current", (Tango::DevDouble)30.0);
			dev.write_attribute(w2);
		} catch (Tango::DevFailed &) { write_denied = true; }
		CHECK(write_denied, "writing Current should be denied while FAULT");
	}
	catch (Tango::DevFailed &e) {
		std::cerr << "FAIL (fault path): " << e.errors[0].desc << "\n";
		failures++;
	}

	if (failures) { std::cerr << failures << " check(s) failed\n"; return 1; }
	std::cout << "skel_attr_cmd_client: OK\n";
	return 0;
}
