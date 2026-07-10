AUTOMAKE_OPTIONS = subdir-objects
ACLOCAL_AMFLAGS = ${ACLOCAL_FLAGS}

lib_LTLIBRARIES = libtrescone-@TRESCONE_API_VERSION@.la

libtrescone_@TRESCONE_API_VERSION@_la_CPPFLAGS = -Wall -Wextra -pedantic \
	-Wno-long-long -Wno-non-virtual-dtor -D__OSVERSION__=2 -O2 \
	-D_REENTRANT -DOMNI_UNLOADABLE_STUBS \
	-I/runtime/include $(TANGO_CFLAGS) $(NETSNMP_CFLAGS)
libtrescone_@TRESCONE_API_VERSION@_la_LIBADD = $(NETSNMP_LIBS)

libtrescone_@TRESCONE_API_VERSION@_la_SOURCES = trescone/device.cpp \
	trescone/real_main.cpp trescone/bridge.cpp trescone/utils.cpp \
	trescone/interface.cpp trescone/socket.cpp trescone/serial.cpp \
	trescone/acl.cpp trescone/cycling.cpp trescone/snmp.cpp \
	trescone/thread.cpp trescone/timer.cpp trescone/ramping.cpp \
	trescone/modbusrtulight.cpp trescone/file.cpp

libtrescone_@TRESCONE_API_VERSION@_la_LDFLAGS = -version-info $(TRESCONE_SO_VERSION)

trescone_includedir = $(includedir)/trescone-$(TRESCONE_API_VERSION)
nobase_trescone_include_HEADERS = trescone/deviceclass.h trescone/device.h \
	trescone/real_main.h trescone/bridge.h trescone/attribute.h \
	trescone/command.h trescone/utils.h trescone/interface.h \
	trescone/socket.h trescone/serial.h trescone/bitset.h trescone/acl.h \
	trescone/cycling.h trescone/history.h trescone/snmp.h trescone/thread.h \
	trescone/timer.h trescone/logging.h trescone/ramping.h \
	trescone/modbusrtulight.h trescone/file.h

# trescone_libincludedir = $(libdir)/trescone-$(TRESCONE_API_VERSION)/include
# nodist_trescone_libinclude_HEADERS = tresconeconfig.h

pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = trescone-$(TRESCONE_API_VERSION).pc

exampledir = @docdir@/skel
dist_example_DATA = skel/Makefile skel/cvsignore skel/gitignore 

examplesrcdir = $(exampledir)/src
dist_examplesrc_DATA = skel/src/skel.h skel/src/skel.cpp skel/src/main.cpp

dist_noinst_SCRIPTS = autogen.sh
