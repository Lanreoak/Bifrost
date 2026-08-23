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

#if !defined(_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#include <Bifrost.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>

#if defined(_WIN32)
	#if !defined(WIN32_LEAN_AND_MEAN)
		#define WIN32_LEAN_AND_MEAN (1)
	#endif
	#include <windows.h>
#else
	#include <sys/wait.h>
#endif

#if defined(_WIN32)

//+=============================================================================================================+
//| Anonymous pipes to the standard streams of a child process.                                                 |
//+=============================================================================================================+
struct BifrostPipe__ {
	//+=====================================================================================================+
	//| The read end of the pipe.                                                                           |
	//+=====================================================================================================+
	void *RdEnd;

	//+=====================================================================================================+
	//| The write end of the pipe.                                                                          |
	//+=====================================================================================================+
	void *WrEnd;

	//+=====================================================================================================+
	//| The file descriptor returned to the parent process.                                                 |
	//+=====================================================================================================+
	int *File;
};

//+=============================================================================================================+
//| Creates and sets inheritance information on the standard streams for the child process.                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe:                                                                                                  |
//|   The structure containing pipes to the standard input of the child process. InpPipe must be passed in      |
//|   as a non-NULL pointer. InpPipe must not contain any valid file handles or opened pipe ends.               |
//|                                                                                                             |
//| * ErrPipe:                                                                                                  |
//|   The structure containing pipes to the standard error of the child process. ErrPipe must be passed in      |
//|   as a non-NULL pointer. ErrPipe must not contain any valid file handles or opened pipe ends.               |
//|                                                                                                             |
//| * OutPipe:                                                                                                  |
//|   The structure containing pipes to the standard output of the child process. OutPipe must be passed in     |
//|   as a non-NULL pointer. OutPipe must not contain any valid file handles or opened pipe ends.               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostCreatePipes__(struct BifrostPipe__ *InpPipe, struct BifrostPipe__ *ErrPipe, struct BifrostPipe__ *OutPipe) {
	SECURITY_ATTRIBUTES SecAttr = { .nLength = sizeof(SECURITY_ATTRIBUTES), .bInheritHandle = TRUE };
	int Error = 0;

	if (InpPipe->File != NULL) {
		if (CreatePipe(&InpPipe->RdEnd, &InpPipe->WrEnd, &SecAttr, 0) == 0 || SetHandleInformation(InpPipe->WrEnd, HANDLE_FLAG_INHERIT, 0) == 0) {
			Error = -BifrostMapError(GetLastError());
		}
	}
	else {
		if ((InpPipe->RdEnd = GetStdHandle(STD_INPUT_HANDLE)) == INVALID_HANDLE_VALUE) {
			InpPipe->RdEnd = NULL;
			Error = -BifrostMapError(GetLastError());
		}
	}

	if (ErrPipe->File != NULL) {
		if (CreatePipe(&ErrPipe->RdEnd, &ErrPipe->WrEnd, &SecAttr, 0) == 0 || SetHandleInformation(ErrPipe->RdEnd, HANDLE_FLAG_INHERIT, 0) == 0) {
			Error = -BifrostMapError(GetLastError());
		}
	}
	else {
		if ((ErrPipe->WrEnd = GetStdHandle(STD_ERROR_HANDLE)) == INVALID_HANDLE_VALUE) {
			ErrPipe->WrEnd = NULL;
			Error = -BifrostMapError(GetLastError());
		}
	}

	if (OutPipe->File != NULL) {
		if (CreatePipe(&OutPipe->RdEnd, &OutPipe->WrEnd, &SecAttr, 0) == 0 || SetHandleInformation(OutPipe->RdEnd, HANDLE_FLAG_INHERIT, 0) == 0) {
			Error = -BifrostMapError(GetLastError());
		}
	}
	else {
		if ((OutPipe->WrEnd = GetStdHandle(STD_OUTPUT_HANDLE)) == INVALID_HANDLE_VALUE) {
			OutPipe->WrEnd = NULL;
			Error = -BifrostMapError(GetLastError());
		}
	}

	return (Error == 0 && (InpPipe->RdEnd == NULL || ErrPipe->WrEnd == NULL || OutPipe->WrEnd == NULL)) ? -EBADF : Error;
}

