//=============================================================================
//
// file :        interface.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_INTERFACE_H
#define _TRESCONE_INTERFACE_H

#include "trescone/device.h"
#include "trescone/utils.h"

namespace Trescone {

enum EVENT_TYPE { READING, WRITING };

#define dump_buffer(x) dump_buffer_impl(x,__PRETTY_FUNCTION__)

class Interface : public Utils {
	public:
		Interface(Device *);
		virtual ~Interface();
		// Common
		virtual void check_and_reopen(void) {} // Check and open with same open's parameters
		void dump_buffer_impl(const enum dump_type, const char*);
		virtual bool is_initialized(void) { return false; }
		int flush(void);
		void close_on_timeout(bool);
		// ASCII oriented comunication
		void read_until(std::stringstream&, const char, struct timeval*);
		void read_for(std::stringstream&, const int, struct timeval*);
		void write_all(const std::stringstream&, struct timeval*, unsigned int* = NULL);
		// Binary oriented comunication
		void read_until(unsigned char*, const char, struct timeval*);
		void read_for(unsigned char*, const int, struct timeval*);
		void write_all(const unsigned char*, const int, struct timeval*, unsigned int* = NULL);

	protected:
		virtual void close(void);
		int fd; 		// File descriptor
		int sleep_reopen;	// Sleep before do an reopen attempt
		unsigned int usforbyte; // Estimate necessary microseconds to send a byte
		virtual void wait_event(enum EVENT_TYPE, struct timeval*);
		int unsent_data(void);
		int unread_data(void);
		void init(void);	// Initialize myinterface's internal structures
		bool _close_on_timeout;	// Close file descriptor when incur in any timeout
		int ibuff_length;	// Internal buffer length
		int length(void);	// Unread data in the system's receveing data queue
		Device *trdev;
 		int maxfd;              // Max file descriptors number

	private:
		fd_set readfds;		// Reading file descriptors
		fd_set writefds;	// Writing file descriptors
		unsigned char *ibuff;	// Internal buffer
		int ibuff_max_length;	// Internal buffer max length
		void retrieve(void);	// Retrieve data from file descriptor
		void read_until_helper(const char, int*, struct timeval*); // Helper function for read_until family functions
		int __flush(const char*);	// Flush internal buffer without retrieve new data
		void __close(const char*);	// Close which in turn use __flush()
};

} // namespace Trescone

#endif // _TRESCONE_INTERFACE_H
