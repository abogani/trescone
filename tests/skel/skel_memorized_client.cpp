// Slice 4b: after memorized-init, the Setpoint write value must equal the
// value seeded in the database, proving the restored value reached the member.
#include <tango/tango.h>

#include <cstdlib>
#include <iostream>

int main(int argc, char *argv[])
{
	if (argc < 3) { std::cerr << "usage: client <url> <expected>\n"; return 2; }
	double expected = std::atof(argv[2]);

	int failures = 0;
	try {
		Tango::DeviceProxy dev(argv[1]);

		// The memorized write value was restored into the setpoint member, so
		// the attribute read reflects it.
		Tango::DeviceAttribute da = dev.read_attribute("Setpoint");
		double read_val = 0.0;
		da >> read_val;
		std::cout << "Setpoint read = " << read_val << "\n";

		if (read_val != expected) {
			std::cerr << "FAIL: memorized Setpoint " << read_val
				<< " != seeded " << expected << "\n";
			failures++;
		}

		// setpoint != 0 -> always_executed() drives the device ON.
		Tango::DevState st = dev.state();
		std::cout << "state = " << Tango::DevStateName[st] << "\n";
		if (st != Tango::ON) {
			std::cerr << "FAIL: expected ON (setpoint restored non-zero), got "
				<< Tango::DevStateName[st] << "\n";
			failures++;
		}
	}
	catch (Tango::DevFailed &e) {
		std::cerr << "FAIL: DevFailed: " << e.errors[0].desc << "\n";
		return 1;
	}

	if (failures) return 1;
	std::cout << "skel_memorized_client: OK\n";
	return 0;
}
