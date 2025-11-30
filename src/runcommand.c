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

#include <bifrost.h>

//+-------------------------------------------------------------------------------------------------------------+
//| The read end of the pipe.                                                                                   |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PIPE_RD_END 0

//+-------------------------------------------------------------------------------------------------------------+
//| The write end of the pipe.                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PIPE_WR_END 1

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided Command as a child process, waits for it to finish and collects the results of its    |
//| standard output stream, standard error stream and exit code.                                                |
//|                                                                                                             |
//| Note that in the output structures, StdOut and StdErr, the StrBuf field is NUL terminated after storing     |
//| data in it. i.e., Std{Out, Err}->StrBuf[Std{Out, Err}->StrLen] == '\0'.                                     |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * StdOut is a pointer to the BifrostString structure to collect the standard output stream of the child     |
//|   process into.                                                                                             |
//| * StdErr is a pointer to the BifrostString structure to collect the standard error stream of the child      |
//|   process into.                                                                                             |
//| * ExitCode is a pointer to the integer to store the exit code of the child process into.                    |
//| * Command is the (command line) program to run / execute in the child process.                              |
//| * InpStr is a NUL terminated string containing the arguments / commands to pass to the standard input of    |
//|   the child process.                                                                                        |
//| * InpStrLen is the number of bytes stored in the string refered to by InpStr. This value will be ignored    |
//|   if InpStr is NULL.                                                                                        |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * ExitCode, Command must be non-NULL pointers. Additionally, the provided Command must be a non-empty,      |
//|   NUL terminated string.                                                                                    |
//| * If InpStr is not NULL, it must refer to a non-empty, NUL terminated string and InpStrLen must be the      |
//|   exact length of that string, excluding the NUL terminator.                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and if an error is detected, errno is set accordingly and -1 is     |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
#ifdef _WIN32

