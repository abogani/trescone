//=============================================================================
//
// file :        file.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/file.h"

#include <sys/stat.h>
#include <fcntl.h>

namespace Trescone {

#define LOG_PTR Tango::LogAdapter::get_logger()

void File::open()
{
	DEBUG << "entering...";
	int flags;

	if ((fd = ::open(filename.c_str(), O_RDONLY | O_NOCTTY | O_NONBLOCK)) == -1)
		throw_exception("Unable to open file!");
	flags = fcntl(fd, F_GETFL, 0);
	fcntl(fd, F_SETFL, flags & ~O_NONBLOCK);

	Interface::init();
	is_open();
	set_on();
}

void File::check_and_reopen(void)
{
	if (fd == -1)
		open();
}

void File::close(void)
{
	DEBUG << "entering...";

	Interface::close();
}

void File::is_open()
{
	if (fd == -1)
		throw_exception("File is already in use!");
}

void File::deinit(void)
{
	DEBUG << "entering...";
	close();
}

void File::init(void)
{
	DEBUG << "entering...";

	get_property("Filename", filename);
	get_property("RestartAfter", restartafter);

	open();
}

bool File::is_initialized(void)
{
	return Device::is_initialized();
}

void File::throw_exception_impl(const string &mesg, const char *pr_func)
{
	set_comm_fault(mesg);
	Bridge::throw_exception_impl(mesg, pr_func);
}

void File::wait_event(enum EVENT_TYPE et, struct timeval *tv)
{
	if (length() == 0) {
		lseek(fd, 0, SEEK_SET);
		usleep(restartafter*1000);
	}

	Interface::wait_event(et, tv);
}

} // namespace Trescone