//+=============================================================================================================+
//| Flattens an Argv style array into a single string, applying quoting rules as needed.                        |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to store the flattened string into. Heap must be passed in as non-NULL pointer, Heap->Cap      |
//|   must be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be         |
//|   freed by the caller. Heap is NUL terminated on success.                                                   |
//|                                                                                                             |
//| * Argv:                                                                                                     |
//|   The command line of the program to execute. Argv must be passed in as a non-NULL pointer to a NULL        |
//|   terminated array of NUL terminated strings.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostArgvToString__(struct BifrostHeap *Heap, char *Argv[]) {
	struct BifrostSlice Arg = { 0 }; int Error = 0;

	for (size_t Index = Heap->Len = 0; Argv[Index] != NULL; Index += 1) {
		Arg.Ptr = Argv[Index];

		if (strpbrk(Arg.Ptr, " \t\n\v\"") == NULL) {
			Error = BifrostHeapAppend(Heap, "%s%s", (Arg.Ptr[0] == '\0') ? "\"\"" : Arg.Ptr, (Argv[Index + 1] == NULL) ? "" : " ");

			if (Error < 0) {
				return Error;
			}
		}
		else {
			Arg.Len = strlen(Arg.Ptr), Error = BifrostHeapAppend(Heap, "\"");

			if (Error == 0) {
				for (size_t Cursor = 0; Cursor < Arg.Len; Cursor += 1) {
					Error = BifrostHeapAppend(Heap, "%s%c", (Arg.Ptr[Cursor] == '"') ? "\\" : "", Arg.Ptr[Cursor]);

					if (Error < 0) {
						return Error;
					}
				}

				Error = BifrostHeapAppend(Heap, "\"%s", (Argv[Index + 1] == NULL) ? "" : " ");
			}

			if (Error < 0) {
				return Error;
			}
		}
	}

	return (Heap->Ptr[Heap->Len] = '\0');
}

//+=============================================================================================================+
//| Flattens an Envp style array into a single string, applying termination rules as needed.                    |
//+=============================================================================================================+
//| * Reap:                                                                                                     |
//|   The memory to store the flattened string into. Reap must be passed in as non-NULL pointer, Reap->Cap      |
//|   must be 0 or < PTRDIFF_MAX. Additionally, Reap->Ptr is (re)allocated by this function and must be         |
//|   freed by the caller. Reap is NUL terminated on success.                                                   |
//|                                                                                                             |
//| * Envp:                                                                                                     |
//|   The environment of the program to execute. Envp must be passed in as a non-NULL pointer to a NULL         |
//|   terminated array of NUL terminated strings.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostEnvpToString__(struct BifrostHeap *Reap, char *Envp[]) {
	int Error = 0;

	for (size_t Index = Reap->Len = 0; Envp[Index] != NULL; Index += 1) {
		Error = BifrostHeapAppend(Reap, "%s%c", Envp[Index], '\0');

		if (Error < 0) {
			return Error;
		}
	}

	if (Reap->Len > 0) {
		Reap->Len -= 1;
	}

	return BifrostHeapAppend(Reap, "%c%c", '\0', '\0');
}