#include <errno.h>
#include <fcntl.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int BifrostRunCommand(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, const char *Command, const char *InpStr, size_t InpStrLen) {
	HANDLE ProcessHandle = NULL;
	*ExitCode = -1;

	HANDLE StdInpPipe[2] = { NULL, NULL };
	HANDLE StdOutPipe[2] = { NULL, NULL };
	HANDLE StdErrPipe[2] = { NULL, NULL };

	SECURITY_ATTRIBUTES SecAttrib = { .nLength = sizeof(SECURITY_ATTRIBUTES), .bInheritHandle = TRUE };

	if (InpStr != NULL) {
		if (CreatePipe(&StdInpPipe[BIFROST_PIPE_RD_END], &StdInpPipe[BIFROST_PIPE_WR_END], &SecAttrib, 0) == 0) {
			errno = EIO;
			return -1;
		}

		if (SetHandleInformation(StdInpPipe[BIFROST_PIPE_WR_END], HANDLE_FLAG_INHERIT, 0) == 0) {
			errno = EAGAIN;
			goto ExitRunCommand;
		}
	}

	if (StdOut != NULL) {
		if (CreatePipe(&StdOutPipe[BIFROST_PIPE_RD_END], &StdOutPipe[BIFROST_PIPE_WR_END], &SecAttrib, 0) == 0) {
			errno = EIO;
			goto ExitRunCommand;
		}

		if (SetHandleInformation(StdOutPipe[BIFROST_PIPE_RD_END], HANDLE_FLAG_INHERIT, 0) == 0) {
			errno = EAGAIN;
			goto ExitRunCommand;
		}
	}

	if (StdErr != NULL) {
		if (CreatePipe(&StdErrPipe[BIFROST_PIPE_RD_END], &StdErrPipe[BIFROST_PIPE_WR_END], &SecAttrib, 0) == 0) {
			errno = EIO;
			goto ExitRunCommand;
		}

		if (SetHandleInformation(StdErrPipe[BIFROST_PIPE_RD_END], HANDLE_FLAG_INHERIT, 0) == 0) {
			errno = EAGAIN;
			goto ExitRunCommand;
		}
	}

	STARTUPINFO ProcessStartUpInfo = {
		.cb = sizeof(STARTUPINFO),
		.dwFlags = STARTF_USESTDHANDLES,
		.hStdInput = StdInpPipe[BIFROST_PIPE_RD_END],
		.hStdError = StdErrPipe[BIFROST_PIPE_WR_END],
		.hStdOutput = StdOutPipe[BIFROST_PIPE_WR_END],
	};

	PROCESS_INFORMATION ProcessInfo = { 0 };

	if (CreateProcess(NULL, (LPSTR)Command, NULL, NULL, TRUE, 0, NULL, NULL, &ProcessStartUpInfo, &ProcessInfo) == FALSE) {
		errno = ENOENT;
		goto ExitRunCommand;
	}

	(void)CloseHandle(ProcessInfo.hThread);
	int FileNo = -1;

	ProcessHandle = ProcessInfo.hProcess;

	if (InpStr != NULL) {
		(void)CloseHandle(StdInpPipe[BIFROST_PIPE_RD_END]); StdInpPipe[BIFROST_PIPE_RD_END] = NULL;

		if ((FileNo = _open_osfhandle((intptr_t)StdInpPipe[BIFROST_PIPE_WR_END], _O_WRONLY)) == -1) {
			goto ExitRunCommand;
		}

		if (BifrostWriteAll(InpStr, InpStrLen, FileNo, 0) == -1) {
			int TmpErrNo = errno;
			(void)_close(FileNo); StdInpPipe[BIFROST_PIPE_WR_END] = NULL;
			errno = TmpErrNo;
			goto ExitRunCommand;
		}

		(void)_close(FileNo); StdInpPipe[BIFROST_PIPE_WR_END] = NULL;
	}

	if (StdOut != NULL) {
		(void)CloseHandle(StdOutPipe[BIFROST_PIPE_WR_END]); StdOutPipe[BIFROST_PIPE_WR_END] = NULL;

		if ((FileNo = _open_osfhandle((intptr_t)StdOutPipe[BIFROST_PIPE_RD_END], _O_RDONLY)) == -1) {
			goto ExitRunCommand;
		}

		if (BifrostReadAll(&StdOut->StrBuf, &StdOut->StrLen, &StdOut->StrCap, FileNo, 0) == -1) {
			int TmpErrNo = errno;
			(void)_close(FileNo); StdOutPipe[BIFROST_PIPE_RD_END] = NULL;
			errno = TmpErrNo;
			goto ExitRunCommand;
		}

		StdOut->StrBuf[StdOut->StrLen] = '\0';
		(void)_close(FileNo); StdOutPipe[BIFROST_PIPE_RD_END] = NULL;
	}

	if (StdErr != NULL) {
		(void)CloseHandle(StdErrPipe[BIFROST_PIPE_WR_END]); StdErrPipe[BIFROST_PIPE_WR_END] = NULL;

		if ((FileNo = _open_osfhandle((intptr_t)StdErrPipe[BIFROST_PIPE_RD_END], _O_RDONLY)) == -1) {
			goto ExitRunCommand;
		}

		if (BifrostReadAll(&StdErr->StrBuf, &StdErr->StrLen, &StdErr->StrCap, FileNo, 0) == -1) {
			int TmpErrNo = errno;
			(void)_close(FileNo); StdErrPipe[BIFROST_PIPE_RD_END] = NULL;
			errno = TmpErrNo;
			goto ExitRunCommand;
		}

		StdErr->StrBuf[StdErr->StrLen] = '\0';
		(void)_close(FileNo); StdErrPipe[BIFROST_PIPE_RD_END] = NULL;
	}

	if (WaitForSingleObject(ProcessHandle, INFINITE) == WAIT_FAILED) {
		errno = ECHILD;
		goto ExitRunCommand;
	}

	if (GetExitCodeProcess(ProcessHandle, (void *)ExitCode) == 0) {
		errno = ESRCH;
		goto ExitRunCommand;
	}

	(void)CloseHandle(ProcessHandle);
	return 0;

	ExitRunCommand: {
		int TmpErrNo = errno;

		if (ProcessHandle != NULL) {
			(void)CloseHandle(ProcessHandle);
		}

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

		errno = TmpErrNo;
		return -1;
	};
}

