//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
//+=============================================================================================================+
//| This file is part of Bifrost: <https://codeberg.org/Lanre/Bifrost/>.                                        |
//+=============================================================================================================+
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
//+=============================================================================================================+

#include <Bifrost.h>
#include <errno.h>

#if defined(_WIN32)

#include <fcntl.h>
#define WIN32_LEAN_AND_MEAN (1)
#include <windows.h>

//+=============================================================================================================+
//| Creates and sets inheritance information on the specified pipe handles.                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the structure to collect the result of the execution of the child process into. The StdOut     |
//|   and StdErr fields of this structure can be NULL if the contents of the standard output and standard       |
//|   error of the child process are not needed.                                                                |
//| * InpPtr is the string containing the arguments to pass to the standard input of the child process. This    |
//|   parameter can be NULL if interaction with the standard input stream is not needed.                        |
//| * StdInpPipe is the array containing the standard input pipe of the child process.                          |
//| * StdOutPipe is the array containing the standard output pipe of the child process.                         |
//| * StdErrPipe is the array containing the standard error pipe of the child process.                          |
//| * SecAttr is the pointer to the structure containing the inheritance information.                           |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * If either InpPtr, Process->StdOut or Process->StdErr is non-NULL, the corresponding pipe parameters       |
//|   must have enough memory for two pipe handles.                                                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostCreatePipes__(struct BifrostProcess *Process, const char *InpPtr, HANDLE *StdInpPipe, HANDLE *StdOutPipe, HANDLE *StdErrPipe, SECURITY_ATTRIBUTES *SecAttr) {
	if (InpPtr != NULL) {
		if (CreatePipe(&StdInpPipe[BIFROST_PIPE_RD_END], &StdInpPipe[BIFROST_PIPE_WR_END], SecAttr, 0) == 0) {
			return -BifrostMapError(GetLastError());
		}

		if (SetHandleInformation(StdInpPipe[BIFROST_PIPE_WR_END], HANDLE_FLAG_INHERIT, 0) == 0) {
			return -BifrostMapError(GetLastError());
		}
	}

	if (Process->StdOut != NULL) {
		if (CreatePipe(&StdOutPipe[BIFROST_PIPE_RD_END], &StdOutPipe[BIFROST_PIPE_WR_END], SecAttr, 0) == 0) {
			return -BifrostMapError(GetLastError());
		}

		if (SetHandleInformation(StdOutPipe[BIFROST_PIPE_RD_END], HANDLE_FLAG_INHERIT, 0) == 0) {
			return -BifrostMapError(GetLastError());
		}
	}

	if (Process->StdErr != NULL) {
		if (CreatePipe(&StdErrPipe[BIFROST_PIPE_RD_END], &StdErrPipe[BIFROST_PIPE_WR_END], SecAttr, 0) == 0) {
			return -BifrostMapError(GetLastError());
		}

		if (SetHandleInformation(StdErrPipe[BIFROST_PIPE_RD_END], HANDLE_FLAG_INHERIT, 0) == 0) {
			return -BifrostMapError(GetLastError());
		}
	}

	return 0;
}

