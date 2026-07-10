//=============================================================================
//
// file :        attribute.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_ATTRIBUTE_H
#define _TRESCONE_ATTRIBUTE_H

#include <tango.h>
#include <attrdesc.h>

namespace Trescone {

using Tango::DevState;
using Tango::AttReqType;
using Tango::AttrWriteType;
using Tango::DispLevel;

class Attribute_common
{
	public:
		Attribute_common(long _data_type)
			: data_type(_data_type) {}
		long data_type;
		unsigned long dim_x;
};

template<class T> class Attribute_type;
template<class T> class Attribute_check;
template<class T> class Attribute_operations;
template<class C, class T> class Attr;
template<class T> class AttributeExt;

template<> class Attribute_type<float> : public Attribute_common {
  public:
    Attribute_type<float>() : Attribute_common(Tango::DEV_FLOAT) {}
};

template<> class Attribute_type<double> : public Attribute_common {
  public:
    Attribute_type<double>() : Attribute_common(Tango::DEV_DOUBLE) {}
};

template<> class Attribute_type<bool> : public Attribute_common {
  public:
    Attribute_type<bool>() : Attribute_common(Tango::DEV_BOOLEAN) {}
};

template<> class Attribute_type<unsigned char> : public Attribute_common {
  public:
    Attribute_type<unsigned char>() : Attribute_common(Tango::DEV_UCHAR) {}
};

template<> class Attribute_type<short> : public Attribute_common {
  public:
    Attribute_type<short>() : Attribute_common(Tango::DEV_SHORT) {}
};

template<> class Attribute_type<unsigned short> : public Attribute_common {
  public:
    Attribute_type<unsigned short>() : Attribute_common(Tango::DEV_USHORT) {}
};

template<> class Attribute_type<string> : public Attribute_common {
  public:
    Attribute_type<string>() : Attribute_common(Tango::DEV_STRING) {}
};

template<> class Attribute_type<unsigned int> : public Attribute_common {
  public:
    Attribute_type<unsigned int>() : Attribute_common(Tango::DEV_LONG) {}
};

template<> class Attribute_type<long> : public Attribute_common {
  public:
    Attribute_type<long>() : Attribute_common(Tango::DEV_LONG) {}
};

template<> class Attribute_type<unsigned long> : public Attribute_common {
  public:
    Attribute_type<unsigned long>() : Attribute_common(Tango::DEV_ULONG) {}
};

template<> class Attribute_type<long long> : public Attribute_common {
  public:
    Attribute_type<long long>() : Attribute_common(Tango::DEV_LONG64) {}
};

template<> class Attribute_type<unsigned long long> : public Attribute_common {
  public:
    Attribute_type<unsigned long long>() : Attribute_common(Tango::DEV_ULONG64) {}
};

template<> class Attribute_type<int> : public Attribute_common {
  public:
    Attribute_type<int>() : Attribute_common(Tango::DEV_STATE) {}
};

template<> class Attribute_check<bool> : public Attribute_type<bool> {
  public:
    inline int check_range(const bool *val, const bool *min, const bool *max) {
      (void)val; (void)min; (void)max; return 0;
    }
};

template<> class Attribute_check<string> : public Attribute_type<string> {
  public:
    inline int check_range(const string *val, const string *min, const string *max) {
      (void)val; (void)min; (void)max; return 0;
    }
};

template<> class Attribute_check<int> : public Attribute_type<int> {
  public: inline int check_range(const int *val, const int *min, const int *max) {
    (void)val; (void)min; (void)max; return 0;
  }
};

template<class T> class Attribute_check : public Attribute_type<T> {
	public:
		inline int check_range(const T *val, const T *min, const T *max) {
			if (min && *val < *min)
				return -1;
			if (max && *val > *max)
				return 1;
			return 0;
		}
};

template<> class Attribute_operations<string> : public Attribute_check<string>
{
	public:
		Attribute_operations<string>() : dstr_r(NULL), dstr_w(NULL) {}
		~Attribute_operations<string>() { check_and_free(); }
		inline void read(Tango::Attribute &att, string *val) {
			size_t s;
			s = val->size();
			check_and_free();
			dstr_r = CORBA::string_alloc(s);
			strncpy(dstr_r, val->c_str(), s+1);
			att.set_value(&dstr_r, Attribute_common::dim_x);
		}
		inline void write(Tango::WAttribute &att, string *val) {
			att.get_write_value(dstr_w);
			*val = dstr_w;
		}
		void check_and_free(void) {
			if (dstr_r != NULL) {
				CORBA::string_free(dstr_r);
				dstr_r = NULL;
			}
		}
		Tango::DevString dstr_r, dstr_w;
};

template<> class Attribute_operations<long> : public Attribute_check<long>
{
	public:
		inline void read(Tango::Attribute &att, long *val) {
// FIXME
//			if (*val < -2147483648 || *val > 2147483647)
//				return;
			dl_tmp = (Tango::DevLong)(*val);
			att.set_value(&dl_tmp,Attribute_common::dim_x);
		}
		inline void write(Tango::WAttribute &att, long *val) {
			att.get_write_value(dl_tmp);
			*val = (long)dl_tmp;
		}
		Tango::DevLong dl_tmp;
};

template<> class Attribute_operations<unsigned long> : public Attribute_check<unsigned long>
{
	public:
		inline void read(Tango::Attribute &att, unsigned long *val) {
			dul_tmp = (Tango::DevULong)(*val);
			att.set_value(&dul_tmp, Attribute_common::dim_x);
		}
		inline void write(Tango::WAttribute &att, unsigned long *val) {
			att.get_write_value(dul_tmp);
			*val = (unsigned long)dul_tmp;
		}
		Tango::DevULong dul_tmp;
};

template<> class Attribute_operations<long long> : public Attribute_check<long long>
{
	public:
		inline void read(Tango::Attribute &att, long long *val) {
// FIXME check range
			dl64_tmp = (Tango::DevLong64)(*val);
			att.set_value(&dl64_tmp,Attribute_common::dim_x);
		}
		inline void write(Tango::WAttribute &att, long long *val) {
			att.get_write_value(dl64_tmp);
			*val = (long long)dl64_tmp;
		}
		Tango::DevLong64 dl64_tmp;
};

template<> class Attribute_operations<unsigned long long> : public Attribute_check<unsigned long long>
{
	public:
		inline void read(Tango::Attribute &att, unsigned long long *val) {
			dul64_tmp = (Tango::DevULong64)(*val);
			att.set_value(&dul64_tmp, Attribute_common::dim_x);
		}
		inline void write(Tango::WAttribute &att, unsigned long long *val) {
			att.get_write_value(dul64_tmp);
			*val = (unsigned long long)dul64_tmp;
		}
		Tango::DevULong64 dul64_tmp;
};

template<> class Attribute_operations<int> : public Attribute_check<int>
{
	public:
		inline void read(Tango::Attribute &att, int *val) {
			st = (Tango::DevState)(*val);
			att.set_value(&st, Attribute_common::dim_x);
		}
		inline void write(Tango::WAttribute &att, int *val) {
			att.get_write_value(st);
			*val = (int)st;
		}
		Tango::DevState st;
};

template<class T> class Attribute_operations : public Attribute_check<T>
{
	public:
		inline void read(Tango::Attribute &att, T *val) { att.set_value(val,this->Attribute_common::dim_x); }
		inline void write(Tango::WAttribute &att, T *val) { att.get_write_value(*val); }
};

template<class C, class T> class Attr: public Attribute_operations<T>, public Tango::Attr
{
	public:
		Attr<C,T>(const char *name, enum AttrWriteType attr_type, T C::*_data_ptr, DispLevel level)
			: Tango::Attr(name, this->Attribute_common::data_type, level, attr_type, AssocWritNotSpec),
			data_ptr(_data_ptr) { this->Attribute_common::dim_x = 1; }

		void read(Tango::DeviceImpl *dev, Tango::Attribute &att) {
			Attribute_operations<T>::read(att, &(((C*)dev)->*data_ptr));
		}

		void write(Tango::DeviceImpl *dev, Tango::WAttribute &att) {
			Attribute_operations<T>::write(att, &(((C*)dev)->*data_ptr));
			AttributeExt<T> *attr_ext = ((AttributeExt<T>*)((C*)dev)->attribute[att.get_name()]->attr);
			int c = Attribute_check<T>::check_range(&(((C*)dev)->*data_ptr), attr_ext->min, attr_ext->max);
			if (c != 0) {
				string mesg = "Set value for attribute " + name;
				mesg += c < 0 ? " below the minimum" : " above the maximum";
				mesg +=	" authorized";
				((C*)dev)->throw_exception(mesg);
			}
		}

	private:
		T C::*data_ptr;
};

template<class C, class T, size_t n> class Attr<C,T[n]>: public Attribute_operations<T>, public Tango::SpectrumAttr
{
	public:
		Attr<C,T[n]>(const char *name, enum AttrWriteType attr_type, T (C::*_data_ptr)[n], DispLevel level)
			: Tango::SpectrumAttr(name, this->Attribute_common::data_type, attr_type, n, level),
			data_ptr(_data_ptr) { this->Attribute_common::dim_x = n; }

		void read(Tango::DeviceImpl *dev, Tango::Attribute &att) {
			Attribute_operations<T>::read(att, &((((C*)dev)->*data_ptr)[0]));
		}

		void write(Tango::DeviceImpl *dev, Tango::WAttribute &att) {
			Attribute_operations<T>::write(att, &((((C*)dev)->*data_ptr)[0]));
			AttributeExt<T> *attr_ext = ((AttributeExt<T>*)((C*)dev)->attribute[att.get_name()]->attr);
			for (size_t i=0; i<n; i++) {
				int c = Attribute_check<T>::check_range(&((((C*)dev)->*data_ptr)[0]), attr_ext->min, attr_ext->max);
				if (c != 0) {
					string mesg = "Set value for attribute " + name;
					mesg += c < 0 ? " below the minimum" : " above the maximum";
					mesg +=	" authorized";
					((C*)dev)->throw_exception(mesg);
				}
			}
		}

	private:
		T (C::*data_ptr)[n];
};

class Attribute
{
	public:
		Attribute(Tango::DeviceImpl *_dev, Tango::Attribute *_ta)
			: dev(_dev), ta(_ta), mem(false) {
			ta->get_properties_3(conf);
		}
		virtual ~Attribute() {}

