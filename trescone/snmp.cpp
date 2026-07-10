//=============================================================================
//
// file :        snmp.cpp
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#include "trescone/snmp.h"
#include <net-snmp/net-snmp-config.h>
#include <net-snmp/net-snmp-includes.h>

namespace Trescone {

#define LOG_PTR Tango::DeviceImpl::get_logger()

void Snmp::deinit(void)
{
	DEBUG << "entering...";
	close();
}

void Snmp::init(void)
{
	DEBUG << "entering...";

	get_property("version", version);
	get_property("timeout", timeout);

	if (version == 2) {
		get_property("hostname", hostname);
		get_property("community", community);
	} else { // version == 3
		get_property("hostname", hostname);
		get_property("username", username);
		get_property("password", password);
		get_property("passphrase", passphrase);
	}

	open();
}

Snmp::Snmp(DeviceClass<void> *cl, const char *s) : Device(cl,s), connected(false)
{
	handle = NULL;
	timeout = 0;
	version = 0;
	session = calloc(1, sizeof(netsnmp_session));
	pdu = NULL;
	init_snmp("Device Server");
	snmp_sess_init((netsnmp_session*)session);
}

void Snmp::_open(void)
{
	SOCK_STARTUP;

	handle = snmp_sess_open((netsnmp_session*)session);
	if (!handle) {
		_close();
		throw_exception("Session fail!");
	}

	try {
		_ping();
	}
	catch (Tango::DevFailed &e) {
		DEBUG << e.errors[0].desc;
		throw_exception("Connection fail!");
	}

	connected = true;
	set_on();
}

void Snmp::_ping(void)
{
	string get_oid("SNMPv2-MIB::sysDescr.0");
	stringstream reply;
	string msg;
	netsnmp_pdu *response;
	oid anOID[MAX_OID_LEN];
	size_t anOID_len = MAX_OID_LEN;

	if (!snmp_parse_oid(get_oid.c_str(), anOID, &anOID_len)) {
		_close();
		throw_exception("Parse error executing " + get_oid);
	}

	pdu = snmp_pdu_create(SNMP_MSG_GET);
	read_objid(get_oid.c_str(), anOID, &anOID_len);
	snmp_add_null_var((netsnmp_pdu*)pdu, anOID, anOID_len);

	if (snmp_sess_synch_response(handle, (netsnmp_pdu*)pdu, &response) == STAT_SUCCESS) {
		if (response->errstat == SNMP_ERR_NOERROR) {
			reply << extract(response);
			DEBUG << "executing: " << get_oid << " with reply: " << reply.str();
			snmp_free_pdu(response);
			return;
		} else
			msg += "PDU Error: " + string(snmp_errstring(response->errstat));
	} else
		msg += "Connection failed!";

	snmp_free_pdu(response);
	_close();
	throw_exception(msg);
}

void Snmp::open(void)
{
	if (connected)
		throw_exception("It is already opened");

	try {
		if (version == 2)
			_open_v2();
		else // version == 3)
			_open_v3();

		_open();
	}
	catch (Tango::DevFailed &e) {
		set_comm_fault();
		throw;
	}
}

void Snmp::check_and_reopen(void)
{
	if (! connected) {
		open();
	}
}

void Snmp::_open_v3(void)
{
	((netsnmp_session*)session)->peername = strdup(hostname.c_str());
	((netsnmp_session*)session)->version = SNMP_VERSION_3;
	((netsnmp_session*)session)->timeout = timeout * 180;
	((netsnmp_session*)session)->securityName = strdup(username.c_str());
	((netsnmp_session*)session)->securityNameLen = username.size();
	((netsnmp_session*)session)->securityLevel = SNMP_SEC_LEVEL_AUTHNOPRIV;
	((netsnmp_session*)session)->securityAuthProto = usmHMACMD5AuthProtocol;
	((netsnmp_session*)session)->securityAuthProtoLen = sizeof(usmHMACMD5AuthProtocol)/sizeof(oid);
	((netsnmp_session*)session)->securityAuthKeyLen = USM_AUTH_KU_LEN;

	if (generate_Ku(((netsnmp_session*)session)->securityAuthProto, ((netsnmp_session*)session)->securityAuthProtoLen,
				(u_char *)passphrase.c_str(), passphrase.size(), ((netsnmp_session*)session)->securityAuthKey,
				&((netsnmp_session*)session)->securityAuthKeyLen) != SNMPERR_SUCCESS) {
		set_comm_fault();
		throw_exception("Error generating Ku from authentication pass phrase!");
	}
}

void Snmp::_open_v2(void)
{
	((netsnmp_session*)session)->peername =  strdup(hostname.c_str());
	((netsnmp_session*)session)->version = SNMP_VERSION_2c;
	((netsnmp_session*)session)->timeout = timeout * 180;
	((netsnmp_session*)session)->community = (u_char*)strdup(community.c_str());
	((netsnmp_session*)session)->community_len = community.size() ;
}

string Snmp::extract(void *voidresp)
{
//	for(vars = response->variables; vars; vars = vars->next_variable) {
//	}

	netsnmp_pdu *response = (netsnmp_pdu *)voidresp;
	netsnmp_variable_list *vars = response->variables;
	string oid;
	size_t value_len = 1;
	size_t out_len = 0;

	// Retrieve data
	unsigned char *value = (unsigned char*)malloc(value_len);
	sprint_realloc_value(&value, &value_len, &out_len, 1,
			vars->name, vars->name_length, vars);
	string data((char*)value);
	free(value);

	// Extract data
	data.erase(0, data.find(' ') + 1);
	data.erase(remove(data.begin(), data.end(), '"'), data.end());

	return data;
}

void Snmp::_get(const string &type_oid, unsigned int idx, stringstream &reply)
{
	stringstream get_oid;
	get_oid << type_oid << idx;
	_get(get_oid.str(), reply);
}

void Snmp::_get(const string &get_oid, stringstream &reply)
{
	string msg;
	netsnmp_pdu *response;
	oid anOID[MAX_OID_LEN];
	size_t anOID_len = MAX_OID_LEN;

	if (connected) {
		if (!snmp_parse_oid(get_oid.c_str(), anOID, &anOID_len)) {
			_close();
			set_comm_fault();
			throw_exception("Error executing a GET request on " + get_oid);
		}

		pdu = snmp_pdu_create(SNMP_MSG_GET);
		read_objid(get_oid.c_str(), anOID, &anOID_len);
		snmp_add_null_var((netsnmp_pdu*)pdu, anOID, anOID_len);

		if (snmp_sess_synch_response(handle, (netsnmp_pdu*)pdu, &response) == STAT_SUCCESS) {
				if (response->errstat == SNMP_ERR_NOERROR) {
					reply.str(extract(response));
					snmp_free_pdu(response);
					DEBUG << "executing: " << get_oid << " with reply: " << reply.str();
					return;
				} else
					msg = "PDU Error: " + string(snmp_errstring(response->errstat));
		} else
			msg = "Connection failed!";

		snmp_free_pdu(response);
		_close();
		set_comm_fault();
		throw_exception(msg);
	} else {
		set_comm_fault();
		throw_exception("Connection closed!");
	}
}

void Snmp::get(const string &type_oid, string& ret)
{
	stringstream reply;
	_get(type_oid, reply);
	ret = reply.str();
}

void Snmp::get(const string &type_oid, unsigned int idx, string &ret)
{
	stringstream reply;
	_get(type_oid, idx, reply);
	ret = reply.str();
}

void Snmp::_set(const string &type_oid, unsigned int idx, const string &value)
{
	stringstream set_oid, val;
	set_oid << type_oid << idx;
	val << value;
	_set(set_oid.str(), val);
}

void Snmp::_set(const string &set_oid, const stringstream &value)
{
	bool status = false;
	netsnmp_pdu *response;
	stringstream reply;
	oid anOID[MAX_OID_LEN];
	size_t anOID_len = MAX_OID_LEN;

	if (connected) {
		long errstat = 0;
		if (!snmp_parse_oid(set_oid.c_str(), anOID, &anOID_len)) {
			_close();
			set_comm_fault();
			throw_exception("Error executing a SET request on " + set_oid);
		}

		pdu = snmp_pdu_create(SNMP_MSG_SET);
		read_objid(set_oid.c_str(), anOID, &anOID_len);

		if (int ret = snmp_add_var((netsnmp_pdu*)pdu, anOID, anOID_len, '=', value.str().c_str()) != 0)
			ERROR << "snmp_add_var() error: " << ret; // snmp_api_errstring(pippo)

		if (snmp_sess_synch_response(handle, (netsnmp_pdu*)pdu, &response) == STAT_SUCCESS &&
				response->errstat == SNMP_ERR_NOERROR) {
			reply << extract(response);
			status = true;
		}

		// Check if reply is the value requested

		if (response) {
			errstat = response->errstat;
			snmp_free_pdu(response);
		}

		if (!status) {
			string msg(snmp_errstring(errstat));
			_close();
			set_comm_fault();
			throw_exception("Error in PDU due: " + msg);
		}
		DEBUG << "executing: " << set_oid << " with reply: " << reply.str();
	} else {
		set_comm_fault();
		throw_exception("Connection closed!");
	}
}

void Snmp::_close(void)
{
	if (connected) {
		connected = false;
		snmp_sess_close(handle);
		SOCK_CLEANUP;
		handle = NULL;

		switch (((netsnmp_session*)session)->version) {
			case SNMP_VERSION_2c:
				free(((netsnmp_session*)session)->peername);
				free(((netsnmp_session*)session)->community);
				break;
			case SNMP_VERSION_3:
				free(((netsnmp_session*)session)->peername);
				free(((netsnmp_session*)session)->securityName);
				break;
		}
	}
}

void Snmp::close(void)
{
	DEBUG << "entering...";

	_close();
}

Snmp::~Snmp()
{
	free(((netsnmp_session*)session));
}

} // namespace Trescone