//+=============================================================================================================+
//| Reads and writes data to and from the child process as needed.                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the structure to collect the result of the execution of the child process into. The StdOut     |
//|   and StdErr fields of this structure can be NULL if the contents of the standard output and standard       |
//|   error of the child process are not needed.                                                                |
//| * InpPtr is the string containing the arguments to pass to the standard input of the child process. This    |
//|   parameter can be NULL if interaction with the standard input stream is not needed.                        |
//| * InpLen is the number of bytes stored in InpPtr. This value will be ignored if InpPtr is NULL.             |
//| * StdInpPipe is the array containing the standard input pipe of the child process.                          |
//| * StdOutPipe is the array containing the standard output pipe of the child process.                         |
//| * StdErrPipe is the array containing the standard error pipe of the child process.                          |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process must be a non-NULL pointer.                                                                       |
//| * If either InpPtr, Process->StdOut or Process->StdErr is non-NULL, the corresponding pipe parameters       |
//|   must contain already opened and inherited pipe handles.                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostProcessStreamData__(struct BifrostProcess *Process, const char *InpPtr, size_t InpLen, HANDLE *StdInpPipe, HANDLE *StdOutPipe, HANDLE *StdErrPipe, int Flag) {
	int FileNo = 0;

	if (InpPtr != NULL) {
		if ((FileNo = _open_osfhandle((intptr_t)StdInpPipe[BIFROST_PIPE_WR_END], _O_WRONLY)) == -1) {
			return -errno;
		}

		(void)CloseHandle(StdInpPipe[BIFROST_PIPE_RD_END]);
		int RetVal = BifrostWrite(InpPtr, InpLen, FileNo, 0);

		(void)_close(FileNo);
		StdInpPipe[BIFROST_PIPE_RD_END] = StdInpPipe[BIFROST_PIPE_WR_END] = NULL;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdOut != NULL) {
		if ((Flag & BIFROST_STRING_ZERO_LENGTH) == BIFROST_STRING_ZERO_LENGTH) {
			Process->StdOut->StrLen = 0;
		}

		if ((FileNo = _open_osfhandle((intptr_t)StdOutPipe[BIFROST_PIPE_RD_END], _O_WRONLY)) == -1) {
			return -errno;
		}

		(void)CloseHandle(StdOutPipe[BIFROST_PIPE_WR_END]);
		int RetVal = BifrostRead(&Process->StdOut->StrPtr, &Process->StdOut->StrLen, &Process->StdOut->StrCap, 0, FileNo, BIFROST_IO_NULLBYTE);

		(void)_close(FileNo);
		StdOutPipe[BIFROST_PIPE_WR_END] = StdOutPipe[BIFROST_PIPE_RD_END] = NULL;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdErr != NULL) {
		if ((Flag & BIFROST_STRING_ZERO_LENGTH) == BIFROST_STRING_ZERO_LENGTH) {
			Process->StdErr->StrLen = 0;
		}

		if ((FileNo = _open_osfhandle((intptr_t)StdErrPipe[BIFROST_PIPE_RD_END], _O_WRONLY)) == -1) {
			return -errno;
		}

		(void)CloseHandle(StdErrPipe[BIFROST_PIPE_WR_END]);
		int RetVal = BifrostRead(&Process->StdErr->StrPtr, &Process->StdErr->StrLen, &Process->StdErr->StrCap, 0, FileNo, BIFROST_IO_NULLBYTE);

		(void)_close(FileNo);
		StdErrPipe[BIFROST_PIPE_WR_END] = StdErrPipe[BIFROST_PIPE_RD_END] = NULL;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	return 0;
}

