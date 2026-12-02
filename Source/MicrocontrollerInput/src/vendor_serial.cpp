#include "../vendor/serial/src/serial.cc"

#if defined(_WIN32)
	#include "../vendor/serial/src/impl/list_ports/list_ports_win.cc"
	#include "../vendor/serial/src/impl/win.cc"
	#pragma comment(lib, "setupapi.lib")
#elif defined(__APPLE__)
	#include "../vendor/serial/src/impl/list_ports/list_ports_osx.cc"
	#include "../vendor/serial/src/impl/unix.cc"
#else
	#include "../vendor/serial/src/impl/list_ports/list_ports_linux.cc"
	#include "../vendor/serial/src/impl/unix.cc"
#endif
