prefix=@CMAKE_INSTALL_PREFIX@
exec_prefix=${prefix}
libdir=${prefix}/@CMAKE_INSTALL_LIBDIR@
includedir=${prefix}/@CMAKE_INSTALL_INCLUDEDIR@/trescone-1.0

Name: Trescone
Description: Template-based core for defining Tango device servers
Version: @PROJECT_VERSION@
Requires: tango
Cflags: -I${includedir}
Libs: -L${libdir} -ltrescone