//+=============================================================================================================+
//| Closes all unused pipe ends and converts the handles of the used ones to file descriptors.                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe:                                                                                                  |
//|   The structure containing pipes to the standard input of the child process. InpPipe must be passed in      |
//|   as a non-NULL pointer. InpPipe must contain valid file handles or NULL for unopened pipe ends.            |
//|                                                                                                             |
//| * ErrPipe:                                                                                                  |
//|   The structure containing pipes to the standard error of the child process. ErrPipe must be passed in      |
//|   as a non-NULL pointer. ErrPipe must contain valid file handles or NULL for unopened pipe ends.            |
//|                                                                                                             |
//| * OutPipe:                                                                                                  |
//|   The structure containing pipes to the standard output of the child process. OutPipe must be passed in     |
//|   as a non-NULL pointer. OutPipe must contain valid file handles or NULL for unopened pipe ends.            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostExtractFile__(struct BifrostPipe__ *InpPipe, struct BifrostPipe__ *ErrPipe, struct BifrostPipe__ *OutPipe) {
	int Error = 0;

	if (InpPipe->File != NULL) {
		if ((*InpPipe->File = _open_osfhandle((long long int)InpPipe->WrEnd, _O_WRONLY)) < 0) {
			Error = -errno, (void)CloseHandle(InpPipe->WrEnd);
		}

		(void)CloseHandle(InpPipe->RdEnd), InpPipe->RdEnd = InpPipe->WrEnd = NULL;
	}

	if (ErrPipe->File != NULL) {
		if ((*ErrPipe->File = _open_osfhandle((long long int)ErrPipe->RdEnd, _O_RDONLY)) < 0) {
			Error = -errno, (void)CloseHandle(ErrPipe->RdEnd);
		}

		(void)CloseHandle(ErrPipe->WrEnd), ErrPipe->RdEnd = ErrPipe->WrEnd = NULL;
	}

	if (OutPipe->File != NULL) {
		if ((*OutPipe->File = _open_osfhandle((long long int)OutPipe->RdEnd, _O_RDONLY)) < 0) {
			Error = -errno, (void)CloseHandle(OutPipe->RdEnd);
		}

		(void)CloseHandle(OutPipe->WrEnd), OutPipe->RdEnd = OutPipe->WrEnd = NULL;
	}

	return Error;
}

//+=============================================================================================================+
//| Closes all the pipes opened by BifrostProcInit() and returns Error.                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe:                                                                                                  |
//|   The structure containing pipes to the standard input of the child process. InpPipe must contain valid     |
//|   file handles or NULL for unopened pipe ends.                                                              |
//|                                                                                                             |
//| * ErrPipe:                                                                                                  |
//|   The structure containing pipes to the standard error of the child process. ErrPipe must contain valid     |
//|   file handles or NULL for unopened pipe ends.                                                              |
//|                                                                                                             |
//| * OutPipe:                                                                                                  |
//|   The structure containing pipes to the standard output of the child process. OutPipe must contain valid    |
//|   file handles or NULL for unopened pipe ends.                                                              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for Error.                                            |
//+=============================================================================================================+
static int BifrostClosePipes__(struct BifrostPipe__ InpPipe, struct BifrostPipe__ ErrPipe, struct BifrostPipe__ OutPipe, int Error) {
	if (InpPipe.File != NULL) {
		if (InpPipe.RdEnd != NULL) {
			(void)CloseHandle(InpPipe.RdEnd);
		}

		if (InpPipe.WrEnd != NULL) {
			(void)CloseHandle(InpPipe.WrEnd);
		}
	}

	if (ErrPipe.File != NULL) {
		if (ErrPipe.RdEnd != NULL) {
			(void)CloseHandle(ErrPipe.RdEnd);
		}

		if (ErrPipe.WrEnd != NULL) {
			(void)CloseHandle(ErrPipe.WrEnd);
		}
	}

	if (OutPipe.File != NULL) {
		if (OutPipe.RdEnd != NULL) {
			(void)CloseHandle(OutPipe.RdEnd);
		}

		if (OutPipe.WrEnd != NULL) {
			(void)CloseHandle(OutPipe.WrEnd);
		}
	}

	return Error;
}

