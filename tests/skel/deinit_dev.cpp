#include "deinit_dev.h"

#include <trescone/real_main.h>

#include <cstdlib>
#include <fstream>

void DeinitDev::record(const char *what)
{
	const char *path = std::getenv("DEINIT_LOG");
	if (path) {
		std::ofstream f(path, std::ios::app);
		f << what << "\n";
	}
}

int main(int argc, char *argv[])
{
	return Trescone::run<DeinitDev>(argc, argv);
}
