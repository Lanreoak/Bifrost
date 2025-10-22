//+-------------------------------------------------------------------------------------------------------------+
//| Copyright (C) 2025 Kolade Ayomide                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
//| This file is part of libbifrost: <https://codeberg.org/lanre/bifrost/>.                                     |
//+-------------------------------------------------------------------------------------------------------------+
//| This program is free software: you can redistribute it and / or modify it under the terms of the GNU        |
//| General Public License as published by the Free Software Foundation, either version 3 of the License,       |
//| or (at your option) any later version.                                                                      |
//|                                                                                                             |
//| This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even      |
//| the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public     |
//| License for more details.                                                                                   |
//|                                                                                                             |
//| You should have received a copy of the GNU General Public License along with this program. If not, see      |
//| <https://www.gnu.org/licenses/>.                                                                            |
//+-------------------------------------------------------------------------------------------------------------+

//+-------------------------------------------------------------------------------------------------------------+
//| The read end of the pipe.                                                                                   |
//+-------------------------------------------------------------------------------------------------------------+
#define READ_END 0

//+-------------------------------------------------------------------------------------------------------------+
//| The write end of the pipe.                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
#define WRITE_END 1

//+-------------------------------------------------------------------------------------------------------------+
//| Handles Windows support.                                                                                    |
//+-------------------------------------------------------------------------------------------------------------+
#ifdef _WIN32

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "bifrost.h"

