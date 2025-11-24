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
#define READ_END 0

//+-------------------------------------------------------------------------------------------------------------+
//| The write end of the pipe.                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
#define WRITE_END 1

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided Command as a child process, waits for it to finish and collects the results of its    |
//| standard output stream, standard error stream and exit code.                                                |
//|                                                                                                             |
//| Note that in the output structures, StdOut and StdErr, the StrBuf field is NUL terminated after reading     |
//| into it.                                                                                                    |
//+--------------+----------------------------------------------------------------------------------------------+
//|  PARAMETERS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > [OUT]: StdOut is the structure to collect the standard output stream of the child process into.           |
//| > [OUT]: StdErr is the structure to collect the standard error stream of the child process into.            |
//| > [OUT]: ExitCode is a pointer to the int to store the exit code of the child process.                      |
//| > [INP]: Command is the program / argument to run / execute in the child process.                           |
//| > [INP]: InpStr is the command / argument to pass to the standard input of the child process.               |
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
#ifdef _WIN32
	#include <fcntl.h>

	#define WIN32_LEAN_AND_MEAN
	#include <windows.h>

	int BifrostRunCommand(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, const char *Command, const char *InpStr) {
		if (Command == NULL || Command[0] == '\0') {
			errno = EINVAL;
			return -1;
		}

		HANDLE ProcessHandle = NULL;
		*ExitCode = -1;

		HANDLE StdInpPipe[2] = { NULL, NULL };
		HANDLE StdOutPipe[2] = { NULL, NULL };
		HANDLE StdErrPipe[2] = { NULL, NULL };

		SECURITY_ATTRIBUTES SecAttrib = { .nLength = sizeof(SECURITY_ATTRIBUTES), .bInheritHandle = TRUE };

		if (InpStr != NULL && CreatePipe(&StdInpPipe[READ_END], &StdInpPipe[WRITE_END], &SecAttrib, 0) == 0) {
			errno = EIO;
			return -1;
		}

		if (StdOut != NULL && CreatePipe(&StdOutPipe[READ_END], &StdOutPipe[WRITE_END], &SecAttrib, 0) == 0) {
			errno = EIO;
			goto ExitFunction;
		}

		if (StdErr != NULL && CreatePipe(&StdErrPipe[READ_END], &StdErrPipe[WRITE_END], &SecAttrib, 0) == 0) {
			errno = EIO;
			goto ExitFunction;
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
			goto ExitFunction;
		}

		(void)CloseHandle(ProcessInfo.hThread);
		ProcessHandle = ProcessInfo.hProcess;

		if (WaitForSingleObject(ProcessHandle, INFINITE) == WAIT_FAILED) {
			errno = ECHILD;
			goto ExitFunction;
		}

		if (InpStr != NULL) {
			(void)CloseHandle(StdInpPipe[READ_END]); StdInpPipe[READ_END] = NULL;
			int FileNo = -1;

			if ((FileNo = _open_osfhandle((intptr_t)StdInpPipe[WRITE_END], _O_WRONLY)) == -1) {
				goto ExitFunction;
			}

			if (BifrostWriteAll(InpStr, strlen(InpStr), FileNo, 0) == -1) {
				int TmpErr = errno;
				(void)_close(FileNo); StdInpPipe[WRITE_END] = NULL;
				errno = TmpErr;
				goto ExitFunction;
			}

			(void)_close(FileNo); StdInpPipe[WRITE_END] = NULL;
		}

		if (StdOut != NULL) {
			(void)CloseHandle(StdOutPipe[WRITE_END]); StdOutPipe[WRITE_END] = NULL;
			int FileNo = -1;

			if ((FileNo = _open_osfhandle((intptr_t)StdOutPipe[READ_END], _O_RDONLY)) == -1) {
				goto ExitFunction;
			}

			if (BifrostReadAll(&StdOut->StrBuf, &StdOut->StrLen, &StdOut->StrCap, FileNo, 0) == -1) {
				int TmpErr = errno;
				(void)_close(FileNo); StdOutPipe[READ_END] = NULL;
				errno = TmpErr;
				goto ExitFunction;
			}

			(void)_close(FileNo); StdOutPipe[READ_END] = NULL;
			StdOut->StrBuf[StdOut->StrLen] = '\0';
		}

		if (StdErr != NULL) {
			(void)CloseHandle(StdErrPipe[WRITE_END]); StdErrPipe[WRITE_END] = NULL;
			int FileNo = -1;

			if ((FileNo = _open_osfhandle((intptr_t)StdErrPipe[READ_END], _O_RDONLY)) == -1) {
				goto ExitFunction;
			}

			if (BifrostReadAll(&StdErr->StrBuf, &StdErr->StrLen, &StdErr->StrCap, FileNo, 0) == -1) {
				int TmpErr = errno;
				(void)_close(FileNo); StdErrPipe[READ_END] = NULL;
				errno = TmpErr;
				goto ExitFunction;
			}

			(void)_close(FileNo); StdErrPipe[READ_END] = NULL;
			StdErr->StrBuf[StdErr->StrLen] = '\0';
		}

		if (GetExitCodeProcess(ProcessHandle, (void *)ExitCode) == 0) {
			errno = ESRCH;
			goto ExitFunction;
		}

		(void)CloseHandle(ProcessHandle);
		return 0;

		ExitFunction: {
			int TmpErrno = errno;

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

			errno = TmpErrno;
			return -1;
		};
	}
