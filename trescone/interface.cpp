//=============================================================================
//
// file :        interface.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/interface.h"

#include <sys/ioctl.h>
#include <unistd.h>

namespace Trescone {

#define LOG_PTR Tango::LogAdapter::get_logger()

Interface::Interface(Device *_trdev) : Utils(_trdev), trdev(_trdev)
{
	fd = -1;
	sleep_reopen = 0;

	ibuff = NULL;
	ibuff_max_length = 0;

	_close_on_timeout = true;

	usforbyte = 0;
	ibuff = NULL;
	ibuff_length = 0;
 	maxfd = 0;
}

Interface::~Interface()
{
	if (fd != -1)
		ERROR << "File descriptor is still opened!";

	free(ibuff);
}

void Interface::close_on_timeout(bool val)
{
	_close_on_timeout = val;
}

void Interface::retrieve(void)
{
	int ret, len;

	if ((len = length()) == -1) {
		__flush(__PRETTY_FUNCTION__);
		__close(__PRETTY_FUNCTION__);
		trdev->throw_exception("Data retrieve failed!");
	}

	if ((ibuff_length + len) > ibuff_max_length) {
		unsigned char *tmp;
		ibuff_max_length = ibuff_length + len;
		tmp = (unsigned char*)realloc(ibuff, ibuff_max_length);
		if (tmp == NULL)
			free(ibuff);
		else
			ibuff = tmp;
		if (ibuff == NULL)
			ERROR << "buffer is empty!";
	}

	ret = read(fd, ibuff+ibuff_length, len);
	if (ret < 0) {
		__flush(__PRETTY_FUNCTION__);
		__close(__PRETTY_FUNCTION__);
		trdev->throw_exception("Data retrieve failed!");
	}

	ibuff_length += len;
}


void Interface::read_for(std::stringstream& strbuffer, const int numchars, struct timeval *timeout)
{
	unsigned char *buff = NULL;

	if ((buff = (unsigned char *)malloc(numchars)) == NULL)
		ERROR << "buffer is empty!";

	read_for(buff, numchars, timeout);
	strbuffer.rdbuf()->sputn((char *)buff, numchars); // Copy the characters requested into a stringstream
	free(buff);
}

void Interface::read_for(unsigned char* buff, const int numbytes, struct timeval *timeout)
{
	while (ibuff_length < numbytes) {
		// Wait for new data
		wait_event(READING, timeout);

		// Retrieve new data
		retrieve();
	}

	// Move requeste data to user's buffer
	memcpy(buff, ibuff, numbytes);

	// Remove those data from internal buffer
	memmove(ibuff, ibuff+numbytes, ibuff_length-numbytes);
	ibuff_length -= numbytes;
}

void Interface::read_until(std::stringstream& strbuffer, const char lastchar, struct timeval *timeout)
{
	int len = -1;
	unsigned char *buff = NULL;

	read_until_helper(lastchar, &len, timeout);

	if ((buff = (unsigned char *)malloc(len)) == NULL)
		ERROR << "buffer is empty!";

	// Move requeste data to user's buffer (terminator excluded)
	memcpy(buff, ibuff, len);
	strbuffer.rdbuf()->sputn((char *)buff, len);
	free(buff);

	// Remove those data from internal buffer (terminator included)
	memmove(ibuff, ibuff+(len+1), ibuff_length-(len+1));
	ibuff_length -= (len+1);
}

void Interface::read_until(unsigned char *buff, const char lastchar, struct timeval *timeout)
{
	int len = -1;

	read_until_helper(lastchar, &len, timeout);

	// Move requeste data to user's buffer (terminator excluded)
	memcpy(buff, ibuff, len);

	// Remove those data from internal buffer (terminator included)
	memmove(ibuff, ibuff+(len+1), ibuff_length-(len+1));
	ibuff_length -= (len+1);
}

void Interface::read_until_helper(const char lastchar, int *pos, struct timeval *timeout)
{
	unsigned char *ch;

	// Search for lastchar character
	ch = (unsigned char *)memchr(ibuff, lastchar, ibuff_length);

	while (ch == NULL) {
		// Wait for new data
		wait_event(READING, timeout);

		// Retrieve new data
		retrieve();

		// Search for lastchar character
		ch = (unsigned char *)memchr(ibuff, lastchar, ibuff_length);
	}

	*pos = ch-ibuff;
}

void Interface::write_all(const std::stringstream &strbuffer, struct timeval *timeout, unsigned int *_written)
{
	write_all((const unsigned char*)strbuffer.str().c_str(), strbuffer.str().size(), timeout, _written);
}

void Interface::write_all(const unsigned char *buff, const int numbytes, struct timeval *timeout, unsigned int *_written)
{
	unsigned int written_c, *written = _written == NULL? &written_c : _written;
	int total = 0;        // how many bytes we've sent
	int bytesleft = numbytes; // how many we have left to send
	int n;

	struct timeval tout;
	tout.tv_sec = 0;
	tout.tv_usec = usforbyte * 2;
	int unsent;

 	if (unsent_data() != 0)
		ERROR << "There are bytes isn't sent yet!";

	while(total < numbytes) {
		try {
			wait_event(WRITING, timeout);
		}
		catch (...) {
			*written = total;
			throw;
		}
		n = write(fd, buff+total, bytesleft);
		if (n < 0) {
			close();
			*written = total;
			trdev->throw_exception("Writing is failed!");
		}
		total += n;
		bytesleft -= n;
	}

	while ((unsent = unsent_data()) != 0) {
		if (unsent == -1) {
			close();
			*written = -1;
			trdev->throw_exception("Sending data is failed!");
		}
		if (! timerisset(timeout)) {
			ERROR << "Timeout expired!";
			if (_close_on_timeout)
				close();
			*written = numbytes - unsent;
			trdev->throw_exception("Timeout expired!");
		}
		if (timercmp(timeout, &tout, <)) {
			unsigned int t = timeout->tv_usec / 1000;
			trdev->msleep(t > 0? t : 1);
			timerclear(timeout);
		} else {
			unsigned int t = tout.tv_usec / 1000;
			trdev->msleep(t > 0? t : 1);

			struct timeval txms;
			txms.tv_sec = 0;
			if (t > 0)
				txms.tv_usec = 1000 * t;
			else
				txms.tv_usec = 1000;
			timersub(timeout, &txms, timeout);
		}
	}
	*written = total;
}

extern int interrupt_pipefd[2];
void Interface::wait_event(enum EVENT_TYPE et, struct timeval *tv)
{
	int sret;
	
	FD_ZERO(&writefds);
	FD_ZERO(&readfds);
 	FD_SET(interrupt_pipefd[0], &readfds);

	if (et == READING) {
		FD_SET(fd, &readfds);
		sret = select(maxfd + 1, &readfds, NULL, NULL, tv);
	} else { /* et == WRITING */
		FD_SET(fd, &writefds);
		sret = select(maxfd + 1, &readfds, &writefds, NULL, tv);
	}

	// Error incurred
	if (sret == -1) {
		stringstream mesg;
		mesg << "Select() error: " << sret << " " << errno << endl;
		close();
		trdev->throw_exception(mesg.str());
	}

	// Timeout expired
	if (sret == 0) {
		DEBUG << "Timeout expired!";
		if (_close_on_timeout)
			close();
		trdev->throw_exception("Timeout expired!");
	}

	// Pipe file descriptor is ready (interrupt requested)
	if (FD_ISSET(interrupt_pipefd[0], &readfds))
		trdev->throw_exception("Activity interrupted");

	// Some regular file descriptors are ready
	if (et == READING) {
		if (FD_ISSET(fd, &readfds))
			return;
	} else { /* et == WRITING */
		if (FD_ISSET(fd, &writefds))
			return;
	}

	stringstream mesg;
	mesg << "Unhandled error: " << sret << " " << errno << endl;
	close();
	trdev->throw_exception(mesg.str());
}

void Interface::dump_buffer_impl(const enum dump_type dt, const char *pr_func)
{
	dump_impl(dt, ibuff, unread_data(), pr_func);
}

int Interface::unread_data(void)
{
	(void)retrieve();
	return ibuff_length;
}

int Interface::length(void)
{
	int to_read, ret;

	/* FIONREAD is synonymous to SIOCINQ */
	ret = ioctl(fd, FIONREAD, &to_read);

	return ret == -1? ret : to_read;
}

int Interface::unsent_data(void)
{
	int to_send, ret;

	/* TIOCOUTQ is synonymous to SIOCOUTQ */
	ret = ioctl(fd, TIOCOUTQ, &to_send);

	return ret == -1? ret : to_send;
}

int Interface::__flush(const char *prfunc)
{
	stringstream msg;

	msg << "Flushed " << ibuff_length << " bytes from internal receiving buffer (SIN: "
		<< length() << " SOUT: " << unsent_data() << ").";
	DEBUG_STREAM << prfunc << " " << msg.str();

	ibuff_length = 0;
	return ibuff_length;
}

int Interface::flush(void)
{
	(void)retrieve();
	return __flush(__PRETTY_FUNCTION__);
}

void Interface::__close(const char *prfunc)
{
	if (fd != -1) {
		if (::close(fd) == -1)
			ERROR_STREAM << prfunc << " " << strerror(errno);

		fd = -1;
	}
}

void Interface::close(void)
{
	if (fd != -1)
		flush();
	__close(__PRETTY_FUNCTION__);
}

void Interface::init(void)
{
	ibuff_length = 0;
	
 	maxfd = interrupt_pipefd[0] > fd? interrupt_pipefd[0] : fd;
}

} // namespace Trescone
