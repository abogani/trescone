//=============================================================================
//
// file :        attribute.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#pragma once

#include <tango/tango.h>
#include <tango/server/Attr.h>
#include <tango/server/SpectrumAttr.h>
#include <tango/common/tango_type_traits.h>

#include <algorithm>
#include <string>
#include <type_traits>

namespace Trescone {

using Tango::AttrWriteType;
using Tango::DispLevel;

// The member types an attribute can bind to: the traditional Tango scalar
// vocabulary, plus std::string for DEV_STRING. The Tango type code comes from
// tango_type_traits, so the mapping cannot drift from the framework's own.
template<class T>
inline constexpr bool is_attribute_type =
	std::is_same_v<T, Tango::DevBoolean> || std::is_same_v<T, Tango::DevUChar>   ||
	std::is_same_v<T, Tango::DevShort>   || std::is_same_v<T, Tango::DevUShort>  ||
	std::is_same_v<T, Tango::DevLong>    || std::is_same_v<T, Tango::DevULong>   ||
	std::is_same_v<T, Tango::DevLong64>  || std::is_same_v<T, Tango::DevULong64> ||
	std::is_same_v<T, Tango::DevFloat>   || std::is_same_v<T, Tango::DevDouble>  ||
	std::is_same_v<T, Tango::DevState>   || std::is_same_v<T, std::string>;

template<class T> constexpr long attribute_type_of()
{
	static_assert(is_attribute_type<T>,
		"Trescone: unsupported attribute member type. Declare the member with "
		"the Tango scalar vocabulary (Tango::DevBoolean, DevUChar, DevShort, "
		"DevUShort, DevLong, DevULong, DevLong64, DevULong64, DevFloat, "
		"DevDouble, DevState) or std::string. Plain integer spellings whose "
		"Tango width would depend on the platform (e.g. bare long) are "
		"rejected on purpose.");
	if constexpr (is_attribute_type<T>)
		return static_cast<long>(Tango::tango_type_traits<T>::type_value());
	else
		return 0;
}

// Marshalling between the device backing member and the Tango attribute value.
// The member is the published truth and lives only under the device monitor;
// the reply owns a copy. Every read hands Tango a heap copy with release=true
// (for all types), so the member is never referenced outside the monitor and
// the collector thread can rewrite it concurrently with an in-flight reply.
// Cost: one allocation per attribute per read (F3: the kernel copies scalars
// and delete-frees the temporary; the library allocates the spectrum copy).
template<class T> inline void attr_read(Tango::Attribute &att, T &val, long)
{
	att.set_value(new T(val), 1, 0, true);
}

// std::string stages through a heap copy owned by Tango (release=true): the
// value must survive until the reply is marshalled, after this call returns.
inline void attr_read(Tango::Attribute &att, std::string &val, long)
{
	att.set_value(new Tango::DevString(Tango::string_dup(val.c_str())), 1, 0, true);
}

template<class T> inline void attr_write(Tango::WAttribute &att, T &val)
{
	att.get_write_value(val);
}

inline void attr_write(Tango::WAttribute &att, std::string &val)
{
	Tango::DevString written; // borrowed from the WAttribute, not freed here
	att.get_write_value(written);
	val = written;
}

// Scalar attribute bound to a device member by pointer-to-member.
template<class C, class T> class Attr : public Tango::Attr
{
	public:
		static constexpr long data_type = attribute_type_of<T>();
		static constexpr Tango::AttrDataFormat format = Tango::SCALAR;

		Attr(const char *name, AttrWriteType attr_type, T C::*_data_ptr, DispLevel level)
			: Tango::Attr(name, data_type, level, attr_type), data_ptr(_data_ptr) {}

		void read(Tango::DeviceImpl *dev, Tango::Attribute &att) override
		{
			attr_read(att, static_cast<C*>(dev)->*data_ptr, 1);
		}

		void write(Tango::DeviceImpl *dev, Tango::WAttribute &att) override
		{
			attr_write(att, static_cast<C*>(dev)->*data_ptr);
		}

	private:
		T C::*data_ptr;
};

// Spectrum attribute bound to a C-array device member.
template<class C, class T, size_t n> class Attr<C,T[n]> : public Tango::SpectrumAttr
{
	static_assert(!std::is_same_v<T, std::string>,
		"Trescone: std::string spectrum attributes are not supported");

	public:
		static constexpr long data_type = attribute_type_of<T>();
		static constexpr Tango::AttrDataFormat format = Tango::SPECTRUM;

		Attr(const char *name, AttrWriteType attr_type, T (C::*_data_ptr)[n], DispLevel level)
			: Tango::SpectrumAttr(name, data_type, attr_type, n, level), data_ptr(_data_ptr) {}

		void read(Tango::DeviceImpl *dev, Tango::Attribute &att) override
		{
			// Copy the member into a heap array Tango owns (release=true), same
			// idiom as the scalar path: the member stays monitor-private.
			T *copy = new T[n];
			std::copy_n(static_cast<C*>(dev)->*data_ptr, n, copy);
			att.set_value(copy, static_cast<long>(n), 0, true);
		}

		void write(Tango::DeviceImpl *dev, Tango::WAttribute &att) override
		{
			const T *written = nullptr;
			att.get_write_value(written);
			const long len = std::min(static_cast<long>(n), att.get_w_dim_x());
			std::copy(written, written + len, static_cast<C*>(dev)->*data_ptr);
		}

	private:
		T (C::*data_ptr)[n];
};

} // namespace Trescone
