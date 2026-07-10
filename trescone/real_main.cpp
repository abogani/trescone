//=============================================================================
//
// file :        real_main.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//=============================================================================

#include "trescone/real_main.h"

// Write cvs tag into the objet file
const char *TagName = "$Name:  $";

namespace Trescone {

vector<DeviceClass<void>*> __deviceclass_list;
int interrupt_pipefd[2];
volatile bool interrupted;

const char *bad_alloc_message = "Can't allocate memory to store device object !!!\nExiting";
const char *corba_exception = "Can't allocate memory to store device object !!!\nExiting";

void setup(int argc,char *argv[])
{
 	interrupted = false;
 	bool error = false;

	if (pipe((int*)interrupt_pipefd) == -1)
		cout << "pipe() error!" << endl;
 
	try {
		// Initialise the device server
		Tango::Util::init(argc,argv);
	}
	catch (bad_alloc)
	{
		cout << bad_alloc_message << endl;
 		error = true;
	}
	catch (CORBA::Exception &e)
	{
		Tango::Except::print_exception(e);
		cout << corba_exception << endl;
 		error = true;
	}
 	if (error)
 		exit(EXIT_FAILURE);
}

int loop(vector<DeviceClass<void>*> &devclass_list)
{
	bool error = false;

	copy(devclass_list.begin(), devclass_list.end(), back_inserter(__deviceclass_list));

	try
	{
		// Create the device server singleton
		//	which will create everything
		Tango::Util::instance()->server_init(false);

		// Run the endless loop
		cout << "Ready to accept request" << endl;
		Tango::Util::instance()->server_run();
		Tango::Util::instance()->server_cleanup();
	}
	catch (bad_alloc)
	{
		cout << bad_alloc_message << endl;
		error = true;
	}
	catch (CORBA::Exception &e)
	{
		Tango::Except::print_exception(e);
		cout << corba_exception << endl;
		error = true;
	}

 	::close(interrupt_pipefd[0]);
 	::close(interrupt_pipefd[1]);

	if (error)
		exit(EXIT_FAILURE);
	exit(EXIT_SUCCESS);
}

} // namespace Trescone

void Tango::DServer::class_factory()
{
	vector<Trescone::DeviceClass<void>*>::const_iterator cit;
	for (cit = Trescone::__deviceclass_list.begin(); cit != Trescone::__deviceclass_list.end(); ++cit)
		add_class((*cit));
}