//+-------------------------------------------------------------------------------------------------------------+
//| #ifndef _WIN32.                                                                                             |
//+-------------------------------------------------------------------------------------------------------------+
#else

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int BifrostRunCommand(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, const char *Command, const char *InpStr, size_t InpStrLen) {
	int StdInpPipe[2] = { -1, -1 };
	int StdOutPipe[2] = { -1, -1 };
	int StdErrPipe[2] = { -1, -1 };

	if ((InpStr != NULL && pipe(StdInpPipe) == -1) || (StdOut != NULL && pipe(StdOutPipe) == -1) || (StdErr != NULL && pipe(StdErrPipe) == -1)) {
		goto ExitRunCommand;
	}

	pid_t ChildPid = fork();

	if (ChildPid == -1) {
		goto ExitRunCommand;
	}
	else if (ChildPid == 0) {
		if (InpStr != NULL) {
			if (dup2(StdInpPipe[BIFROST_PIPE_RD_END], STDIN_FILENO) == -1) {
				exit(errno);
			}

			(void)close(StdInpPipe[BIFROST_PIPE_RD_END]);
			(void)close(StdInpPipe[BIFROST_PIPE_WR_END]);
		}

		if (StdOut != NULL) {
			if (dup2(StdOutPipe[BIFROST_PIPE_WR_END], STDOUT_FILENO) == -1) {
				exit(errno);
			}

			(void)close(StdOutPipe[BIFROST_PIPE_WR_END]);
			(void)close(StdOutPipe[BIFROST_PIPE_RD_END]);
		}

		if (StdErr != NULL) {
			if (dup2(StdErrPipe[BIFROST_PIPE_WR_END], STDERR_FILENO) == -1) {
				exit(errno);
			}

			(void)close(StdErrPipe[BIFROST_PIPE_WR_END]);
			(void)close(StdErrPipe[BIFROST_PIPE_RD_END]);
		}

		(void)execl("/bin/sh", "sh", "-c", Command, (char *)NULL);
		exit(errno);
	}
	else {
		if (InpStr != NULL) {
			(void)close(StdInpPipe[BIFROST_PIPE_RD_END]); StdInpPipe[BIFROST_PIPE_RD_END] = -1;

			if (BifrostWriteAll(InpStr, InpStrLen, StdInpPipe[BIFROST_PIPE_WR_END], 0) == -1) {
				goto ExitRunCommand;
			}

			(void)close(StdInpPipe[BIFROST_PIPE_WR_END]); StdInpPipe[BIFROST_PIPE_WR_END] = -1;
		}

		if (StdOut != NULL) {
			(void)close(StdOutPipe[BIFROST_PIPE_WR_END]); StdOutPipe[BIFROST_PIPE_WR_END] = -1;

			if (BifrostReadAll(&StdOut->StrBuf, &StdOut->StrLen, &StdOut->StrCap, StdOutPipe[BIFROST_PIPE_RD_END], 0) == -1) {
				goto ExitRunCommand;
			}

			StdOut->StrBuf[StdOut->StrLen] = '\0';
			(void)close(StdOutPipe[BIFROST_PIPE_RD_END]); StdOutPipe[BIFROST_PIPE_RD_END] = -1;
		}

		if (StdErr != NULL) {
			(void)close(StdErrPipe[BIFROST_PIPE_WR_END]); StdErrPipe[BIFROST_PIPE_WR_END] = -1;

			if (BifrostReadAll(&StdErr->StrBuf, &StdErr->StrLen, &StdErr->StrCap, StdErrPipe[BIFROST_PIPE_RD_END], 0) == -1) {
				goto ExitRunCommand;
			}

			StdErr->StrBuf[StdErr->StrLen] = '\0';
			(void)close(StdErrPipe[BIFROST_PIPE_RD_END]); StdErrPipe[BIFROST_PIPE_RD_END] = -1;
		}

		if (waitpid(ChildPid, ExitCode, 0) == -1) {
			return -1;
		}

		*ExitCode = (WIFEXITED(*ExitCode) == 1) ? WEXITSTATUS(*ExitCode) : -1;
		return 0;
	}

	ExitRunCommand: {
		int TmpErrNo = errno;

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

		errno = TmpErrNo;
		return -1;
	};
}

//+-------------------------------------------------------------------------------------------------------------+
//| _WIN32.                                                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
#endif
