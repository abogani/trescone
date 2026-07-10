//=============================================================================
//
// file :        deviceclass.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_DEVICECLASS_H
#define _TRESCONE_DEVICECLASS_H

#include <tango.h>
#include <trescone/bridge.h>
#include <cxxabi.h>

namespace Trescone {

template<class C> class Demangle
{
	public:
		Demangle() {
			int status;
			char *realname;
			realname = abi::__cxa_demangle(typeid(C).name(), 0, 0, &status);
			classname = realname;
			size_t pos = classname.rfind(":");
			if (pos != string::npos)
				classname = classname.substr(pos+1);
			free(realname);
		}
	protected:
		string classname;
};

template<class C> class DeviceClass;

template<> class DeviceClass<void> : public Tango::DeviceClass
{
	public:
		DeviceClass(string &s) : Tango::DeviceClass(s) {}
		friend class Device;
};

template<class C> class DeviceClass : public Demangle<C>, public DeviceClass<void>
{
	public:
		DeviceClass() : DeviceClass<void>(Demangle<C>::classname) {}
		void command_factory() {}
		void delete_dev(long idx,Tango::Util *tg,PortableServer::POA_ptr r_poa) {
			device_list[idx]->set_py_device(false);
			((Bridge*)device_list[idx])->deinitialize();
			device_list[idx]->delete_device();
			Tango::DeviceClass::delete_dev(idx, tg, r_poa);
		}
		void device_factory(const Tango::DevVarStringArray *devlist_ptr) {
			// Create all devices
			for (unsigned long i=0 ; i < devlist_ptr->length() ; i++)
			{
				cout4 << "Device name : " << (*devlist_ptr)[i].in() << endl;

				// Create device and add it into the device list
				C *t  = new C(this, (*devlist_ptr)[i]);
				device_list.push_back(t);

				// Initialize
				t->init_device();

				// Export device to the outside world
				// Check before if database used.
				if ((Tango::Util::_UseDb == true) && (Tango::Util::_FileDb == false))
					export_device(device_list.back());
				else
					export_device(device_list.back(), (*devlist_ptr)[i]);
			}
		}
};

} // namespace Trescone

#endif	// _TRESCONE_DEVICECLASS_H