#else
	#include <stdlib.h>
	#include <string.h>
	#include <sys/wait.h>
	#include <unistd.h>

	int BifrostRunCommand(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, const char *Command, const char *InpStr) {
		if (Command == NULL || Command[0] == '\0') {
			errno = EINVAL;
			return -1;
		}

		int StdInpPipe[2] = { -1, -1 };
		int StdOutPipe[2] = { -1, -1 };
		int StdErrPipe[2] = { -1, -1 };

		if ((InpStr != NULL && pipe(StdInpPipe) == -1) || (StdOut != NULL && pipe(StdOutPipe) == -1) || (StdErr != NULL && pipe(StdErrPipe) == -1)) {
			goto ExitFunction;
		}

		pid_t ChildPid = fork();

		if (ChildPid == -1) {
			goto ExitFunction;
		}
		else if (ChildPid == 0) {
			if (InpStr != NULL) {
				if (dup2(StdInpPipe[READ_END], STDIN_FILENO) == -1) {
					exit(errno);
				}

				(void)close(StdInpPipe[READ_END ]);
				(void)close(StdInpPipe[WRITE_END]);
			}

			if (StdOut != NULL) {
				if (dup2(StdOutPipe[WRITE_END], STDOUT_FILENO) == -1) {
					exit(errno);
				}

				(void)close(StdOutPipe[WRITE_END]);
				(void)close(StdOutPipe[READ_END ]);
			}

			if (StdErr != NULL) {
				if (dup2(StdErrPipe[WRITE_END], STDERR_FILENO) == -1) {
					exit(errno);
				}

				(void)close(StdErrPipe[WRITE_END]);
				(void)close(StdErrPipe[READ_END ]);
			}

			(void)execl("/bin/sh", "sh", "-c", Command, (char *)NULL);
			exit(errno);
		}
		else {
			if (InpStr != NULL) {
				(void)close(StdInpPipe[READ_END]); StdInpPipe[READ_END] = -1;

				if (BifrostWriteAll(InpStr, strlen(InpStr), StdInpPipe[WRITE_END], 0) == -1) {
					goto ExitFunction;
				}

				(void)close(StdInpPipe[WRITE_END]); StdInpPipe[WRITE_END] = -1;
			}

			if (StdOut != NULL) {
				(void)close(StdOutPipe[WRITE_END]); StdOutPipe[WRITE_END] = -1;

				if (BifrostReadAll(&StdOut->StrBuf, &StdOut->StrLen, &StdOut->StrCap, StdOutPipe[READ_END], 0) == -1) {
					goto ExitFunction;
				}

				(void)close(StdOutPipe[READ_END]); StdOutPipe[READ_END] = -1;
				StdOut->StrBuf[StdOut->StrLen] = '\0';
			}

			if (StdErr != NULL) {
				(void)close(StdErrPipe[WRITE_END]); StdErrPipe[WRITE_END] = -1;

				if (BifrostReadAll(&StdErr->StrBuf, &StdErr->StrLen, &StdErr->StrCap, StdErrPipe[READ_END], 0) == -1) {
					goto ExitFunction;
				}

				(void)close(StdErrPipe[READ_END]); StdErrPipe[READ_END] = -1;
				StdErr->StrBuf[StdErr->StrLen] = '\0';
			}

			if (waitpid(ChildPid, ExitCode, 0) == -1) {
				return -1;
			}

			*ExitCode = (WIFEXITED(*ExitCode) == 1) ? WEXITSTATUS(*ExitCode) : -1;
			return 0;
		}

		ExitFunction: {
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
			return -1;
		};
	}
#endif
