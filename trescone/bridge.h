//=============================================================================
//
// file :        bridge.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_BRIDGE_H
#define _TRESCONE_BRIDGE_H

#include <tango.h>

namespace Trescone {

#define throw_exception(x) throw_exception_impl(x,__PRETTY_FUNCTION__)

class Bridge : public Tango::Device_4Impl
{
	public:
		Bridge(Tango::DeviceClass*, const char*);
		~Bridge(void);

		virtual void throw_exception_impl(const string&, const char*);

		void sleep(const unsigned int);
		void msleep(const unsigned int);

		bool is_initialized(void);
		void initialize(void);
		void deinitialize(void);
		bool is_interrupted(void);
		void interrupt(void);
		void uninterrupt(void);

		void delete_device(void);
		void init_device(void);
		void always_executed_hook(void);
		void read_attr_hardware(vector<long>&);
		void write_attr_hardware(vector<long>&);

//		long get_attribute_polling_period(string&);

	protected:
		virtual void is_init_allowed(void) = 0;
		virtual void is_attr_hardware_allowed(const string&, Tango::AttReqType) = 0;
		virtual void init(void) = 0;
		virtual void always_executed(void) = 0;
		virtual void read_hardware(void) = 0;
		virtual void write_hardware(void) = 0;
		virtual void deinit(void) = 0;

		/* Has to be implemented in the Device class
		 * but not exported to the user */
		virtual void pre_init(void) = 0;
		virtual void pre_read_hardware(void) = 0;
		virtual void post_write_hardware(set<string>&) = 0;

		bool comm_fault;

		bool _requested(set<string>&);
//		void _get_all_requests(vector<string>&);

		Tango::Database* get_writeable_database(void);

		void set_impl(Tango::DevState, const char *, const bool, const string&);

	private:
		void _attr_hardware(vector<long>&, Tango::AttReqType);

		bool initialized;

		set<string> attr_list;

		log4tango::PatternLayout *patternLayout;

		string host_rw;
		unsigned short port_rw;

		void signal_handler(long);
};

} // namespace Trescone

#endif // _TRESCONE_BRIDGE_H

