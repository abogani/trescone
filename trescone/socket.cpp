//=============================================================================
//
// file :        socket.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/socket.h"

#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>

namespace Trescone {

// ATTENZIONE:
// Sulle diskless powerpc c'e' un baco del kernel (risolto poi nel 2.6.28)
// che rende non bloccanti chiamate recv() che contengono contemporaneamente
// i flags MSG_PEEK e MSG_WAITALL (in questo caso infatti il flag MSG_WAITALL
// viene ignorato).

#define LOG_PTR Tango::LogAdapter::get_logger()

void Socket::open()
{
	DEBUG << "entering...";

	char ipstr[INET6_ADDRSTRLEN];

	struct sockaddr_in sa;
	memset(&sa, 0, sizeof(sa));

	struct addrinfo hints;
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	struct addrinfo *res, *p;

	if( inet_pton(AF_INET, hostname.c_str(), &(sa.sin_addr))>0 )
	{
		sa.sin_family = AF_INET;
		sa.sin_port = htons(port);
	}
	else if( getaddrinfo(hostname.c_str(), NULL, &hints, &res)==0 )
	{
		for(p=res; p!=NULL; p=p->ai_next)
		{
			if(p->ai_family == AF_INET)
			{
				inet_ntop(p->ai_family, &(((struct sockaddr_in *)p->ai_addr)->sin_addr), ipstr, sizeof ipstr);
				sa.sin_addr = ((struct sockaddr_in *)p->ai_addr)->sin_addr;
				sa.sin_family = ((struct sockaddr_in *)p->ai_addr)->sin_family;
				sa.sin_port = htons(port);
			}
		}
		freeaddrinfo(res);
	}
	else
		throw_exception("Name resolution fails!");

	if ((fd = socket(PF_INET, SOCK_STREAM, 0)) == -1)
		throw_exception("Socket creation fails!");

	/* Disable Nagle algorithm */
	int flag = 1;
	if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, (char *)&flag, sizeof(flag)) == -1)
		throw_exception("Error enabling TCP_NODELAY option!");

	/* Set up linger timeout to 1 second */
	struct linger so_linger;
	so_linger.l_onoff = 1;
	so_linger.l_linger = 1;

	if (setsockopt(fd, SOL_SOCKET, SO_LINGER, &so_linger, sizeof so_linger) == -1)
		ERROR << "setsockopt returns -1!";

	/* Make socket non-blocking for connect() */
	int flags = fcntl(fd, F_GETFL, 0);
	if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1)
		throw_exception("Error setting socket in non-blocking mode!");

	usforbyte = 10000;

	/* Finally connect */
	if (connect(fd, (struct sockaddr*)&sa, sizeof(struct sockaddr)) == -1) {
		if (errno != 115)
			throw_exception("Connection fail!");
	}

	/* Make socket blocking again */
	if (fcntl(fd, F_SETFL, flags & ~O_NONBLOCK) == -1)
		throw_exception("Error setting socket in blocking mode!");

	Interface::init();
	is_open();
	set_on();
}

void Socket::check_and_reopen(void)
{
	if (fd == -1)
		open();
}

void Socket::close(void)
{
	DEBUG << "entering...";

	Interface::close();
}

void Socket::is_open()
{
	struct timeval tout;
	tout.tv_sec = 2;
	tout.tv_usec = 0;

	int err = 0;
	socklen_t len = sizeof(err);

	wait_event(WRITING, &tout);

	if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len) == -1)
		throw_exception("Fail to retrieve the socket status!");

	if (err != 0) {
		stringstream ss;
		ss << "Error " << err << " found on socket!";
		ERROR << ss.str();

		if (err == ECONNREFUSED) {
			// Device is going to refused too much fast re-open attempt
			msleep(sleep_reopen);
			sleep_reopen += 100;
		}

		close();
	} else {
		/* err == 0 */
		sleep_reopen = 0;
		return;
	}

	throw_exception("Connection fail!");
}

void Socket::deinit(void)
{
	DEBUG << "entering...";
	close();
}

void Socket::init(void)
{
	DEBUG << "entering...";

	get_property("hostname", hostname);
	get_property("port", port);

	open();
}

bool Socket::is_initialized(void)
{
	return Device::is_initialized();
}

void Socket::throw_exception_impl(const string &mesg, const char *pr_func)
{
	set_comm_fault(mesg);
	Bridge::throw_exception_impl(mesg, pr_func);
}


} // namespace Trescone
