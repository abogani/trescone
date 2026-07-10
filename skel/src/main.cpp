//=============================================================================
//
// file :        main.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include <trescone/real_main.h>
#include <trescone/deviceclass.h>
#include "skel.h"

// Write cvs tag into the objet file
const char *TagName = "$Name:  $";

using namespace Trescone;

int main(int argc, char *argv[])
{
	setup(argc, argv);

	vector<DeviceClass<void>*> devclass_list;
	devclass_list.push_back(new DeviceClass<Skel>());

	return loop(devclass_list);
}
