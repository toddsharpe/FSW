/*
 * From STM32CubeIDE's generated syscalls.c. Copyright (c) 2022 STMicroelectronics. All rights reserved. This software
 * is licensed under terms that can be found in the LICENSE file in the root directory of this software component. If
 * no LICENSE file comes with this software, it is provided AS-IS.
 */

#include <sys/stat.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <signal.h>
#include <time.h>
#include <sys/time.h>
#include <sys/times.h>

extern "C"
{
	char *__env[1] = { 0 };

	char **environ = __env;

	void initialise_monitor_handles()
	{
	}

	int _getpid(void)
	{
		return 1;
	}

	int _kill(int, int)
	{
		errno = EINVAL;
		return -1;
	}

	void __attribute__((weak)) _exit (int status)
	{
		_kill(status, -1);
		while (1) {}
	}

	int _read(int, char*, int)
	{
		return 0;
	}

	int _close(int)
	{
		return -1;
	}

	int _fstat(int, struct stat *st)
	{
		st->st_mode = S_IFCHR;
		return 0;
	}

	int _isatty(int)
	{
		return 1;
	}

	int _lseek(int, int, int)
	{
		return 0;
	}

	int _open(char*, int, ...)
	{
		return -1;
	}

	int _wait(int*)
	{
		errno = ECHILD;
		return -1;
	}

	int _unlink(char*)
	{
		errno = ENOENT;
		return -1;
	}

	int _times(struct tms*)
	{
		return -1;
	}

	int _stat(char*, struct stat *st)
	{
		st->st_mode = S_IFCHR;
		return 0;
	}

	int _link(char*, char*)
	{
		errno = EMLINK;
		return -1;
	}

	int _fork(void)
	{
		errno = EAGAIN;
		return -1;
	}

	int _execve(char*, char**, char**)
	{
		errno = ENOMEM;
		return -1;
	}
}
