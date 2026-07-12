//=============================================================================
//
// file :        real_main.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//=============================================================================

#include "trescone/real_main.h"

#include <tango/server/DServerClass.h>

#include <cstdlib>
#include <iostream>
#include <new>
#include <string>
#include <vector>

namespace Trescone {

namespace {

// The device classes run() registers, picked up by the DServer factory below.
std::vector<Tango::DeviceClass*> registered_classes;

// Tango 10.4 registers device classes through a DServer subclass whose
// class_factory() adds them, wired to Util via register_dserver_constructor
// (the old out-of-line Tango::DServer::class_factory definition is gone).
class DServer : public Tango::DServer
{
	public:
		DServer(Tango::DeviceClass *cl, const std::string &name, const std::string &desc,
				Tango::DevState state, const std::string &status)
			: Tango::DServer(cl, name.c_str(), desc.c_str(), state, status.c_str()) {}

	private:
		void class_factory() override
		{
			for (auto *dc : registered_classes)
				add_class(dc);
		}
};

Tango::DServer *dserver_constructor(Tango::DeviceClass *cl, const std::string &name,
		const std::string &desc, Tango::DevState state, const std::string &status)
{
	return new DServer(cl, name, desc, state, status);
}

const char *bad_alloc_message = "Can't allocate memory to store device object !!!\nExiting";
const char *corba_exception   = "A CORBA exception was raised while starting the device server !!!\nExiting";

} // namespace

namespace detail {

void setup(int argc, char *argv[])
{
	try {
		// Initialise the device server.
		Tango::Util::init(argc, argv);
		Tango::Util::instance()->register_dserver_constructor(&dserver_constructor);
		return;
	}
	catch (std::bad_alloc &) {
		std::cout << bad_alloc_message << std::endl;
	}
	catch (CORBA::Exception &e) {
		Tango::Except::print_exception(e);
		std::cout << corba_exception << std::endl;
	}
	exit(EXIT_FAILURE);
}

int loop(const std::vector<Tango::DeviceClass*> &devclass_list)
{
	registered_classes.insert(registered_classes.end(),
			devclass_list.begin(), devclass_list.end());

	try {
		// Create the device server singleton which creates everything.
		Tango::Util::instance()->server_init(false);

		// Run the endless loop.
		std::cout << "Ready to accept request" << std::endl;
		Tango::Util::instance()->server_run();
		Tango::Util::instance()->server_cleanup();
	}
	catch (std::bad_alloc &) {
		std::cout << bad_alloc_message << std::endl;
		return EXIT_FAILURE;
	}
	catch (CORBA::Exception &e) {
		Tango::Except::print_exception(e);
		std::cout << corba_exception << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}

} // namespace detail

} // namespace Trescone
