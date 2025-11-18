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

#ifdef _WIN32
	#include <fcntl.h>

	#define WIN32_LEAN_AND_MEAN
	#include <windows.h>
#else
	#include <stdlib.h>
	#include <string.h>
	#include <sys/wait.h>
	#include <unistd.h>
#endif

#include <bifrost.h>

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

//+-------------------------------------------------------------------------------------------------------------+
//| Closes all open handles.                                                                                    |
//+--------------+----------------------------------------------------------------------------------------------+
//|  PARAMETERS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > StdInpPipe, StdOutPipe, StdErrPipe are arrays containing open handles.                                    |
//+--------------+----------------------------------------------------------------------------------------------+
//|  INVARIANTS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > StdInpPipe, StdOutPipe, StdErrPipe must either contain valid open handles or NULL.                        |
//+--------------+----------------------------------------------------------------------------------------------+
//| RETURN VALUE |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| This function has no return value and errors detected on CloseHandle() are ignored.                         |
//+-------------------------------------------------------------------------------------------------------------+
static void BifrostCloseAll__(HANDLE StdInpPipe[2], HANDLE StdOutPipe[2], HANDLE StdErrPipe[2]) {
	int TmpErrno = errno;

	for (int Index = 0; Index < 2; Index += 1) {
		if (StdInpPipe[Index] != NULL) {
			(void)CloseHandle(StdInpPipe[Index]);
		}

		if (StdOutPipe[Index] != NULL) {
			(void)CloseHandle(StdOutPipe[Index]);
		}

		if (StdErrPipe[Index] != NULL) {
			(void)CloseHandle(StdErrPipe[Index]);
		}
	}

	errno = TmpErrno;
}

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided Command as a child process, waits for it to finish and collects the results of its    |
//| standard output stream, standard error stream and exit code.                                                |
//|                                                                                                             |
//| Note that in the output structures, StdOut and StdErr, the StrBuf field is NUL terminated after reading     |
//| into it.                                                                                                    |
//+--------------+----------------------------------------------------------------------------------------------+
//|  PARAMETERS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > StdOut is the BifrostString structure to collect the standard output stream of the child process into.    |
//| > StdErr is the BifrostString structure to collect the standard error stream of the child process into.     |
//| > ExitCode is a pointer to the int to store the exit code of the child process.                             |
//| > Command is the program / argument to run / execute in the child process.                                  |
//| > InpStr is the command / argument to pass to the standard input of the child process.                      |
//+--------------+----------------------------------------------------------------------------------------------+
//|  INVARIANTS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > ExitCode, Command must be non-NULL pointers. Additionally, Command must be a non-empty string.            |
//+--------------+----------------------------------------------------------------------------------------------+
//| RETURN VALUE |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and on detected errors, errno is set accordingly and -1 is          |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostRunCommand(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, const char *Command, const char *InpStr) {
	if (Command == NULL || Command[0] == '\0') {
		errno = EINVAL;
		return -1;
	}

	HANDLE StdInpPipe[2] = { NULL, NULL };
	HANDLE StdOutPipe[2] = { NULL, NULL };
	HANDLE StdErrPipe[2] = { NULL, NULL };
	HANDLE ProcessHandle = NULL;
	*ExitCode = -1;

	SECURITY_ATTRIBUTES SecAttrib = {
		.nLength = sizeof(SECURITY_ATTRIBUTES),
		.bInheritHandle = TRUE,
	};

	if (InpStr != NULL && CreatePipe(&StdInpPipe[READ_END], &StdInpPipe[WRITE_END], &SecAttrib, 0) == 0) {
		errno = EIO;
		return -1;
	}

	if (StdOut != NULL && CreatePipe(&StdOutPipe[READ_END], &StdOutPipe[WRITE_END], &SecAttrib, 0) == 0) {
		errno = EIO;
		goto CloseOpenPipes;
	}

	if (StdErr != NULL && CreatePipe(&StdErrPipe[READ_END], &StdErrPipe[WRITE_END], &SecAttrib, 0) == 0) {
		errno = EIO;
		goto CloseOpenPipes;
	}

	STARTUPINFO StartInfo = {
		.cb = sizeof(STARTUPINFO),
		.dwFlags = STARTF_USESTDHANDLES,
		.hStdInput = StdInpPipe[READ_END],
		.hStdError = StdErrPipe[WRITE_END],
		.hStdOutput = StdOutPipe[WRITE_END],
	};

	PROCESS_INFORMATION ProcessInfo = { 0 };

	if (CreateProcess(NULL, (LPSTR)Command, NULL, NULL, TRUE, 0, NULL, NULL, &StartInfo, &ProcessInfo) == FALSE) {
		errno = ENOENT;
		goto CloseOpenPipes;
	}

	(void)CloseHandle(ProcessInfo.hThread);
	int FileNo = -1;

	ProcessHandle = ProcessInfo.hProcess;

	if (WaitForSingleObject(ProcessHandle, INFINITE) == WAIT_FAILED) {
		errno = ECHILD;
		goto CloseOpenPipes;
	}

	if (InpStr != NULL) {
		(void)CloseHandle(StdInpPipe[READ_END]);
		StdInpPipe[READ_END] = NULL;

		if ((FileNo = _open_osfhandle((intptr_t)StdInpPipe[WRITE_END], _O_WRONLY)) == -1) {
			goto CloseOpenPipes;
		}

		if (BifrostWriteAll(InpStr, strlen(InpStr), FileNo, 0) == -1) {
			int TmpErr = errno;

			(void)_close(FileNo);
			StdInpPipe[WRITE_END] = NULL;

			errno = TmpErr;
			goto CloseOpenPipes;
		}

		(void)_close(FileNo);
		StdInpPipe[WRITE_END] = NULL;
	}

	if (StdOut != NULL) {
		(void)CloseHandle(StdOutPipe[WRITE_END]);
		StdOutPipe[WRITE_END] = NULL;

		if ((FileNo = _open_osfhandle((intptr_t)StdOutPipe[READ_END], _O_RDONLY)) == -1) {
			goto CloseOpenPipes;
		}

		if (BifrostReadAll(&StdOut->StrBuf, &StdOut->StrLen, &StdOut->StrCap, FileNo, 0) == -1) {
			int TmpErr = errno;

			(void)_close(FileNo);
			StdOutPipe[READ_END] = NULL;

			errno = TmpErr;
			goto CloseOpenPipes;
		}

		StdOut->StrBuf[StdOut->StrLen] = '\0';

		(void)_close(FileNo);
		StdOutPipe[READ_END] = NULL;
	}

	if (StdErr != NULL) {
		(void)CloseHandle(StdErrPipe[WRITE_END]);
		StdErrPipe[WRITE_END] = NULL;

		if ((FileNo = _open_osfhandle((intptr_t)StdErrPipe[READ_END], _O_RDONLY)) == -1) {
			goto CloseOpenPipes;
		}

		if (BifrostReadAll(&StdErr->StrBuf, &StdErr->StrLen, &StdErr->StrCap, FileNo, 0) == -1) {
			int TmpErr = errno;

			(void)_close(FileNo);
			StdErrPipe[READ_END] = NULL;

			errno = TmpErr;
			goto CloseOpenPipes;
		}

		StdErr->StrBuf[StdErr->StrLen] = '\0';

		(void)_close(FileNo);
		StdErrPipe[READ_END] = NULL;
	}

	if (GetExitCodeProcess(ProcessHandle, (void *)ExitCode) == 0) {
		(void)CloseHandle(ProcessHandle);
		errno = ESRCH;
		return -1;
	}

	(void)CloseHandle(ProcessHandle);
	return 0;