//+=============================================================================================================+
//| Close all the pipe handles opened by BifrostExec() and returns the provided error code.                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * StdInpPipe is the array containing the standard input pipe of the child process.                          |
//| * StdOutPipe is the array containing the standard output pipe of the child process.                         |
//| * StdErrPipe is the array containing the standard error pipe of the child process.                          |
//| * RetVal is the value to return from this function.                                                         |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * StdInpPipe, StdOutPipe, StdErrPipe must either contain valid open pipe handles or NULL.                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for RetVal.                                           |
//+=============================================================================================================+
static int BifrostExitExec__(HANDLE *StdInpPipe, HANDLE *StdOutPipe, HANDLE *StdErrPipe, int RetVal) {
	for (size_t Index = 0; Index < 2; Index += 1) {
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

	return RetVal;
}

//+=============================================================================================================+
//| Executes the provided Command as a child process, waits for it to finish and collects the results of its    |
//| standard output stream, standard error stream and exit code. Note that in the output structure, Process,    |
//| the StdOut and StdErr fields have their StrPtr field NUL terminated after storing data in it.               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the structure to collect the result of the execution of the child process into. The StdOut     |
//|   and StdErr fields of this structure can be NULL if the contents of the standard output and standard       |
//|   error of the child process are not needed.                                                                |
//| * Command is the program to run / execute in the child process.                                             |
//| * InpPtr is the string containing the arguments to pass to the standard input of the child process. This    |
//|   parameter can be NULL if interaction with the standard input stream is not needed.                        |
//| * InpLen is the number of bytes stored in InpPtr. This value will be ignored if InpPtr is NULL.             |
//| * Flag                                                                                                      |
//|   BIFROST_STRING_ZERO_LENGTH                                                                                |
//|   Set StdOut.StrLen and StdErr.StrLen to 0 before storing any data in their respective StrPtr fields.       |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Command must be non-NULL pointers. Additionally, Command must be a non-empty, NUL terminated     |
//|   string.                                                                                                   |
//| * If InpPtr is non-NULL, it must refer to a non-empty string and InpLen must be the exact length of that    |
//|   string, excluding the terminating NUL byte.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostExec(struct BifrostProcess *Process, const char *Command, const char *InpPtr, size_t InpLen, int Flag) {
	HANDLE StdInpPipe[2] = { NULL, NULL };
	HANDLE StdOutPipe[2] = { NULL, NULL };
	HANDLE StdErrPipe[2] = { NULL, NULL };

	SECURITY_ATTRIBUTES SecAttr = { .nLength = sizeof(SECURITY_ATTRIBUTES), .bInheritHandle = TRUE };
	int RetVal = -1;

	if ((RetVal = BifrostCreatePipes__(Process, InpPtr, StdInpPipe, StdOutPipe, StdErrPipe, &SecAttr)) < 0) {
		return BifrostExitExec__(StdInpPipe, StdOutPipe, StdErrPipe, RetVal);
	}

	STARTUPINFO StartInfo = {
		.cb = sizeof(STARTUPINFO),
		.dwFlags = STARTF_USESTDHANDLES,
		.hStdOutput = StdOutPipe[BIFROST_PIPE_WR_END],
		.hStdInput = StdInpPipe[BIFROST_PIPE_RD_END],
		.hStdError = StdErrPipe[BIFROST_PIPE_WR_END],
	};

	PROCESS_INFORMATION ProcessInfo = { 0 };

	if (CreateProcess(NULL, (LPSTR)Command, NULL, NULL, TRUE, 0, NULL, NULL, &StartInfo, &ProcessInfo) == FALSE) {
		return BifrostExitExec__(StdInpPipe, StdOutPipe, StdErrPipe, -BifrostMapError(GetLastError()));
	}

	(void)CloseHandle(ProcessInfo.hThread);
	RetVal = BifrostProcessStreamData__(Process, InpPtr, InpLen, StdInpPipe, StdOutPipe, StdErrPipe, Flag);

	if (RetVal == 0) {
		if (WaitForSingleObject(ProcessInfo.hProcess, INFINITE) == WAIT_FAILED || GetExitCodeProcess(ProcessInfo.hProcess, (void *)&Process->RetVal) == 0) {
			RetVal = -BifrostMapError(GetLastError());
		}
	}

	(void)CloseHandle(ProcessInfo.hProcess);
	return BifrostExitExec__(StdInpPipe, StdOutPipe, StdErrPipe, RetVal);
}

//+=============================================================================================================+
//| #if !defined(_WIN32).                                                                                       |
//+=============================================================================================================+
#else

#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

