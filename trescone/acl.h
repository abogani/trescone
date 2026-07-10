//=============================================================================
//
// file :        acl.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_ACL_H
#define _TRESCONE_ACL_H

#include "trescone/device.h"

namespace Trescone {

class Acl {
	public :
		Acl(Device*, const string&, const time_t&);
		string get_status(void);
		bool check_authorized(void);
		void lock(void);
		bool unlock(const string&);
	private:
		string pw_encoded;
		time_t pw_duration;
		time_t pw_started;
		bool check_password(const string&);
		Device *trdev;
};

} // namespace Trescone

#endif // _TRESCONE_ACL_H