CloseOpenPipes:
	{
		int TmpErrno = errno;

		if (ProcessHandle != NULL) {
			(void)CloseHandle(ProcessHandle);
		}

		errno = TmpErrno;
		BifrostCloseAll__(StdInpPipe, StdOutPipe, StdErrPipe);
		return -1;
	}
}

//+-------------------------------------------------------------------------------------------------------------+
//| ! _WIN32.                                                                                                   |
//+-------------------------------------------------------------------------------------------------------------+
#else

//+-------------------------------------------------------------------------------------------------------------+
//| Closes all open file descriptors using the specified file numbers.                                          |
//+--------------+----------------------------------------------------------------------------------------------+
//|  PARAMETERS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > StdInpPipe, StdOutPipe, StdErrPipe are arrays containing open file descriptors.                           |
//+--------------+----------------------------------------------------------------------------------------------+
//|  INVARIANTS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > StdInpPipe, StdOutPipe, StdErrPipe must either contain valid open file descriptors or -1.                 |
//+--------------+----------------------------------------------------------------------------------------------+
//| RETURN VALUE |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| This function has no return value and errors detected on close() are ignored.                               |
//+-------------------------------------------------------------------------------------------------------------+
static void BifrostCloseAll__(int StdInpPipe[2], int StdOutPipe[2], int StdErrPipe[2]) {
	int TmpErrno = errno;

	for (int Index = 0; Index < 2; Index += 1) {
		if (StdInpPipe[Index] != -1) {
			(void)close(StdInpPipe[Index]);
		}

		if (StdOutPipe[Index] != -1) {
			(void)close(StdOutPipe[Index]);
		}

		if (StdErrPipe[Index] != -1) {
			(void)close(StdErrPipe[Index]);
		}
	}

	errno = TmpErrno;
}

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided Command as a child process, waits for it to finish and collects the results of its    |
//| standard output stream, standard error stream and exit code.                                                |
//|                                                                                                             |
//| Note that in the output structures, StdOut and StdErr, the StrBuf field is NUL terminated after reading     |
//| into it.                                                                                                    |
//+--------------+----------------------------------------------------------------------------------------------+
//|  PARAMETERS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > StdOut is the BifrostString structure to collect the standard output stream of the child process into.    |
//| > StdErr is the BifrostString structure to collect the standard error stream of the child process into.     |
//| > ExitCode is a pointer to the int to store the exit code of the child process.                             |
//| > Command is the program / argument to run / execute in the child process.                                  |
//| > InpStr is the command / argument to pass to the standard input of the child process.                      |
//+--------------+----------------------------------------------------------------------------------------------+
//|  INVARIANTS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > ExitCode, Command must be non-NULL pointers. Additionally, Command must be a non-empty string.            |
//+--------------+----------------------------------------------------------------------------------------------+
//| RETURN VALUE |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and on detected errors, errno is set accordingly and -1 is          |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostRunCommand(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, const char *Command, const char *InpStr) {
	if (Command == NULL || Command[0] == '\0') {
		errno = EINVAL;
		return -1;
	}

	int StdInpPipe[2] = { -1, -1 };
	int StdOutPipe[2] = { -1, -1 };
	int StdErrPipe[2] = { -1, -1 };

	if ((InpStr != NULL && pipe(StdInpPipe) == -1) || (StdOut != NULL && pipe(StdOutPipe) == -1) || (StdErr != NULL && pipe(StdErrPipe) == -1)) {
		BifrostCloseAll__(StdInpPipe, StdOutPipe, StdErrPipe);
		return -1;
	}

	pid_t ChildPid = fork();

	if (ChildPid == -1) {
		BifrostCloseAll__(StdInpPipe, StdOutPipe, StdErrPipe);
		return -1;
	}
	else if (ChildPid == 0) {
		if (InpStr != NULL && dup2(StdInpPipe[READ_END], STDIN_FILENO) == -1) {
			BifrostCloseAll__(StdInpPipe, StdOutPipe, StdErrPipe);
			exit(errno);
		}

		if (StdOut != NULL && dup2(StdOutPipe[WRITE_END], STDOUT_FILENO) == -1) {
			BifrostCloseAll__(StdInpPipe, StdOutPipe, StdErrPipe);
			exit(errno);
		}

		if (StdErr != NULL && dup2(StdErrPipe[WRITE_END], STDERR_FILENO) == -1) {
			BifrostCloseAll__(StdInpPipe, StdOutPipe, StdErrPipe);
			exit(errno);
		}

		BifrostCloseAll__(StdInpPipe, StdOutPipe, StdErrPipe);

		if (execl("/bin/sh", "sh", "-c", Command, (char *)NULL) == -1) {
			exit(errno);
		}
	}
	else {
		if (InpStr != NULL) {
			(void)close(StdInpPipe[READ_END]);
			StdInpPipe[READ_END] = -1;

			if (BifrostWriteAll(InpStr, strlen(InpStr), StdInpPipe[WRITE_END], 0) == -1) {
				BifrostCloseAll__(StdInpPipe, StdOutPipe, StdErrPipe);
				return -1;
			}

			(void)close(StdInpPipe[WRITE_END]);
			StdInpPipe[WRITE_END] = -1;
		}

		if (StdOut != NULL) {
			(void)close(StdOutPipe[WRITE_END]);
			StdOutPipe[WRITE_END] = -1;

			if (BifrostReadAll(&StdOut->StrBuf, &StdOut->StrLen, &StdOut->StrCap, StdOutPipe[READ_END], 0) == -1) {
				BifrostCloseAll__(StdInpPipe, StdOutPipe, StdErrPipe);
				return -1;
			}

			StdOut->StrBuf[StdOut->StrLen] = '\0';

			(void)close(StdOutPipe[READ_END]);
			StdOutPipe[READ_END] = -1;
		}

		if (StdErr != NULL) {
			(void)close(StdErrPipe[WRITE_END]);
			StdErrPipe[WRITE_END] = -1;

			if (BifrostReadAll(&StdErr->StrBuf, &StdErr->StrLen, &StdErr->StrCap, StdErrPipe[READ_END], 0) == -1) {
				BifrostCloseAll__(StdInpPipe, StdOutPipe, StdErrPipe);
				return -1;
			}

			StdErr->StrBuf[StdErr->StrLen] = '\0';

			(void)close(StdErrPipe[READ_END]);
			StdErrPipe[READ_END] = -1;
		}

		if (waitpid(ChildPid, ExitCode, 0) == -1) {
			return -1;
		}

		*ExitCode = (WIFEXITED(*ExitCode) == 1) ? WEXITSTATUS(*ExitCode) : -1;
	}

	return 0;
}

//+-------------------------------------------------------------------------------------------------------------+
//| _WIN32.                                                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
#endif