//+=============================================================================================================+
//| Duplicates the file descriptors in the specified pipes.                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the structure to collect the result of the execution of the child process into. The StdOut     |
//|   and StdErr fields of this structure can be NULL if the contents of the standard output and standard       |
//|   error of the child process are not needed.                                                                |
//| * InpPtr is the string containing the arguments to pass to the standard input of the child process. This    |
//|   parameter can be NULL if interaction with the standard input stream is not needed.                        |
//| * StdInpPipe is the array containing the standard input pipe of the child process.                          |
//| * StdOutPipe is the array containing the standard output pipe of the child process.                         |
//| * StdErrPipe is the array containing the standard error pipe of the child process.                          |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * If either InpPtr, Process->StdOut or Process->StdErr is non-NULL, the corresponding pipe parameters       |
//|   must contain already opened pipes.                                                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostDuplicatePipes__(struct BifrostProcess *Process, const char *InpPtr, int *StdInpPipe, int *StdOutPipe, int *StdErrPipe) {
	int RetVal = 0;

	if (InpPtr != NULL) {
		if (dup2(StdInpPipe[BIFROST_PIPE_RD_END], STDIN_FILENO) == -1) {
			RetVal = -errno;
		}

		(void)close(StdInpPipe[BIFROST_PIPE_RD_END]);
		(void)close(StdInpPipe[BIFROST_PIPE_WR_END]);

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdOut != NULL) {
		if (dup2(StdOutPipe[BIFROST_PIPE_WR_END], STDOUT_FILENO) == -1) {
			RetVal = -errno;
		}

		(void)close(StdOutPipe[BIFROST_PIPE_RD_END]);
		(void)close(StdOutPipe[BIFROST_PIPE_WR_END]);

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdErr != NULL) {
		if (dup2(StdErrPipe[BIFROST_PIPE_WR_END], STDERR_FILENO) == -1) {
			RetVal = -errno;
		}

		(void)close(StdErrPipe[BIFROST_PIPE_RD_END]);
		(void)close(StdErrPipe[BIFROST_PIPE_WR_END]);

		if (RetVal < 0) {
			return RetVal;
		}
	}

	return RetVal;
}

//+=============================================================================================================+
//| Reads and writes data to and from the child process as needed.                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the structure to collect the result of the execution of the child process into. The StdOut     |
//|   and StdErr fields of this structure can be NULL if the contents of the standard output and standard       |
//|   error of the child process are not needed.                                                                |
//| * InpPtr is the string containing the arguments to pass to the standard input of the child process. This    |
//|   parameter can be NULL if interaction with the standard input stream is not needed.                        |
//| * InpLen is the number of bytes stored in InpPtr. This value will be ignored if InpPtr is NULL.             |
//| * StdInpPipe is the array containing the standard input pipe of the child process.                          |
//| * StdOutPipe is the array containing the standard output pipe of the child process.                         |
//| * StdErrPipe is the array containing the standard error pipe of the child process.                          |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process must be a non-NULL pointer.                                                                       |
//| * If either InpPtr, Process->StdOut or Process->StdErr is non-NULL, the corresponding pipe parameters       |
//|   must contain already opened and duplicated pipes.                                                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostProcessStreamData__(struct BifrostProcess *Process, const char *InpPtr, size_t InpLen, int *StdInpPipe, int *StdOutPipe, int *StdErrPipe, int Flag) {
	if (InpPtr != NULL) {
		(void)close(StdInpPipe[BIFROST_PIPE_RD_END]);
		int RetVal = BifrostWrite(InpPtr, InpLen, StdInpPipe[BIFROST_PIPE_WR_END], 0);

		(void)close(StdInpPipe[BIFROST_PIPE_WR_END]);
		StdInpPipe[BIFROST_PIPE_WR_END] = StdInpPipe[BIFROST_PIPE_RD_END] = -1;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdOut != NULL) {
		if ((Flag & BIFROST_STRING_ZERO_LENGTH) == BIFROST_STRING_ZERO_LENGTH) {
			Process->StdOut->StrLen = 0;
		}

		(void)close(StdOutPipe[BIFROST_PIPE_WR_END]);
		int RetVal = BifrostRead(&Process->StdOut->StrPtr, &Process->StdOut->StrLen, &Process->StdOut->StrCap, 0, StdOutPipe[BIFROST_PIPE_RD_END], BIFROST_IO_NULLBYTE);

		(void)close(StdOutPipe[BIFROST_PIPE_RD_END]);
		StdOutPipe[BIFROST_PIPE_WR_END] = StdOutPipe[BIFROST_PIPE_RD_END] = -1;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdErr != NULL) {
		if ((Flag & BIFROST_STRING_ZERO_LENGTH) == BIFROST_STRING_ZERO_LENGTH) {
			Process->StdErr->StrLen = 0;
		}

		(void)close(StdErrPipe[BIFROST_PIPE_WR_END]);
		int RetVal = BifrostRead(&Process->StdErr->StrPtr, &Process->StdErr->StrLen, &Process->StdErr->StrCap, 0, StdErrPipe[BIFROST_PIPE_RD_END], BIFROST_IO_NULLBYTE);

		(void)close(StdErrPipe[BIFROST_PIPE_RD_END]);
		StdErrPipe[BIFROST_PIPE_WR_END] = StdErrPipe[BIFROST_PIPE_RD_END] = -1;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	return 0;
}

