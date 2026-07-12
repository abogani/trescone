//=============================================================================
//
// file :        real_main.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#pragma once

#include <tango/tango.h>
#include "trescone/deviceclass.h"

#include <vector>

namespace Trescone {

namespace detail {
void setup(int, char *[]);
int loop(const std::vector<Tango::DeviceClass*>&);
} // namespace detail

// The whole author-side main: one device class per template argument.
//
//   int main(int argc, char *argv[]) { return Trescone::run<PowerSupply>(argc, argv); }
//
// Multi-class servers list every class: run<PowerSupply, Magnet>(argc, argv).
template<class... Cs> int run(int argc, char *argv[])
{
	static_assert(sizeof...(Cs) > 0, "Trescone::run needs at least one device class");

	detail::setup(argc, argv);
	std::vector<Tango::DeviceClass*> devclass_list{ new DeviceClass<Cs>()... };
	return detail::loop(devclass_list);
}

} // namespace Trescone
