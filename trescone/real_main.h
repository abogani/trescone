//=============================================================================
//
// file :        real_main.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_REAL_MAIN_H
#define _TRESCONE_REAL_MAIN_H

#include "trescone/deviceclass.h"

namespace Trescone {

void setup(int,char *[]);
int loop(vector<DeviceClass<void>*>&);

} // namespace Trescone

#endif	// _TRESCONE_REAL_MAIN_H

