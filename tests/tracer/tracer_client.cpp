// DeviceProxy client for the Slice 3 tracer bullet: writes then reads back
// each attribute (scalar double, scalar string, double spectrum) on the nodb
// device, asserting every round-trip value.
#include <tango/tango.h>

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char *argv[])
{
	if (argc < 2) { std::cerr << "usage: tracer_client <device-url>\n"; return 2; }
	std::string url = argv[1];

	int failures = 0;
	try {
		Tango::DeviceProxy dev(url);

		// Ping: the device must be alive and its state readable.
		Tango::DevState st = dev.state();
		std::cout << "state = " << Tango::DevStateName[st] << "\n";

		// Scalar double: direct member borrow on both directions.
		Tango::DeviceAttribute w("Current", (Tango::DevDouble)42.5);
		dev.write_attribute(w);

		Tango::DeviceAttribute r = dev.read_attribute("Current");
		Tango::DevDouble got = 0.0;
		r >> got;
		std::cout << "Current read back = " << got << "\n";
		if (got != 42.5) { std::cerr << "FAIL: expected 42.5, got " << got << "\n"; failures++; }

		// Scalar string: read must return the heap-staged copy (initial value
		// first, then the written one -- the write path assigns the member).
		Tango::DeviceAttribute r0 = dev.read_attribute("Label");
		std::string sgot;
		r0 >> sgot;
		std::cout << "Label initial = " << sgot << "\n";
		if (sgot != "boot") { std::cerr << "FAIL: expected boot, got " << sgot << "\n"; failures++; }

		std::string sset = "trescone";
		Tango::DeviceAttribute ws("Label", sset);
		dev.write_attribute(ws);
		Tango::DeviceAttribute rs = dev.read_attribute("Label");
		rs >> sgot;
		std::cout << "Label read back = " << sgot << "\n";
		if (sgot != "trescone") { std::cerr << "FAIL: expected trescone, got " << sgot << "\n"; failures++; }

		// Spectrum: write four elements, read them back.
		std::vector<Tango::DevDouble> vset{1.5, 2.5, 3.5, 4.5};
		Tango::DeviceAttribute wv("Wave", vset);
		dev.write_attribute(wv);
		Tango::DeviceAttribute rv = dev.read_attribute("Wave");
		std::vector<Tango::DevDouble> vgot;
		// R/W spectrum replies carry read part + set-point part; take the read part.
		rv.extract_read(vgot);
		std::cout << "Wave read back =";
		for (auto v : vgot) std::cout << " " << v;
		std::cout << "\n";
		if (vgot != vset) { std::cerr << "FAIL: spectrum round-trip mismatch\n"; failures++; }
	}
	catch (Tango::DevFailed &e) {
		std::cerr << "FAIL: DevFailed: " << e.errors[0].desc << "\n";
		return 1;
	}

	if (failures) return 1;
	std::cout << "tracer_client: OK\n";
	return 0;
}