//+-------------------------------------------------------------------------------------------------------------+
//| Closes all open handles.                                                                                    |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * stdin__pipe, stdout_pipe, stderr_pipe are arrays containing open handles.                                 |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * stdin__pipe, stdout_pipe, stderr_pipe must either contain valid open handles or NULL.                     |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function has no return value and errors detected on CloseHandle() are ignored.                         |
//+-------------------------------------------------------------------------------------------------------------+
static void bifrost_closeall_(HANDLE stdin__pipe[2], HANDLE stdout_pipe[2], HANDLE stderr_pipe[2]) {
	int tmperrno = errno;

	for (int index = 0; index < 2; index += 1) {
		if (stdin__pipe[index] != NULL) {
			(void)CloseHandle(stdin__pipe[index]);
		}

		if (stdout_pipe[index] != NULL) {
			(void)CloseHandle(stdout_pipe[index]);
		}

		if (stderr_pipe[index] != NULL) {
			(void)CloseHandle(stderr_pipe[index]);
		}
	}

	errno = tmperrno;
}

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided command as a child process, waits for it to finish and collects the results of its    |
//| standard output stream, standard error stream and exitcode.                                                 |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * outstr is the structure to collect the standard output stream of the child process into.                  |
//| * errstr is the structure to collect the standard error stream of the child process into.                   |
//| * exitcode is the pointer to store the exit code of the child process.                                      |
//| * command is the program / argument to run / execute in the child process.                                  |
//| * input is the command / argument to pass to the standard input of the child process.                       |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * outstr, errstr must be valid pointers. Additionally, either or both must be non-NULL.                     |
//| * exitcode, command must be non-NULL pointers. Additionally, command must be a non-empty string.            |
//| * input must be a valid string pointer.                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function will return 0 on success. On detected errors, errno is set accordingly and -1 is returned.    |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_runcommand(struct bifrost_string *outstr, struct bifrost_string *errstr, int *exitcode, const char *command, const char *input) {
	HANDLE stdin__pipe[2] = { NULL, NULL };
	HANDLE stdout_pipe[2] = { NULL, NULL };
	HANDLE stderr_pipe[2] = { NULL, NULL };

	*exitcode = -1;

	SECURITY_ATTRIBUTES securityattrib = {
		.nLength = sizeof(SECURITY_ATTRIBUTES),
		.bInheritHandle = TRUE,
	};

	if (input != NULL && CreatePipe(&stdin__pipe[READ_END], &stdin__pipe[WRITE_END], &securityattrib, 0) == 0) {
		errno = EIO;
		return -1;
	}

	if (outstr != NULL && CreatePipe(&stdout_pipe[READ_END], &stdout_pipe[WRITE_END], &securityattrib, 0) == 0) {
		errno = EIO;
		bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
		return -1;
	}

	if (errstr != NULL && CreatePipe(&stderr_pipe[READ_END], &stderr_pipe[WRITE_END], &securityattrib, 0) == 0) {
		errno = EIO;
		bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
		return -1;
	}

	STARTUPINFO startinfo = {
		.cb = sizeof(STARTUPINFO),
		.dwFlags = STARTF_USESTDHANDLES,
		.hStdInput = stdin__pipe[READ_END],
		.hStdError = stderr_pipe[WRITE_END],
		.hStdOutput = stdout_pipe[WRITE_END],
	};

	PROCESS_INFORMATION processinfo = { 0 };

	if (CreateProcess(NULL, (LPSTR)command, NULL, NULL, TRUE, 0, NULL, NULL, &startinfo, &processinfo) == FALSE) {
		errno = ENOENT;
		bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
		return -1;
	}

	(void)CloseHandle(processinfo.hThread);
	int fileno = -1;

	if (WaitForSingleObject(processinfo.hProcess, INFINITE) == WAIT_FAILED) {
		(void)CloseHandle(processinfo.hProcess);
		errno = ECHILD;
		bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
		return -1;
	}

	if (input != NULL) {
		(void)CloseHandle(stdin__pipe[READ_END]); stdin__pipe[READ_END] = NULL;

		if ((fileno = _open_osfhandle((intptr_t)stdin__pipe[WRITE_END], _O_WRONLY)) == -1) {
			(void)CloseHandle(processinfo.hProcess);
			bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
			return -1;
		}

		if (bifrost_writeall(input, strlen(input), fileno) == -1) {
			int tmperr = errno;
			(void)_close(fileno); stdin__pipe[WRITE_END] = NULL;

			(void)CloseHandle(processinfo.hProcess);
			errno = tmperr;
			bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
			return -1;
		}

		(void)_close(fileno); stdin__pipe[WRITE_END] = NULL;
	}

	if (outstr != NULL) {
		(void)CloseHandle(stdout_pipe[WRITE_END]); stdout_pipe[WRITE_END] = NULL;

		if ((fileno = _open_osfhandle((intptr_t)stdout_pipe[READ_END], _O_RDONLY)) == -1) {
			(void)CloseHandle(processinfo.hProcess);
			bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
			return -1;
		}

		if (bifrost_readall(&outstr->strbuf, &outstr->strlen, &outstr->strcap, fileno, 0) == -1) {
			int tmperr = errno;
			(void)_close(fileno); stdout_pipe[READ_END] = NULL;

			(void)CloseHandle(processinfo.hProcess);
			errno = tmperr;
			bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
			return -1;
		}

		outstr->strbuf[outstr->strlen] = '\0';
		(void)_close(fileno); stdout_pipe[READ_END] = NULL;
	}

	if (errstr != NULL) {
		(void)CloseHandle(stderr_pipe[WRITE_END]); stderr_pipe[WRITE_END] = NULL;

		if ((fileno = _open_osfhandle((intptr_t)stderr_pipe[READ_END], _O_RDONLY)) == -1) {
			(void)CloseHandle(processinfo.hProcess);
			bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
			return -1;
		}

		if (bifrost_readall(&errstr->strbuf, &errstr->strlen, &errstr->strcap, fileno, 0) == -1) {
			int tmperr = errno;
			(void)_close(fileno); stderr_pipe[READ_END] = NULL;

			(void)CloseHandle(processinfo.hProcess);
			errno = tmperr;
			bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
			return -1;
		}

		errstr->strbuf[errstr->strlen] = '\0';
		(void)_close(fileno); stderr_pipe[READ_END] = NULL;
	}

	if (GetExitCodeProcess(processinfo.hProcess, (void *)exitcode) == 0) {
		(void)CloseHandle(processinfo.hProcess);
		errno = ESRCH;
		return -1;
	}

	(void)CloseHandle(processinfo.hProcess);
	return 0;
}

//+-------------------------------------------------------------------------------------------------------------+
//| _WIN32.                                                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
#else

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "bifrost.h"

