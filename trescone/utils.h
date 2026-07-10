//=============================================================================
//
// file :        utils.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_UTILS_H
#define _TRESCONE_UTILS_H

#include "trescone/device.h" 
#include <endian.h>
#include <byteswap.h>

namespace Trescone {

enum dump_type {ASCII, HEX, BIN};

#define dump(x,y,z)		dump_impl(x,y,z, __PRETTY_FUNCTION__)

class Utils : public Tango::LogAdapter {
	public:
		Utils(Device *_trdev) : Tango::LogAdapter(_trdev), trdev(_trdev) {}
//		void split_from_corbaname(string &, string &, const string &);
		void dump_to_file(const string &, const unsigned char *, const unsigned int);
		void dump_impl(const enum dump_type, const void *, const unsigned int, const char *);
	private:
		Device *trdev;
};

/* Sometimes I need to use hto*, le* and be* function from recent endian.h
 * but an older version is available on installed PowerPC systems. So I use
 * byteswap.h and few preprocessor directives when necessary. */
#if __BYTE_ORDER == __BIG_ENDIAN

#ifndef htobe16
#  define htobe16(x) (x)
#endif
#ifndef htole16
#  define htole16(x) bswap_16 (x)
#endif
#ifndef be16toh
#  define be16toh(x) (x)
#endif
#ifndef le16toh
#  define le16toh(x) bswap_16 (x)
#endif

#ifndef htobe32
#  define htobe32(x) (x)
#endif
#ifndef htole32
#  define htole32(x) bswap_32 (x)
#endif
#ifndef be32toh
#  define be32toh(x) (x)
#endif
#ifndef le32toh
#  define le32toh(x) bswap_32 (x)
#endif

#ifndef htobe64
#  define htobe64(x) (x)
#endif
#ifndef htole64
#  define htole64(x) bswap_64 (x)
#endif
#ifndef be64toh
#  define be64toh(x) (x)
#endif
#ifndef le64toh
#  define le64toh(x) bswap_64 (x)
#endif

#endif

} // namespace Trescone

#endif // _TRESCONE_UTILS_H
