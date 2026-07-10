//=============================================================================
//
// file :        serial.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/serial.h"

#include <sys/stat.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <termios.h>
#include <map>

namespace Trescone {

#define LOG_PTR Tango::DeviceImpl::get_logger()

void Serial::open()
{
	DEBUG << "entering...";

	int baudforbyte = 1; // Starter bit
	int flags; // Serial port configuration flags

	/* Real open */
	if ((fd = ::open(serialline.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK)) == -1)
		throw_exception("Unable to open serial port!");
	flags = fcntl(fd, F_GETFL, 0);
	fcntl(fd, F_SETFL, flags & ~O_NONBLOCK);

	/* Common */
	struct termios options;
	memset(&options, 0, sizeof(struct termios));

	options.c_cflag |= (CLOCAL | CREAD);
	options.c_oflag &= ~OPOST;
	options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG | IEXTEN);
	options.c_iflag &= ~(INPCK | ISTRIP);

	/* Baud rate */
	map<unsigned long, speed_t> baudrates_db;
	baudrates_db[4000000] = B4000000; baudrates_db[3500000] = B3500000;
	baudrates_db[3000000] = B3000000; baudrates_db[2500000] = B2500000;
	baudrates_db[2000000] = B2000000; baudrates_db[1500000] = B1500000;
	baudrates_db[1000000] = B1000000; baudrates_db[921600]  = B921600;
	baudrates_db[576000]  = B576000;  baudrates_db[500000]  = B500000;
	baudrates_db[460800]  = B460800;  baudrates_db[230400]  = B230400;
	baudrates_db[115200]  = B115200;  baudrates_db[57600]   = B57600;
	baudrates_db[38400]   = B38400;   baudrates_db[19200]   = B19200;
	baudrates_db[9600]    = B9600;    baudrates_db[4800]    = B4800;
	baudrates_db[2400]    = B2400;    baudrates_db[1800]    = B1800;
	baudrates_db[1200]    = B1200;    baudrates_db[600]     = B600;
	baudrates_db[300]     = B300;     baudrates_db[200]     = B200;
	baudrates_db[150]     = B150;     baudrates_db[134]     = B134;
	baudrates_db[110]     = B110;     baudrates_db[75]      = B75;
	baudrates_db[50]      = B50;
	cfsetispeed(&options, baudrates_db[baudrate]);
	cfsetospeed(&options, baudrates_db[baudrate]);

	/* Data bits */
	map<unsigned short, tcflag_t> databits_db;
	databits_db[8] = CS8;
	databits_db[7] = CS7;
	databits_db[6] = CS6;
	databits_db[5] = CS5;
	options.c_cflag &= ~CSIZE;
	options.c_cflag |= databits_db[databits];
	baudforbyte += databits;

	/* Stop bits */
	switch (stopbits) {
		case 1:
			options.c_cflag &= ~CSTOPB;
			baudforbyte += 1;
			break;
		case 2:
			options.c_cflag |= CSTOPB;
			baudforbyte += 2;
			break;
		default:
			throw_exception("Error setting stop bits parameter!");
	}

	/* Parity bits */
	transform(parity.begin(), parity.end(), parity.begin(), ::tolower);
	if (parity == "even") {
		options.c_cflag |= PARENB;
		options.c_cflag &= ~PARODD;
		baudforbyte += 1;
	} else if (parity == "odd") {
		options.c_cflag |= PARENB;
		options.c_cflag |= PARODD;
		baudforbyte += 1;
	} else if (parity == "none" ) {
		options.c_cflag &= ~PARENB;
	} else
		throw_exception("Error setting parity bits parameter!");

	/* Flow control */
	transform(flowcontrol.begin(), flowcontrol.end(), flowcontrol.begin(), ::tolower);
	options.c_iflag &= ~(IXON | IXOFF | IXANY);
	options.c_cflag &= ~CRTSCTS;


	/* This snippet make full null modem cable works
	 * on a 3-wire only configuration
		int status;
		ioctl(fd, TIOCMGET, &status);
		status |= TIOCM_DTR;
		ioctl(fd, TIOCMSET, &status);
		usleep(10000);
		status &= ~TIOCM_DTR;
		ioctl(fd, TIOCMSET, &status);
	*/
	if (flowcontrol == "xonxoff") {
		options.c_iflag |= (IXON | IXOFF | IXANY);
	} else if (flowcontrol == "rtscts") {
		options.c_cflag |= CRTSCTS;
	} else if (flowcontrol == "dtrdsr") {
		throw_exception("Flow control DTRDSR isn't supported yet!");
	} else if (flowcontrol == "none") {
		// Make nothing
	} else {
		throw_exception("Error setting flow control parameter!");
	}

	/* Set necessary serial parameters */
	if (tcsetattr(fd, TCSADRAIN, &options) == -1)
			throw_exception("Error setting all serial parameters!");

	usforbyte = (unsigned int)((1 / (double)(baudrate/baudforbyte)) * 1000000) + 1;

	Interface::init();

	connected = true;
	set_on();
}

void Serial::check_and_reopen(void)
{
	if (! connected)
		open();
}

void Serial::close(void)
{
	DEBUG << "entering...";

	connected = false;
	Interface::close();
}

void Serial::write_syncing_with_byte_echo(const std::stringstream &strbuffer,
		struct timeval *timeout, unsigned int *written)
{
	return write_syncing_with_byte_echo((const unsigned char*)strbuffer.str().c_str(),
			strbuffer.str().size(), timeout, written);
}

void Serial::write_syncing_with_byte_echo(const unsigned char *buff, const int numbytes,
		struct timeval *timeout, unsigned int *_written)
{
	unsigned int written_c, *written = _written == NULL? &written_c : _written;
	int i;

	for(i=0; i<numbytes; i++) {
		unsigned char byte;
		unsigned int discard;
		try {
			write_all(&buff[i], 1, timeout, &discard);
			read_for(&byte, 1, timeout);
		}
		catch (...) {
			*written = i;
			throw;
		}
		if (buff[i] != byte) {
			stringstream mesg;
			mesg << "Serial echoing failed (expected: " << buff[i] << " received: " << byte << ")!" << ends;
			close();
			*written = i;
			throw_exception(mesg.str());
		}
	}
	*written = i++;
}

void Serial::deinit(void)
{
	DEBUG << "entering...";
	close();
}

void Serial::init(void)
{
	DEBUG << "entering...";

	get_property("serialline", serialline);
	get_property("baudrate", baudrate);
	get_property("charlength", databits);
	get_property("stopbits", stopbits);
	get_property("parity", parity);
	get_property("flowcontrol", flowcontrol);

	open();
}

bool Serial::is_initialized(void)
{
	return Device::is_initialized();
}

void Serial::throw_exception_impl(const string &mesg, const char *pr_func)
{
	set_comm_fault(mesg);
	Bridge::throw_exception_impl(mesg, pr_func);
}

} // namespace Trescone