//+=============================================================================================================+
//| Executes the specified program as a child process.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Argv:                                                                                                     |
//|   The command line of the program to execute. Argv must be passed in as a non-NULL pointer to a NULL        |
//|   terminated array of NUL terminated strings.                                                               |
//|                                                                                                             |
//| * Envp:                                                                                                     |
//|   The environment of the program to execute. If Envp is passed in as NULL, the environment of the parent    |
//|   process will be inherited by the child process. If Envp is non-NULL, it must refer to a NULL terminated   |
//|   array of NUL terminated strings in the form 'NAME=CONTENT'.                                               |
//|                                                                                                             |
//| * Cwd:                                                                                                      |
//|   The current working directory of the program to execute. If Cwd is passed in as NULL, the current         |
//|   working directory of the parent process will be inherited by the child process. If Cwd is non-NULL,       |
//|   it must refer to a non-empty, NUL terminated string.                                                      |
//|                                                                                                             |
//| * StdInp:                                                                                                   |
//|   The standard input file descriptor of the child process. If StdInp is passed in as NULL, the standard     |
//|   input stream of the parent process will be inherited by the child process.                                |
//|                                                                                                             |
//| * StdErr:                                                                                                   |
//|   The standard error file descriptor of the child process. If StdErr is passed in as NULL, the standard     |
//|   error stream of the parent process will be inherited by the child process.                                |
//|                                                                                                             |
//| * StdOut:                                                                                                   |
//|   The standard output file descriptor of the child process. If StdOut is passed in as NULL, the standard    |
//|   output stream of the parent process will be inherited by the child process.                               |
//|                                                                                                             |
//| * Pid:                                                                                                      |
//|   The process ID of the newly spawned child process. Pid must be passed in as a non-NULL pointer. The       |
//|   returned process ID must be waited on using BifrostProcWait().                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostProcInit(char *Argv[], char *Envp[], const char *Cwd, int *StdInp, int *StdErr, int *StdOut, long long int *Pid) {
	if (Argv == NULL || Argv[0] == NULL || Argv[0][0] == '\0' || Pid == NULL || (Cwd != NULL && Cwd[0] == '\0')) {
		return -EINVAL;
	}

	// Match the behavior of the UNIX version.
	int Error = open(Argv[0], O_RDONLY | O_MSLOP);

	if (Error < 0) {
		return -errno;
	}

	(void)close(Error);

	struct BifrostPipe__ InpPipe = { .RdEnd = NULL, .WrEnd = NULL, .File = StdInp };
	struct BifrostPipe__ ErrPipe = { .RdEnd = NULL, .WrEnd = NULL, .File = StdErr };
	struct BifrostPipe__ OutPipe = { .RdEnd = NULL, .WrEnd = NULL, .File = StdOut };

	Error = BifrostCreatePipes__(&InpPipe, &ErrPipe, &OutPipe);

	if (Error < 0) {
		return BifrostClosePipes__(InpPipe, ErrPipe, OutPipe, Error);
	}

	struct BifrostHeap Heap = { 0 };
	struct BifrostHeap Reap = { 0 };

	PROCESS_INFORMATION ProcessInfo = { 0 }; Error = BifrostArgvToString__(&Heap, Argv);

	if (Error == 0 && Envp != NULL) {
		Error = BifrostEnvpToString__(&Reap, Envp);
	}

	if (Error == 0) {
		Error = CreateProcessA(
			NULL,
			(LPSTR)Heap.Ptr,
			NULL,
			NULL,
			TRUE,
			0,
			(Envp == NULL) ? NULL : (LPVOID)Reap.Ptr,
			Cwd,
			&(STARTUPINFO) { .cb = sizeof(STARTUPINFO), .dwFlags = STARTF_USESTDHANDLES, .hStdInput = InpPipe.RdEnd, .hStdError = ErrPipe.WrEnd, .hStdOutput = OutPipe.WrEnd },
			&ProcessInfo
		);

		Error = (Error == 0) ? -BifrostMapError(GetLastError()) : 0;
	}

	BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED);
	BifrostMemFree(Reap.Ptr, Reap.Cap, 1, BIFROST_MEM_ZEROED);

	if (Error < 0) {
		return BifrostClosePipes__(InpPipe, ErrPipe, OutPipe, Error);
	}

	(void)CloseHandle(ProcessInfo.hThread), Error = BifrostExtractFile__(&InpPipe, &ErrPipe, &OutPipe);

	if (Error < 0) {
		if (StdInp != NULL && *StdInp >= 0) {
			(void)close(*StdInp), *StdInp = -1;
		}

		if (StdErr != NULL && *StdErr >= 0) {
			(void)close(*StdErr), *StdErr = -1;
		}

		if (StdOut != NULL && *StdOut >= 0) {
			(void)close(*StdOut), *StdOut = -1;
		}

		return BifrostProcWait((long long int)ProcessInfo.hProcess), Error;
	}

	return *Pid = (long long int)ProcessInfo.hProcess, 0;
}

