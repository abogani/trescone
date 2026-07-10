//=============================================================================
//
// file :        acl.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/acl.h"

#include <openssl/sha.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>

namespace Trescone {

Acl::Acl(Device *_trdev, const string &password, const time_t &password_duration)
	: trdev(_trdev)
{
	pw_encoded = password;
	pw_duration = password_duration;
	lock();
}

string Acl::get_status(void)
{
	string ret;

	if (check_authorized())
		ret = " (Unlocked)";
	else
		ret = " (Locked)";

	return ret;
}

bool Acl::check_password(const string &pw_provided)
{
	//	SHA256_DIGEST_LENGTH == 32 bytes
	unsigned char hash_provided[SHA256_DIGEST_LENGTH];
	char hash_provided_hex[SHA256_DIGEST_LENGTH * 2 + 1];
	char *pass_provided = (char *)malloc(pw_provided.size()+1);
	strncpy(pass_provided, pw_provided.c_str(), pw_provided.size() + 1);
	
	SHA256_CTX context_provided;

	SHA256_Init(&context_provided);
	SHA256_Update(&context_provided, (const unsigned char *)pass_provided, strlen(pass_provided));
	SHA256_Final(hash_provided, &context_provided);

	free(pass_provided);

	for (int n = 0; n < SHA256_DIGEST_LENGTH; n++)
		sprintf(&hash_provided_hex[n*2], "%02x", hash_provided[n]);

	string password_provided = hash_provided_hex;

	if (pw_encoded.substr(2,64) == password_provided)
		return true;

	return false;
}

bool Acl::check_authorized(void)
{
	if (pw_encoded.empty())
		return true; /* Password mechanism disabled */

	if (pw_started != 0) {
		if (pw_duration == 0)
			return true; /* Password never expires */
		if (pw_started >= (time(NULL) - pw_duration))
			return true; /* Password is still valid */
		else {
			pw_started = 0; /* Password expired */
			return false;
		}
	}
	return false;
}

void Acl::lock(void)
{
	pw_started = 0;
}

bool Acl::unlock(const string &provided_password)
{
	if (! check_password(provided_password))
		return false;

	pw_started = time(NULL);
	return true;
}

} // namespace Trescone
