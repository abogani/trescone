//=============================================================================
//
// file :        logging.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_LOGGING_H
#define _TRESCONE_LOGGING_H

namespace Trescone {

#undef FATAL_STREAM
#define FATAL_STREAM \
  if (LOG_PTR->is_fatal_enabled()) \
    LOG_PTR->fatal_stream() \
      << log4tango::LogInitiator::_begin_log

#undef ERROR_STREAM
#define ERROR_STREAM \
  if (LOG_PTR->is_error_enabled()) \
    LOG_PTR->error_stream() \
      << log4tango::LogInitiator::_begin_log

#undef WARN_STREAM
#define WARN_STREAM \
  if (LOG_PTR->is_warn_enabled()) \
    LOG_PTR->warn_stream() \
      << log4tango::LogInitiator::_begin_log

#undef INFO_STREAM
#define INFO_STREAM \
  if (LOG_PTR->is_info_enabled()) \
    LOG_PTR->info_stream() \
      << log4tango::LogInitiator::_begin_log
 
#undef DEBUG_STREAM
#define DEBUG_STREAM \
  if (LOG_PTR->is_debug_enabled()) \
    LOG_PTR->debug_stream() \
      << log4tango::LogInitiator::_begin_log

#define DEBUG	DEBUG_STREAM << __PRETTY_FUNCTION__ << " "
#define INFO	INFO_STREAM << __PRETTY_FUNCTION__ << " "
#define WARNING	WARN_STREAM << __PRETTY_FUNCTION__ << " "
#define ERROR	ERROR_STREAM << __PRETTY_FUNCTION__ << " "
#define FATAL	FATAL_STREAM << __PRETTY_FUNCTION__ << " "

} // namespace Trescone

#endif // _TRESCONE_LOGGING_H