//+=============================================================================================================+
//| Closes all the pipes descriptors opened by BifrostExec() and returns the provided error code.               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * StdInpPipe is the array containing the standard input pipe of the child process.                          |
//| * StdOutPipe is the array containing the standard output pipe of the child process.                         |
//| * StdErrPipe is the array containing the standard error pipe of the child process.                          |
//| * RetVal is the value to return from this function.                                                         |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * StdInpPipe, StdOutPipe, StdErrPipe must either contain valid open pipe descriptors or -1.                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for RetVal.                                           |
//+=============================================================================================================+
static int BifrostExitExec__(int *StdInpPipe, int *StdOutPipe, int *StdErrPipe, int RetVal) {
	for (size_t Index = 0; Index < 2; Index += 1) {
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

	return RetVal;
}

//+=============================================================================================================+
//| Executes the provided Command as a child process, waits for it to finish and collects the results of its    |
//| standard output stream, standard error stream and exit code. Note that in the output structure, Process,    |
//| the StdOut and StdErr fields have their StrPtr field NUL terminated after storing data in it.               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the structure to collect the result of the execution of the child process into. The StdOut     |
//|   and StdErr fields of this structure can be NULL if the contents of the standard output and standard       |
//|   error of the child process are not needed.                                                                |
//| * Command is the program to run / execute in the child process.                                             |
//| * InpPtr is the string containing the arguments to pass to the standard input of the child process. This    |
//|   parameter can be NULL if interaction with the standard input stream is not needed.                        |
//| * InpLen is the number of bytes stored in InpPtr. This value will be ignored if InpPtr is NULL.             |
//| * Flag                                                                                                      |
//|   BIFROST_STRING_ZERO_LENGTH                                                                                |
//|   Set StdOut.StrLen and StdErr.StrLen to 0 before storing any data in their respective StrPtr fields.       |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Command must be non-NULL pointers. Additionally, Command must be a non-empty, NUL terminated     |
//|   string.                                                                                                   |
//| * If InpPtr is non-NULL, it must refer to a non-empty string and InpLen must be the exact length of that    |
//|   string, excluding the terminating NUL byte.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostExec(struct BifrostProcess *Process, const char *Command, const char *InpPtr, size_t InpLen, int Flag) {
	int StdInpPipe[2] = { -1, -1 };
	int StdOutPipe[2] = { -1, -1 };
	int StdErrPipe[2] = { -1, -1 };

	if ((InpPtr != NULL && pipe(StdInpPipe) == -1) || (Process->StdOut != NULL && pipe(StdOutPipe) == -1) || (Process->StdErr != NULL && pipe(StdErrPipe) == -1)) {
		return BifrostExitExec__(StdInpPipe, StdOutPipe, StdErrPipe, -errno);
	}

	pid_t ChildPid = fork();

	if (ChildPid == -1) {
		return BifrostExitExec__(StdInpPipe, StdOutPipe, StdErrPipe, -errno);
	}

	if (ChildPid == 0) {
		int RetVal = BifrostDuplicatePipes__(Process, InpPtr, StdInpPipe, StdOutPipe, StdErrPipe);

		if (RetVal < 0 || execl("/bin/sh", "sh", "-c", Command, (char *)NULL) == -1) {
			exit((RetVal == 0) ? errno : -RetVal);
		}
	}

	int RetVal = BifrostProcessStreamData__(Process, InpPtr, InpLen, StdInpPipe, StdOutPipe, StdErrPipe, Flag);
	errno = 0;

	if (RetVal == 0 && waitpid(ChildPid, &Process->RetVal, 0) != -1) {
		Process->RetVal = (WIFEXITED(Process->RetVal) == 1) ? WEXITSTATUS(Process->RetVal) : -1;
	}

	return BifrostExitExec__(StdInpPipe, StdOutPipe, StdErrPipe, (RetVal == 0) ? -errno : RetVal);
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif
