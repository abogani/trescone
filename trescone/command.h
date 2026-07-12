//=============================================================================
//
// file :        command.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#pragma once

#include <tango/tango.h>
#include <tango/server/Command.h>
#include <tango/common/tango_type_traits.h>

#include <type_traits>

namespace Trescone {

// The bare Tango type a command argument maps to, once reference, cv- and
// pointer- qualifiers (the latter used for array in/out parameters) are
// stripped. tango_type_traits is specialised on these bare types.
template<class T>
using command_bare = std::remove_pointer_t<std::remove_cv_t<std::remove_reference_t<T>>>;

template<class T>
inline constexpr Tango::CmdArgType command_type_of =
	Tango::tango_type_traits<command_bare<T>>::type_value();

// No input / no output is DEV_VOID; specialised because tango_type_traits has
// no void entry.
template<>
inline constexpr Tango::CmdArgType command_type_of<void> = Tango::DEV_VOID;

// Shared allow-gate for every Command arity: a null allow-function falls back
// to the device's default gate, otherwise the author's gate runs. Either
// denies by throwing; the bool return is Tango's always-true contract.
template<class C>
inline bool command_is_allowed(Tango::DeviceImpl *dev, void (C::*allow_fpt)(void))
{
	C *self = static_cast<C *>(dev);
	if (allow_fpt == nullptr)
		self->is_default_allowed(Tango::READ_REQ);
	else
		(self->*allow_fpt)();
	return true;
}

// The device-method pointer type for a given arity. A partial specialisation
// (not std::conditional) because O (C::*)(I&) must never be formed for I=void.
template<class O, class C, class I> struct command_exec { using type = O (C::*)(I &); };
template<class O, class C> struct command_exec<O, C, void> { using type = O (C::*)(void); };

// One Command covers every arity: I and/or O may be void, and if constexpr
// picks the matching marshalling at compile time. execute() extracts the
// input from the CORBA::Any, calls the device method, inserts the result
// back. The allow-function is always void(C::*)(void): it denies by throwing.
template<class O, class C, class I = void>
class Command : public Tango::Command
{
public:
	using exec_type = typename command_exec<O, C, I>::type;

	Command(const char *name, exec_type exec,
			void (C::*allow)(void) = nullptr,
			const char *idesc = "", const char *odesc = "")
		: Tango::Command(name, command_type_of<I>, command_type_of<O>,
				idesc, odesc, Tango::OPERATOR),
		  exec_fpt(exec), allow_fpt(allow) {}

	bool is_allowed(Tango::DeviceImpl *dev, const CORBA::Any &) override
	{
		return command_is_allowed(dev, allow_fpt);
	}

	CORBA::Any *execute(Tango::DeviceImpl *dev, const CORBA::Any &in_any) override
	{
		C *self = static_cast<C *>(dev);
		if constexpr (std::is_void_v<I>) {
			(void)in_any;
			if constexpr (std::is_void_v<O>) {
				(self->*exec_fpt)();
				return insert();
			} else {
				O out = (self->*exec_fpt)();
				return insert(out);
			}
		} else {
			I in;
			extract(in_any, in);
			if constexpr (std::is_void_v<O>) {
				(self->*exec_fpt)(in);
				return insert();
			} else {
				O out = (self->*exec_fpt)(in);
				return insert(out);
			}
		}
	}

private:
	exec_type exec_fpt;
	void (C::*allow_fpt)(void);
};

} // namespace Trescone