		string &get_name() { return ta->get_name(); }

		long get_data_type() { return ta->get_data_type(); }

		void set_unit(const char *_unit) { conf.unit = _unit; conf.display_unit = _unit; write(); }
		void set_min_value(const char *_min_value) { conf.min_value = _min_value; write(); }
		void set_max_value(const char *_max_value) { conf.max_value = _max_value; write(); }
		void set_format(const char *_format) { conf.format = _format; write(); }
		void set_description(const char *_description) { conf.description = _description; write(); }

		virtual void set_min(const char*) {}
		virtual void set_max(const char*) {}

		bool is_memorized(void) {
			return mem;
		}

		void set_memorized(const string def = "") {
			mem = true;
			default_mem_value = def;
		}

		template<class T> void get_memorized_value(T &_val) {
			mem_value >> _val;
		}

		void get_memorized_value(string &_val) {
			_val = mem_value.str();
		}

		template<class T> void set_read_value(T _val) {
			ta->set_value(&_val);
		}

//		template<class T> void get_read_value(T &_val) {
//			switch(ta->get_data_type()) {
//				case Tango::DEV_SHORT: _val = ta->get_short_value(); break;
//				case Tango::DEV_USHORT: _val = ta->get_ushort_value(); break;
//				case Tango::DEV_LONG: _val = ta->get_long_value(); break;
//				case Tango::DEV_ULONG: _val = ta->get_ulong_value(); break;
//				case Tango::DEV_LONG64: _val = ta->get_long64_value(); break;
//				case Tango::DEV_ULONG64: _val = ta->get_ulong64_value(); break;
//				case Tango::DEV_FLOAT: _val = ta->get_float_value(); break;
//				case Tango::DEV_DOUBLE:
//					cout << "Pippo!" << endl;
//					Tango::DevVarDoubleArray *ptr = ta->get_double_value();
//					cout << ptr->length() << endl; <- This SIGSEGV!!!
//					break;
//				case Tango::DEV_STRING: _val = ta->get_string_value(); break;
//				case Tango::DEV_BOOLEAN: _val = ta->get_boolean_value(); break;
//				case Tango::DEV_UCHAR: _val = ta->get_uchar_value(); break;
//				case Tango::DEV_STATE: _val = ta->get_state_value(); break;
//				case Tango::DEV_ENCODED: _val = ta->get_encoded_value(); break;
//			}
//		}