//+=============================================================================================================+
//| Waits on a child process spawned by BifrostProcInit().                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Pid:                                                                                                      |
//|   The process ID of the child process to wait for. Pid must refer to a valid child process spawned by       |
//|   BifrostProcInit().                                                                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the exit code of the child process on success, and on errors, this function       |
//| will return a negative number that corresponds to the detected error, i.e., -errno.                         |
//+=============================================================================================================+
int BifrostProcWait(long long int Pid) {
	if (Pid <= 0) {
		return -EINVAL;
	}

	int Error = 0;

	if (WaitForSingleObject((void *)Pid, INFINITE) == WAIT_FAILED || GetExitCodeProcess((void *)Pid, (void *)&Error) == 0) {
		return -BifrostMapError(GetLastError());
	}

	return CloseHandle((void *)Pid), Error;
}

//+=============================================================================================================+
//| #if !defined(_WIN32).                                                                                       |
//+=============================================================================================================+
#else

//+=============================================================================================================+
//| Anonymous pipes to the standard streams of a child process.                                                 |
//+=============================================================================================================+
struct BifrostPipe__ {
	//+=====================================================================================================+
	//| The read end of the pipe.                                                                           |
	//+=====================================================================================================+
	int RdEnd;

	//+=====================================================================================================+
	//| The write end of the pipe.                                                                          |
	//+=====================================================================================================+
	int WrEnd;

	//+=====================================================================================================+
	//| The file descriptor returned to the parent process.                                                 |
	//+=====================================================================================================+
	int *File;
};

//+=============================================================================================================+
//| Creates non-blocking pipes for the standard streams of the child process.                                   |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe:                                                                                                  |
//|   The structure containing pipes to the standard input of the child process. InpPipe must be passed in      |
//|   as a non-NULL pointer. InpPipe must not contain any valid file descriptors or opened pipe ends.           |
//|                                                                                                             |
//| * ErrPipe:                                                                                                  |
//|   The structure containing pipes to the standard error of the child process. ErrPipe must be passed in      |
//|   as a non-NULL pointer. ErrPipe must not contain any valid file descriptors or opened pipe ends.           |
//|                                                                                                             |
//| * OutPipe:                                                                                                  |
//|   The structure containing pipes to the standard output of the child process. OutPipe must be passed in     |
//|   as a non-NULL pointer. OutPipe must not contain any valid file descriptors or opened pipe ends.           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostCreatePipes__(struct BifrostPipe__ *InpPipe, struct BifrostPipe__ *ErrPipe, struct BifrostPipe__ *OutPipe) {
	int Pipe[2] = { -1, -1 }; int Error = 0;

	if (InpPipe->File != NULL) {
		if (pipe(Pipe) < 0 || fcntl(Pipe[0], F_SETFL, O_RDONLY | O_NONBLOCK) < 0 || fcntl(Pipe[1], F_SETFL, O_WRONLY | O_NONBLOCK) < 0) {
			Error = -errno;
		}

		InpPipe->RdEnd = Pipe[0], InpPipe->WrEnd = Pipe[1];
	}

	if (ErrPipe->File != NULL) {
		if (pipe(Pipe) < 0 || fcntl(Pipe[0], F_SETFL, O_RDONLY | O_NONBLOCK) < 0 || fcntl(Pipe[1], F_SETFL, O_WRONLY | O_NONBLOCK) < 0) {
			Error = -errno;
		}

		ErrPipe->RdEnd = Pipe[0], ErrPipe->WrEnd = Pipe[1];
	}

	if (OutPipe->File != NULL) {
		if (pipe(Pipe) < 0 || fcntl(Pipe[0], F_SETFL, O_RDONLY | O_NONBLOCK) < 0 || fcntl(Pipe[1], F_SETFL, O_WRONLY | O_NONBLOCK) < 0) {
			Error = -errno;
		}

		OutPipe->RdEnd = Pipe[0], OutPipe->WrEnd = Pipe[1];
	}

	return Error;
}

