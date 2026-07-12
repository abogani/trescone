// Slice 3 tracer bullet: the smallest Trescone device that drives every
// marshalling path — a R/W scalar (direct member borrow), a R/W std::string
// (heap staging owned by Tango) and a R/W spectrum (array borrow on read,
// get_write_value(const T*&) copy on write). Build -> link -> Device_6Impl ->
// add_attribute -> server_init -> CORBA -> client round-trips.
#pragma once

#include <trescone/device.h>

using namespace Trescone;

class TracerDev : public Device
{
	public:
		TracerDev(Tango::DeviceClass *cl, const char *s) : Device(cl, s)
		{
			add_attribute("Current", READ_WRITE, &TracerDev::current);
			add_attribute("Label",   READ_WRITE, &TracerDev::label);
			add_attribute("Wave",    READ_WRITE, &TracerDev::wave);
		}

		void init(void) override
		{
			current = 0.0;
			label = "boot";
			for (auto &w : wave)
				w = 0.0;
			set_on();
		}

	protected:
		Tango::DevDouble current;
		std::string      label;
		Tango::DevDouble wave[4];
};