		void set_write_value(int _val) {
			((Tango::WAttribute*)ta)->set_write_value((Tango::DevState)_val);
		}
    
    void set_write_value(unsigned int _val) {
			((Tango::WAttribute*)ta)->set_write_value((Tango::DevLong)_val);
		}

		void set_write_value(unsigned long _val) {
			((Tango::WAttribute*)ta)->set_write_value((Tango::DevULong)_val);
		}

		void set_write_value(long _val) {
			((Tango::WAttribute*)ta)->set_write_value((Tango::DevLong)_val);
		}

		void set_write_value(unsigned long long _val) {
			((Tango::WAttribute*)ta)->set_write_value((Tango::DevULong64)_val);
		}

		void set_write_value(long long _val) {
			((Tango::WAttribute*)ta)->set_write_value((Tango::DevLong64)_val);
		}

		template<class T> void set_write_value(T _val) {
			((Tango::WAttribute*)ta)->set_write_value(_val);
		}

		void get_write_value(int &_val) {
			((Tango::WAttribute*)ta)->get_write_value((Tango::DevState&)_val);
		}
    
    void get_write_value(unsigned int &_val) {
			((Tango::WAttribute*)ta)->get_write_value((Tango::DevLong&)_val);
		}

		void get_write_value(unsigned long &_val) {
			((Tango::WAttribute*)ta)->get_write_value((Tango::DevULong&)_val);
		}

