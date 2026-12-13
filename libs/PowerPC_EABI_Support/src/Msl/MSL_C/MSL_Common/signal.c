#include "signal.h"
#include "abort_exit.h"
#include "stddef.h"

static __signal_func_ptr signal_funcs[6];

int raise(int sig)
{
	__signal_func_ptr func;

	if (sig < 1 || sig > 6) {
		return -1;
	}

	func = signal_funcs[sig - 1];

	if (func != (__signal_func_ptr)1) {
		signal_funcs[sig - 1] = NULL;
	}

	if (func == (__signal_func_ptr)1 || (func == NULL && sig == 1)) {
		return 0;
	}

	if (func == NULL) {
		exit(0);
	}

	func(sig);
	return 0;
}
