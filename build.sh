#!/bin/sh
export PKG_CONFIG_PATH=/usr/local/tango-8.1.2.c/lib/pkgconfig/:/usr/local/omniorb-4.1.6/lib/pkgconfig/ LC_ALL=C
./autogen.sh
./configure --prefix=/runtime
make clean
make -j$(getconf _NPROCESSORS_ONLN)
