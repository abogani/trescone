//=============================================================================
//
// file :        utils.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/utils.h"
#include <iomanip>

namespace Trescone {

#define LOG_PTR Tango::LogAdapter::get_logger()

/*
void Utils::split_from_corbaname(string& device, string& attribute, const string& corbaname)
{
	string token;
	stringstream ss(corbaname);
	int i = 0;
	while ( getline(ss, token, '/') ) {
		if (i > 2)
			attribute = token;
		else if (i > 1) {
			device += token;
		} else {
			device += token + '/';
		}
		i++;
	}
}
*/

void Utils::dump_to_file(const string& filename, const unsigned char *data, const unsigned int len)
{
	ofstream myfile;
	myfile.open(filename.c_str());
	for (unsigned int i=0; i<len; i++)
		myfile << data[i];
	myfile.close();
}

void Utils::dump_impl(const enum dump_type dt, const void *databuff, const unsigned int datalen, const char *pr_func)
{
	stringstream msg;

	msg << "Buffer length: ";
	msg << datalen;

	switch (dt) {
		case HEX:
			msg << " Contents (hexadecimal): ";
			for (unsigned int i=0; i<datalen; ++i)
				msg << setw(2) << setfill('0') << hex << (int)(((unsigned char*)databuff)[i]);
			break;
		case ASCII:
			msg << " Contents (ascii): ";
			for (unsigned int i=0; i<datalen; ++i)
				msg << ((char*)databuff)[i];
			break;
		case BIN:
			msg << " Contents (binary): ";
			for (unsigned int i=0; i<datalen; ++i) {
				for (int j=7; j>=0; --j)
					msg << (int)((((unsigned char*)databuff)[i] >> j) & 0x01);
			}
			break;
	}

	DEBUG_STREAM << pr_func << " " << msg.str();
}

} // namespace Trescone
