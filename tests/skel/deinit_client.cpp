// Issues a DevRestart (the "Init" device command) so the runner can observe
// the delete_device -> deinit, init_device -> init sequence.
#include <tango/tango.h>

#include <iostream>

int main(int argc, char *argv[])
{
	if (argc < 3) { std::cerr << "usage: deinit_client <url> <command>\n"; return 2; }
	const char *cmd = argv[2];
	try {
		Tango::DeviceProxy dev(argv[1]);
		dev.command_inout(cmd);
		std::cout << cmd << " command issued\n";
	}
	catch (Tango::DevFailed &e) {
		// Kill tears the server down mid-call; a broken connection is expected.
		std::cerr << "(note) " << cmd << ": " << e.errors[0].desc << "\n";
	}
	return 0;
}