//+=============================================================================================================+
//| Closes all unused pipe ends and duplicates the file descriptors of the used ones.                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe:                                                                                                  |
//|   The structure containing pipes to the standard input of the child process. InpPipe must be passed in      |
//|   as a non-NULL pointer. InpPipe must contain valid file descriptors or -1 for unopened pipe ends.          |
//|                                                                                                             |
//| * ErrPipe:                                                                                                  |
//|   The structure containing pipes to the standard error of the child process. ErrPipe must be passed in      |
//|   as a non-NULL pointer. ErrPipe must contain valid file descriptors or -1 for unopened pipe ends.          |
//|                                                                                                             |
//| * OutPipe:                                                                                                  |
//|   The structure containing pipes to the standard output of the child process. OutPipe must be passed in     |
//|   as a non-NULL pointer. OutPipe must contain valid file descriptors or -1 for unopened pipe ends.          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostDuplicatePipes__(struct BifrostPipe__ *InpPipe, struct BifrostPipe__ *ErrPipe, struct BifrostPipe__ *OutPipe) {
	int Error = 0;

	if (InpPipe->File != NULL) {
		if (dup2(InpPipe->RdEnd, STDIN_FILENO) < 0) {
			Error = -errno;
		}

		(void)close(InpPipe->RdEnd), InpPipe->RdEnd = -1;
		(void)close(InpPipe->WrEnd), InpPipe->WrEnd = -1;
	}

	if (ErrPipe->File != NULL) {
		if (dup2(ErrPipe->WrEnd, STDERR_FILENO) < 0) {
			Error = -errno;
		}

		(void)close(ErrPipe->RdEnd), ErrPipe->RdEnd = -1;
		(void)close(ErrPipe->WrEnd), ErrPipe->WrEnd = -1;
	}

	if (OutPipe->File != NULL) {
		if (dup2(OutPipe->WrEnd, STDOUT_FILENO) < 0) {
			Error = -errno;
		}

		(void)close(OutPipe->RdEnd), OutPipe->RdEnd = -1;
		(void)close(OutPipe->WrEnd), OutPipe->WrEnd = -1;
	}

	return Error;
}

//+=============================================================================================================+
//| Closes all the pipes opened by BifrostProcInit() and returns Error.                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe:                                                                                                  |
//|   The structure containing pipes to the standard input of the child process. InpPipe must contain valid     |
//|   file descriptors or -1 for unopened pipe ends.                                                            |
//|                                                                                                             |
//| * ErrPipe:                                                                                                  |
//|   The structure containing pipes to the standard error of the child process. ErrPipe must contain valid     |
//|   file descriptors or -1 for unopened pipe ends.                                                            |
//|                                                                                                             |
//| * OutPipe:                                                                                                  |
//|   The structure containing pipes to the standard output of the child process. OutPipe must contain valid    |
//|   file descriptors or -1 for unopened pipe ends.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for Error.                                            |
//+=============================================================================================================+
static int BifrostClosePipes__(struct BifrostPipe__ InpPipe, struct BifrostPipe__ ErrPipe, struct BifrostPipe__ OutPipe, int Error) {
	if (InpPipe.File != NULL) {
		if (InpPipe.RdEnd != -1) {
			(void)close(InpPipe.RdEnd);
		}

		if (InpPipe.WrEnd != -1) {
			(void)close(InpPipe.WrEnd);
		}
	}

	if (ErrPipe.File != NULL) {
		if (ErrPipe.RdEnd != -1) {
			(void)close(ErrPipe.RdEnd);
		}

		if (ErrPipe.WrEnd != -1) {
			(void)close(ErrPipe.WrEnd);
		}
	}

	if (OutPipe.File != NULL) {
		if (OutPipe.RdEnd != -1) {
			(void)close(OutPipe.RdEnd);
		}

		if (OutPipe.WrEnd != -1) {
			(void)close(OutPipe.WrEnd);
		}
	}

	return Error;
}