//+-------------------------------------------------------------------------------------------------------------+
//| Closes all open file descriptors using the specified file numbers.                                          |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * stdin__pipe, stdout_pipe, stderr_pipe are arrays containing open file descriptors.                        |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * stdin__pipe, stdout_pipe, stderr_pipe must either contain valid open file descriptors or -1.              |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function has no return value and errors detected on close() are ignored.                               |
//+-------------------------------------------------------------------------------------------------------------+
static void bifrost_closeall_(int stdin__pipe[2], int stdout_pipe[2], int stderr_pipe[2]) {
	int tmperrno = errno;

	for (int index = 0; index < 2; index += 1) {
		if (stdin__pipe[index] != -1) {
			(void)close(stdin__pipe[index]);
		}

		if (stdout_pipe[index] != -1) {
			(void)close(stdout_pipe[index]);
		}

		if (stderr_pipe[index] != -1) {
			(void)close(stderr_pipe[index]);
		}
	}

	errno = tmperrno;
}

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided command as a child process, waits for it to finish and collects the results of its    |
//| standard output stream, standard error stream and exitcode.                                                 |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * outstr is the structure to collect the standard output stream of the child process into.                  |
//| * errstr is the structure to collect the standard error stream of the child process into.                   |
//| * exitcode is the pointer to store the exit code of the child process.                                      |
//| * command is the program / argument to run / execute in the child process.                                  |
//| * input is the command / argument to pass to the standard input of the child process.                       |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * outstr, errstr must be valid pointers. Additionally, either or both must be non-NULL.                     |
//| * exitcode, command must be non-NULL pointers. Additionally, command must be a non-empty string.            |
//| * input must be a valid string pointer.                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function will return 0 on success. On detected errors, errno is set accordingly and -1 is returned.    |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_runcommand(struct bifrost_string *outstr, struct bifrost_string *errstr, int *exitcode, const char *command, const char *input) {
	int stdin__pipe[2] = { -1, -1 };
	int stdout_pipe[2] = { -1, -1 };
	int stderr_pipe[2] = { -1, -1 };

	if ((input != NULL && pipe(stdin__pipe) == -1) || (outstr != NULL && pipe(stdout_pipe) == -1) || (errstr != NULL && pipe(stderr_pipe) == -1)) {
		bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
		return -1;
	}

	pid_t childpid = fork();

	if (childpid == -1) {
		bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
		return -1;
	}
	else if (childpid == 0) {
		if (input != NULL && dup2(stdin__pipe[READ_END], STDIN_FILENO) == -1) {
			bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
			exit(errno);
		}

		if (outstr != NULL && dup2(stdout_pipe[WRITE_END], STDOUT_FILENO) == -1) {
			bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
			exit(errno);
		}

		if (errstr != NULL && dup2(stderr_pipe[WRITE_END], STDERR_FILENO) == -1) {
			bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
			exit(errno);
		}

		bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);

		if (execl("/bin/sh", "sh", "-c", command, (char *)NULL) == -1) {
			exit(errno);
		}
	}
	else {
		if (input != NULL) {
			(void)close(stdin__pipe[READ_END]); stdin__pipe[READ_END] = -1;

			if (bifrost_writeall(input, strlen(input), stdin__pipe[WRITE_END]) == -1) {
				bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
				return -1;
			}

			(void)close(stdin__pipe[WRITE_END]); stdin__pipe[WRITE_END] = -1;
		}

		if (outstr != NULL) {
			(void)close(stdout_pipe[WRITE_END]); stdout_pipe[WRITE_END] = -1;

			if (bifrost_readall(&outstr->strbuf, &outstr->strlen, &outstr->strcap, stdout_pipe[READ_END], 0) == -1) {
				bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
				return -1;
			}

			outstr->strbuf[outstr->strlen] = '\0';
			(void)close(stdout_pipe[READ_END]); stdout_pipe[READ_END] = -1;
		}

		if (errstr != NULL) {
			(void)close(stderr_pipe[WRITE_END]); stderr_pipe[WRITE_END] = -1;

			if (bifrost_readall(&errstr->strbuf, &errstr->strlen, &errstr->strcap, stderr_pipe[READ_END], 0) == -1) {
				bifrost_closeall_(stdin__pipe, stdout_pipe, stderr_pipe);
				return -1;
			}

			errstr->strbuf[errstr->strlen] = '\0';
			(void)close(stderr_pipe[READ_END]); stderr_pipe[READ_END] = -1;
		}

		if (waitpid(childpid, exitcode, 0) == -1) {
			return -1;
		}

		*exitcode = (WIFEXITED(*exitcode) == 1) ? WEXITSTATUS(*exitcode) : -1;
	}

	return 0;
}

//+-------------------------------------------------------------------------------------------------------------+
//| _WIN32.                                                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
#endif
