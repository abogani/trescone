//=============================================================================
//
// file :        device.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/device.h"

namespace Trescone {

#define LOG_PTR Tango::DeviceImpl::get_logger()

Device::Device(DeviceClass<void> *cl, const char *s) : Bridge(cl, s)
{
#ifdef HAS_UNIQUE_PTR
	ext_3.reset(new Device_3ImplExt2(this));
#else
	delete ext_3;
	ext_3 = new Device_3ImplExt2(this);
#endif

	stringstream ss;
	ss << DEVICESTATE_T_SIZE - 1;
	ds = add_attribute("DeviceState", READ_WRITE, &Device::devicestate, &Device::always_allowed, "", "0", ss.str().c_str());
	ds->set_memorized("0");
}

Device::~Device(void)
{
	map<string, _Data*>::iterator it;
	for (it = attribute.begin(); it != attribute.end(); ++it) {
		delete (it->second)->attr;
		delete (it->second);
	}
}

void Device::is_default_allowed(Tango::AttReqType type)
{
	DEBUG << "entering...";
	(void)type;

	if (comm_fault)
		throw_exception("Not allowed due communication failure");

	if (! is_initialized())
		throw_exception("Not allowed due failed initialization");

	if (get_state() == Tango::UNKNOWN)
		throw_exception("Not allowed due hardware never reached");
}

void Device::_get_property(const string &name, Tango::DbData &dev_prop)
{
	dev_prop.push_back(Tango::DbDatum(name));

	if (Tango::Util::instance()->_UseDb==true)
		get_db_device()->get_property(dev_prop);

	if (dev_prop[0].size() >= 2)
		ERROR << "get_property failed!";

	if (dev_prop[0].is_empty())
		throw_exception(string("Missing ") + name + string(" property!"));

	if (dev_prop[0].value_string[0].length() == 0)
		throw_exception(name + string(" property is empty!"));
}

void Device::_put_property(const string &name, stringstream &val)
{
	Tango::Database *rwdb = get_writeable_database();
	Tango::DbDatum dbdatum_put(name);
	Tango::DbData dbdata_put;

	string tmp = val.str();
	dbdatum_put << tmp;

	dbdata_put.push_back(dbdatum_put);
	rwdb->put_device_property(get_name(), dbdata_put);

	delete rwdb;
}

void Device::not_implemented_yet_impl(const char *pr_func)
{
	throw_exception_impl("Not implemented yet!", pr_func);
}

void Device::set_init(const string &mesg, const char *pr_func)
{
	set_impl(INIT, pr_func == NULL? __PRETTY_FUNCTION__ : pr_func, 0, mesg);
}

void Device::set_on(const string &mesg, const char *pr_func)
{
	set_impl(ON, pr_func == NULL? __PRETTY_FUNCTION__ : pr_func, 0, mesg);
}

void Device::set_fault(const string &mesg, const char *pr_func)
{
	set_impl(FAULT, pr_func == NULL? __PRETTY_FUNCTION__ : pr_func, 0, mesg);
}

void Device::set_off(const string &mesg, const char *pr_func)
{
	set_impl(OFF, pr_func == NULL? __PRETTY_FUNCTION__ : pr_func, 0, mesg);
}

void Device::set_moving(const string &mesg, const char *pr_func)
{
	set_impl(MOVING, pr_func == NULL? __PRETTY_FUNCTION__ : pr_func, 0, mesg);
}

void Device::set_standby(const string &mesg, const char *pr_func)
{
	set_impl(STANDBY, pr_func == NULL? __PRETTY_FUNCTION__ : pr_func, 0, mesg);
}

void Device::set_comm_fault(const string &mesg, const char *pr_func)
{
	set_impl(FAULT, pr_func == NULL? __PRETTY_FUNCTION__ : pr_func, 1, mesg);
}

void Device::set_alarm(const string &mesg, const char *pr_func)
{
	set_impl(ALARM, pr_func == NULL? __PRETTY_FUNCTION__ : pr_func, 0, mesg);
}

void Device::set_open(const string &mesg, const char *pr_func)
{
	set_impl(OPEN, pr_func == NULL? __PRETTY_FUNCTION__ : pr_func, 0, mesg);
}

void Device::set_close(const string &mesg, const char *pr_func)
{
	set_impl(CLOSE, pr_func == NULL? __PRETTY_FUNCTION__ : pr_func, 0, mesg);
}

/*void Device::get_all_requests(vector<string> &all_reqs)
{
	_get_all_requests(all_reqs);
}*/

void Device::push_event(Tango::EventData *ev)
{
	DEBUG << "entering...";
	string attr_name;
	stringstream attr_value;

	if (ev->err) {
		string errmsg;
		for (unsigned int i=0; i<ev->errors.length(); i++)
			errmsg += string(ev->errors[i].reason) + ": " + string(ev->errors[i].desc) + "\n";
		set_comm_fault(errmsg);
		return;
	}

	string tmp;
	attr_value >> tmp;
	attr_value.str(tmp);

	new_event(attr_name, attr_value);
}

void Device::is_attr_hardware_allowed(const string &name, Tango::AttReqType ty)
{
	_Data *d = attribute[name];
	d->is_allowed(ty);
}

Tango::Attr* Device::get_attr(const char *name, AttrWriteType wtype, long dtype, AttrDataFormat format)
{
	(void)wtype; (void)dtype; (void)format;
	Tango::MultiClassAttribute *mca = get_device_class()->get_class_attr();
	vector<Tango::Attr*>::iterator it;
	for (it=mca->get_attr_list().begin(); it!=mca->get_attr_list().end(); ++it) {
		if ((*it)->get_name() == string(name)) {
			if ((*it)->get_writable() != wtype ||
					(*it)->get_type() != dtype ||
					(*it)->get_format() != format) {
				ERROR << "Two attribute with same name \"" << name
					<< "\" but different signature! " << endl;
			}
			return (*it);
		}
	}
	return NULL;
}

Tango::Attribute* Device::get_attribute(const char *name, AttrWriteType t)
{
	Tango::MultiAttribute *ma = get_device_attr();

	if (t == READ)
		return &(ma->get_attr_by_name(name));
	else
		return &(ma->get_w_attr_by_name(name));
}

void Device::_add_attribute(Tango::Attr *attr_ptr, const char *unit, const char *min_value,
		const char *max_value, const char *format, const char *description)
{
	Tango::UserDefaultAttrProp prop;
	prop.set_standard_unit("1.0");
	if (unit) {
		prop.set_unit(unit);
		prop.set_display_unit(unit);
	}
	if (min_value)
		prop.set_min_value(min_value);
	if (max_value)
		prop.set_max_value(max_value);
	if (format)
		prop.set_format(format);
	if (description)
		prop.set_description(description);
	attr_ptr->set_default_properties(prop);
	Tango::DeviceImpl::add_attribute(attr_ptr);
}

Tango::Command* Device::get_command(const string &name, DeviceClass<void> *tdc)
{
	vector<Tango::Command*>::iterator it;
	for(it = tdc->command_list.begin(); it != tdc->command_list.end(); ++it) {
		if ((*it)->get_name() == name) {
			return (*it);
		}
	}
	return NULL;
}

void Device::_add_command(Tango::Command *new_cmd)
{
	Tango::Command *ptr;
	DeviceClass<void> *tdc = dynamic_cast<DeviceClass<void>*>(Tango::DeviceImpl::get_device_class());

	if ((ptr = get_command(new_cmd->get_name(), tdc)) == NULL)
		tdc->command_list.push_back(new_cmd);
}

Device* Device::bind_fail(const string &devicename)
{
	string mesg = "Device \"" + devicename + "\" isn't in this instance";
	throw_exception(mesg);
	return NULL;
}

Device* Device::local_bind(const string &devicename)
{
	Tango::DeviceImpl* dl = Tango::Util::instance()->get_device_by_name(devicename);

	if (dl) {
		for (unsigned int i=0; i<10; i++) {
			if (dl->get_exported_flag())
				return dynamic_cast<Device*>(dl);
			msleep(100);
		}
	}
	return bind_fail(devicename);
}

Device* Device::local_bind(const string &classname, const string &devicename)
{
	vector<Tango::DeviceImpl*>::iterator it;
	vector<Tango::DeviceImpl*> dl = Tango::Util::instance()->get_device_list_by_class(classname);
	for (it = dl.begin(); it != dl.end(); ++it) {
		if ((*it)->get_name() == devicename) {
			for (unsigned int i=0; i<10; i++) {
				if ((*it)->get_exported_flag())
					return dynamic_cast<Device*>((*it));
				msleep(100);
			}
		}
	}
	return bind_fail(devicename);
}

void Device::pre_init(void)
{
	Attribute *ptr;
	for (attr_cit = attribute.begin(); attr_cit != attribute.end(); ++attr_cit) {
		ptr = (*attr_cit).second->attr;
		if (ptr->is_memorized()) {
			vector<string> values;
			try {
				ptr->get_property("__value", values);
				ptr->mem_value.str(values[0]);
			}
			catch(...) {
				ptr->mem_value.clear();
				ptr->mem_value.str(ptr->default_mem_value);
			}
			if (ptr->get_name() == "DeviceState") {
				stringstream conv;
				unsigned short val;
				conv.str(ptr->mem_value.str());
				conv >> val;
				ptr->set_write_value(val);
				devicestate = val;
			}
		}
	}
}

void Device::pre_read_hardware(void)
{
	if (is_requested("DeviceState")) {}
}

void Device::post_write_hardware(set<string> &alist)
{
	Attribute *ptr;
	set<string>::const_iterator cit;
	for (cit = alist.begin(); cit != alist.end(); ++cit) {
		attr_cit = attribute.find((*cit));
		ptr = (*attr_cit).second->attr;
		if (ptr->is_memorized()) {
			vector<string> vs;
			stringstream conv;
			switch(ptr->get_data_type()) {
				case Tango::DEV_SHORT:
					{ short val; ptr->get_write_value(val); conv << val << ends; }
				       break;
				case Tango::DEV_USHORT:
					{ unsigned short val; ptr->get_write_value(val); conv << val << ends; }
				       break;
				case Tango::DEV_LONG:
					{ long val; ptr->get_write_value(val); conv << val << ends; }
				       break;
				case Tango::DEV_ULONG:
					{ unsigned long val; ptr->get_write_value(val); conv << val << ends; }
				       break;
				case Tango::DEV_LONG64:
					{ long val; ptr->get_write_value(val); conv << val << ends; }
				       break;
				case Tango::DEV_ULONG64:
					{ unsigned long long val; ptr->get_write_value(val); conv << val << ends; }
				       break;
				case Tango::DEV_FLOAT:
					{ float val; ptr->get_write_value(val); conv << val << ends; }
				       break;
				case Tango::DEV_DOUBLE:
					{ double val; ptr->get_write_value(val); conv << val << ends; }
				       break;
				case Tango::DEV_STRING:
					{ char *cptr; ptr->get_write_value(cptr);
						string val(cptr);
						conv << val << ends; }
				       break;
				case Tango::DEV_BOOLEAN:
					{ bool val; ptr->get_write_value(val); conv << val << ends; }
				       break;
				case Tango::DEV_UCHAR:
					{ unsigned char val; ptr->get_write_value(val); conv << val << ends; }
				       break;
				case Tango::DEV_STATE:
					{ int val; ptr->get_write_value(val); conv << val << ends; }
				       break;
				case Tango::DEV_ENCODED:
				       ERROR << "Dev_encoded isn't supported!";
				       break;
			}
			vs.push_back(conv.str());
			ptr->put_property("__value", vs);
		}
	}
}

} // namespace Trescone