		void get_write_value(long &_val) {
			((Tango::WAttribute*)ta)->get_write_value((Tango::DevLong&)_val);
		}

		void get_write_value(unsigned long long &_val) {
			((Tango::WAttribute*)ta)->get_write_value((Tango::DevULong64&)_val);
		}

		void get_write_value(long long &_val) {
			((Tango::WAttribute*)ta)->get_write_value((Tango::DevLong64&)_val);
		}

		template<class T> void get_write_value(T &_val) {
			((Tango::WAttribute*)ta)->get_write_value(_val);
		}

/*		long get_polling_period(void) {
			string name_l = name_attr;
			transform(name_l.begin(), name_l.end(), name_l.begin(), ::tolower);
			return trdev->get_attribute_polling_period(name_l);
			return 0;
		}*/

		bool is_polled(void) {
			return ta->is_polled();
		}

		void put_property(const string &prop_name, vector<string> &values) {
			Tango::DbData db_data_set;

			Tango::DbDatum db_attr(ta->get_name());
			db_attr << (short)1;
			db_data_set.push_back(db_attr);

			Tango::DbDatum db_attr_prop(prop_name);
			db_attr_prop << values;
			db_data_set.push_back(db_attr_prop);

			dev->get_db_device()->put_attribute_property(db_data_set);
		}

		void get_property(const string &prop_name, vector<string> &values) {
			Tango::DbData db_data_set;
			Tango::DbDatum db_attr(ta->get_name());
			db_attr << (short)1;
			db_data_set.push_back(db_attr);
			dev->get_db_device()->get_attribute_property(db_data_set);

			unsigned short nprop;
			db_data_set[0] >> nprop;

			for (unsigned short i=1; i<nprop+1; ++i) {
				if (prop_name == db_data_set[i].name) {
					bool is_empty = true;
					for (unsigned int j=0; j<db_data_set[i].value_string.size(); ++j) {
						if (db_data_set[i].value_string[j].length() != 0)
							is_empty = false;
					}
					if (is_empty) {
#undef throw_exception
						Tango::Except::throw_exception("Error",
							prop_name + string(" property is empty!"),
							__func__);
#define throw_exception(x) throw_exception_impl(x,__PRETTY_FUNCTION__)
					}
					values = db_data_set[i].value_string;
					return;
				}
			}
#undef throw_exception
			Tango::Except::throw_exception("Error",
				string("Missing ") + prop_name + string(" property!"),
				__func__);
#define throw_exception(x) throw_exception_impl(x,__PRETTY_FUNCTION__)
		}

	protected:
		Tango::AttributeConfig_3 conf;

	private:
		Tango::DeviceImpl *dev;
		Tango::Attribute *ta;

		friend class Device;

		void write(void) { ta->set_properties(conf, dev); }

		stringstream mem_value;
		string default_mem_value;
		bool mem;
};

template<class T> class AttributeExt : public Attribute
{
	public:
		AttributeExt<T>(Tango::DeviceImpl *_dev, Tango::Attribute *_ta) :
			Attribute(_dev, _ta) { min = max = NULL; }
		~AttributeExt<T>() {
			if (min)
				delete min;
			if (max)
				delete max;
		}

		void set_min(const char *_min) {
			if (! min)
				min = new T();

			stringstream conv;
			conv << _min << endl;
			conv >> *min;
		}
		void set_max(const char *_max) {
			if (! max)
				max = new T();

			stringstream conv;
			conv << _max << endl;
			conv >> *max;
		}

		T *min;
		T *max;
};
template<class T, size_t n> class AttributeExt<T[n]> : public AttributeExt<T> { public:
	AttributeExt<T[n]>(Tango::DeviceImpl *_dev, Tango::Attribute *_ta) : AttributeExt<T>(_dev, _ta) {}};


} // namespace Trescone

#endif // _TRESCONE_ATTRIBUTE_H

