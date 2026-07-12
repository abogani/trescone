// Slice 4c instrumented device: records each init()/deinit() call to the file
// named by $DEINIT_LOG, so a client/runner can verify deinit is anchored to
// both teardown sites (DevRestart via delete_device, shutdown via dtor) and
// runs exactly once per successful init.
#pragma once

#include <trescone/device.h>

using namespace Trescone;

class DeinitDev : public Device
{
	public:
		DeinitDev(Tango::DeviceClass *cl, const char *s) : Device(cl, s) {}
		~DeinitDev(void) override { record("dtor"); }
		void init(void) override { record("init"); }
		void deinit(void) override { record("deinit"); }
		void is_init_allowed(void) override { record("is_init_allowed"); }

	private:
		void record(const char *what);
};
