//=============================================================================
//
// file :        logging.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#pragma once

#include <tango/server/LogAdapter.h>

// Tango's native FATAL_STREAM..DEBUG_STREAM macros (tango/server/LogAdapter.h)
// are the canonical spelling inside Device methods and work here as-is. The
// five short forms below are Trescone sugar on top of them: same streams,
// with the enclosing function name prepended to the message.
#define DEBUG	DEBUG_STREAM << __PRETTY_FUNCTION__ << " "
#define INFO	INFO_STREAM  << __PRETTY_FUNCTION__ << " "
#define WARNING	WARN_STREAM  << __PRETTY_FUNCTION__ << " "
#define ERROR	ERROR_STREAM << __PRETTY_FUNCTION__ << " "
#define FATAL	FATAL_STREAM << __PRETTY_FUNCTION__ << " "
