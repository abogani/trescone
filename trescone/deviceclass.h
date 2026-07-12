//=============================================================================
//
// file :        deviceclass.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#pragma once

#include <tango/tango.h>

#include <cxxabi.h>

#include <cstdlib>
#include <string>

namespace Trescone {

template<class C> class Demangle
{
	public:
		Demangle() {
			int status;
			char *realname = abi::__cxa_demangle(typeid(C).name(), 0, 0, &status);
			classname = realname;
			size_t pos = classname.rfind(":");
			if (pos != std::string::npos)
				classname = classname.substr(pos + 1);
			free(realname);
		}
	protected:
		std::string classname;
};

// One Tango::DeviceClass per Trescone device type. The Tango class name is
// the C++ class name (demangled); devices get the traditional
// (Tango::DeviceClass*, name) constructor pair; commands are registered by
// the devices themselves (add_command), so command_factory has nothing to do.
template<class C> class DeviceClass : public Demangle<C>, public Tango::DeviceClass
{
	public:
		DeviceClass() : Tango::DeviceClass(Demangle<C>::classname) {}

		void command_factory() override {}

		void device_factory(const Tango::DevVarStringArray *devlist_ptr) override
		{
			for (unsigned long i = 0; i < devlist_ptr->length(); i++) {
				// Create device and add it to the device list.
				C *t = new C(this, (*devlist_ptr)[i]);
				get_device_list().push_back(t);

				t->init_device();

				// Export: with a real database, by name; nodb / file-db, by index.
				if (Tango::Util::instance()->use_db() && !Tango::Util::instance()->use_file_db())
					export_device(get_device_list().back());
				else
					export_device(get_device_list().back(), (*devlist_ptr)[i]);
			}
		}
};

} // namespace Trescone