//+=============================================================================================================+
//| Executes the specified program as a child process.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Argv:                                                                                                     |
//|   The command line of the program to execute. Argv must be passed in as a non-NULL pointer to a NULL        |
//|   terminated array of NUL terminated strings.                                                               |
//|                                                                                                             |
//| * Envp:                                                                                                     |
//|   The environment of the program to execute. If Envp is passed in as NULL, the environment of the parent    |
//|   process will be inherited by the child process. If Envp is non-NULL, it must refer to a NULL terminated   |
//|   array of NUL terminated strings in the form 'NAME=CONTENT'.                                               |
//|                                                                                                             |
//| * Cwd:                                                                                                      |
//|   The current working directory of the program to execute. If Cwd is passed in as NULL, the current         |
//|   working directory of the parent process will be inherited by the child process. If Cwd is non-NULL,       |
//|   it must refer to a non-empty, NUL terminated string.                                                      |
//|                                                                                                             |
//| * StdInp:                                                                                                   |
//|   The standard input file descriptor of the child process. If StdInp is passed in as NULL, the standard     |
//|   input stream of the parent process will be inherited by the child process.                                |
//|                                                                                                             |
//| * StdErr:                                                                                                   |
//|   The standard error file descriptor of the child process. If StdErr is passed in as NULL, the standard     |
//|   error stream of the parent process will be inherited by the child process.                                |
//|                                                                                                             |
//| * StdOut:                                                                                                   |
//|   The standard output file descriptor of the child process. If StdOut is passed in as NULL, the standard    |
//|   output stream of the parent process will be inherited by the child process.                               |
//|                                                                                                             |
//| * Pid:                                                                                                      |
//|   The process ID of the newly spawned child process. Pid must be passed in as a non-NULL pointer. The       |
//|   returned process ID must be waited on using BifrostProcWait().                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostProcInit(char *Argv[], char *Envp[], const char *Cwd, int *StdInp, int *StdErr, int *StdOut, long long int *Pid) {
	if (Argv == NULL || Argv[0] == NULL || Argv[0][0] == '\0' || Pid == NULL || (Cwd != NULL && Cwd[0] == '\0')) {
		return -EINVAL;
	}

	struct BifrostPipe__ InpPipe = { .RdEnd = -1, .WrEnd = -1, .File = StdInp };
	struct BifrostPipe__ ErrPipe = { .RdEnd = -1, .WrEnd = -1, .File = StdErr };
	struct BifrostPipe__ OutPipe = { .RdEnd = -1, .WrEnd = -1, .File = StdOut };

	int Error = BifrostCreatePipes__(&InpPipe, &ErrPipe, &OutPipe);

	if (Error < 0) {
		return BifrostClosePipes__(InpPipe, ErrPipe, OutPipe, Error);
	}

	switch (*Pid = fork()) {
		case -1:
			return BifrostClosePipes__(InpPipe, ErrPipe, OutPipe, -errno);

		case 0:
			Error = BifrostDuplicatePipes__(&InpPipe, &ErrPipe, &OutPipe);

			if (Cwd != NULL) {
				Error = (chdir(Cwd) < 0) ? -errno : 0;
			}

			if (Error == 0) {
				extern char **environ;
				Error = (execve(Argv[0], Argv, (Envp == NULL) ? environ : Envp) < 0) ? -errno : 0;
			}

			_exit(Error);

		default:
			if (StdInp != NULL) {
				(void)close(InpPipe.RdEnd), InpPipe.RdEnd = -1, *StdInp = InpPipe.WrEnd;
			}

			if (StdErr != NULL) {
				(void)close(ErrPipe.WrEnd), ErrPipe.WrEnd = -1, *StdErr = ErrPipe.RdEnd;
			}

			if (StdOut != NULL) {
				(void)close(OutPipe.WrEnd), OutPipe.WrEnd = -1, *StdOut = OutPipe.RdEnd;
			}

			return 0;
	}
}

//+=============================================================================================================+
//| Waits on a child process spawned by BifrostProcInit().                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Pid:                                                                                                      |
//|   The process ID of the child process to wait for. Pid must refer to a valid child process spawned by       |
//|   BifrostProcInit().                                                                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the exit code of the child process on success, and on errors, this function       |
//| will return a negative number that corresponds to the detected error, i.e., -errno.                         |
//+=============================================================================================================+
int BifrostProcWait(long long int Pid) {
	if (Pid <= 0) {
		return -EINVAL;
	}

	for (int Error = 0; /* ( x _ x ) */; /* ( x _ x) */) {
		if (waitpid((pid_t)Pid, &Error, 0) < 0) {
			return -errno;
		}

		if (WIFEXITED(Error) == 1) {
			return (signed char)WEXITSTATUS(Error);
		}

		if (WIFSIGNALED(Error) == 1) {
			return 1;
		}
	}
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif
