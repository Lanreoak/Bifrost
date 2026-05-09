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

#if !defined(__ANDROID__) && !defined(_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#include <Bifrost.h>
#include <errno.h>
#include <fcntl.h>

#if defined(_WIN32)
	#define WIN32_LEAN_AND_MEAN (1)
	#include <windows.h>
#else
	#include <sys/wait.h>
#endif

#if defined(_WIN32)

//+=============================================================================================================+
//| Anonymous pipe to the standard streams of a child process.                                                  |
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
//| Creates and sets inheritance information on the specified pipe handles.                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe is the BifrostPipe__ structure containing the standard input of the child process.                |
//| * ErrPipe is the BifrostPipe__ structure containing the standard error of the child process.                |
//| * OutPipe is the BifrostPipe__ structure containing the standard output of the child process.               |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * InpPipe, ErrPipe, OutPipe must be passed in as non-NULL pointers.                                         |
//| * InpPipe, ErrPipe, OutPipe must not contain any valid pipe handles.                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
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
//| Converts an Argv style array into a single string.                                                          |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure to store the string into.                                               |
//| * Argv is the command line of the program to execute.                                                       |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Argv must be passed in as non-NULL pointers.                                                        |
//| * Argv must be a NULL terminated array containing NUL terminated strings.                                   |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * On success, this function adds a terminating NUL byte to Heap->Ptr[Heap->Len].                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostArgvToString__(struct BifrostHeap *Heap, char *const Argv[]) {
	struct BifrostSlice Slice = { 0 };
	int Error = 0;

	for (size_t Index = 0; Argv[Index] != NULL; Index += 1) {
		Slice.Ptr = Argv[Index];

		if (strpbrk(Slice.Ptr, " \t\n\v\"") == NULL) {
			if ((Error = BifrostHeapAppend(Heap, "%s%s", Slice.Ptr, (Argv[Index + 1] == NULL) ? "" : " ")) < 0) {
				return Error;
			}
		}
		else {
			Slice.Len = strlen(Slice.Ptr);

			if ((Error = BifrostHeapAppend(Heap, "\"")) < 0) {
				return Error;
			}

			for (size_t Cursor = 0; Cursor < Slice.Len; Cursor += 1) {
				if ((Error = BifrostHeapAppend(Heap, "%s%c", (Slice.Ptr[Cursor] == '"') ? "\\" : "", Slice.Ptr[Cursor])) < 0) {
					return Error;
				}
			}

			if ((Error = BifrostHeapAppend(Heap, "\"%s", (Argv[Index + 1] == NULL) ? "" : " ")) < 0) {
				return Error;
			}
		}
	}

	return (Heap->Ptr[Heap->Len] = '\0');
}

//+=============================================================================================================+
//| Closes unused pipe handles and converts used pipe handles to file descriptors.                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe is the BifrostPipe__ structure containing the standard input of the child process.                |
//| * ErrPipe is the BifrostPipe__ structure containing the standard error of the child process.                |
//| * OutPipe is the BifrostPipe__ structure containing the standard output of the child process.               |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * InpPipe, ErrPipe, OutPipe must be passed in as non-NULL pointers.                                         |
//| * InpPipe, ErrPipe, OutPipe must either contain valid pipe handles or NULL.                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostExtractFile__(struct BifrostPipe__ *InpPipe, struct BifrostPipe__ *ErrPipe, struct BifrostPipe__ *OutPipe) {
	int Error = 0;

	if (InpPipe->File != NULL) {
		if ((*InpPipe->File = _open_osfhandle((intptr_t)InpPipe->WrEnd, _O_WRONLY)) < 0) {
			Error = -errno;
			(void)CloseHandle(InpPipe->WrEnd);
		}

		(void)CloseHandle(InpPipe->RdEnd); InpPipe->RdEnd = InpPipe->WrEnd = NULL;
	}

	if (ErrPipe->File != NULL) {
		if ((*ErrPipe->File = _open_osfhandle((intptr_t)ErrPipe->RdEnd, _O_RDONLY)) < 0) {
			Error = -errno;
			(void)CloseHandle(ErrPipe->RdEnd);
		}

		(void)CloseHandle(ErrPipe->WrEnd); ErrPipe->RdEnd = ErrPipe->WrEnd = NULL;
	}

	if (OutPipe->File != NULL) {
		if ((*OutPipe->File = _open_osfhandle((intptr_t)OutPipe->RdEnd, _O_RDONLY)) < 0) {
			Error = -errno;
			(void)CloseHandle(OutPipe->RdEnd);
		}

		(void)CloseHandle(OutPipe->WrEnd); OutPipe->RdEnd = OutPipe->WrEnd = NULL;
	}

	return Error;
}

//+=============================================================================================================+
//| Closes all the pipes handles opened by BifrostProcInit() and returns Error.                                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe is the BifrostPipe__ structure containing the standard input of the child process.                |
//| * ErrPipe is the BifrostPipe__ structure containing the standard error of the child process.                |
//| * OutPipe is the BifrostPipe__ structure containing the standard output of the child process.               |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * InpPipe, ErrPipe, OutPipe must either contain valid pipe handles or NULL.                                 |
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
//| * Argv is the command line of the program to execute.                                                       |
//| * StdInp is the standard input file descriptor of the child process.                                        |
//| * StdErr is the standard error file descriptor of the child process.                                        |
//| * StdOut is the standard output file descriptor of the child process.                                       |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Argv must be passed in as a non-NULL pointer.                                                             |
//| * Argv must be a NULL terminated array containing NUL terminated strings.                                   |
//| * If Std{ Inp, Err, Out } is passed in as NULL:                                                             |
//|   - The specified standard stream will be inherited from the parent process.                                |
//| * The process created by this function should be waited on using BifrostProcWait().                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the PID of the child process on success, and on errors, this function will        |
//| will return a negative number that corresponds to the detected error.                                       |
//+=============================================================================================================+
intptr_t BifrostProcInit(char *const Argv[], int *StdInp, int *StdErr, int *StdOut) {
	if (Argv == NULL || Argv[0] == NULL) {
		return -EINVAL;
	}

	struct BifrostPipe__ InpPipe = { NULL, NULL, StdInp };
	struct BifrostPipe__ ErrPipe = { NULL, NULL, StdErr };
	struct BifrostPipe__ OutPipe = { NULL, NULL, StdOut };
	int Error = 0;

	if ((Error = BifrostCreatePipes__(&InpPipe, &ErrPipe, &OutPipe)) < 0) {
		return BifrostClosePipes__(InpPipe, ErrPipe, OutPipe, Error);
	}

	STARTUPINFO StartInfo = { .cb = sizeof(STARTUPINFO), .dwFlags = STARTF_USESTDHANDLES, .hStdInput = InpPipe.RdEnd, .hStdError = ErrPipe.WrEnd, .hStdOutput = OutPipe.WrEnd };
	PROCESS_INFORMATION ProcessInfo = { 0 };

	struct BifrostHeap Heap = { 0 };
		if ((Error = BifrostArgvToString__(&Heap, Argv)) < 0) {
			BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED);
			return BifrostClosePipes__(InpPipe, ErrPipe, OutPipe, Error);
		}

		Error = CreateProcess(NULL, (LPSTR)Heap.Ptr, NULL, NULL, TRUE, 0, NULL, NULL, &StartInfo, &ProcessInfo);
	BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED);

	if (Error == FALSE) {
		return BifrostClosePipes__(InpPipe, ErrPipe, OutPipe, -BifrostMapError(GetLastError()));
	}

	(void)CloseHandle(ProcessInfo.hThread);

	if ((Error = BifrostExtractFile__(&InpPipe, &ErrPipe, &OutPipe)) < 0) {
		if (StdInp != NULL && *StdInp >= 0) {
			(void)close(*StdInp); *StdInp = -1;
		}

		if (StdErr != NULL && *StdErr >= 0) {
			(void)close(*StdErr); *StdErr = -1;
		}

		if (StdOut != NULL && *StdOut >= 0) {
			(void)close(*StdOut); *StdOut = -1;
		}

		(void)BifrostProcWait((intptr_t)ProcessInfo.hProcess);
		return Error;
	}

	return (intptr_t)ProcessInfo.hProcess;
}

//+=============================================================================================================+
//| Waits on a child process spawned by BifrostProcInit().                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Pid is the child process to wait for.                                                                     |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Pid must be a valid identifier to a process created by BifrostProcInit().                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the exit code of the child process on success, and on errors, this function       |
//| will return a negative number that corresponds to the detected error.                                       |
//+=============================================================================================================+
int BifrostProcWait(intptr_t Pid) {
	if (Pid <= 0) {
		return -EINVAL;
	}

	int Error = 0;

	if (WaitForSingleObject((void *)Pid, INFINITE) == WAIT_FAILED || GetExitCodeProcess((void *)Pid, (void *)&Error) == 0) {
		Error = -BifrostMapError(GetLastError());
	}

	(void)CloseHandle((void *)Pid);
	return Error;
}

//+=============================================================================================================+
//| #if !defined(_WIN32).                                                                                       |
//+=============================================================================================================+
#else

//+=============================================================================================================+
//| Anonymous pipe to the standard streams of a child process.                                                  |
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
//| Creates non-blocking pipes for the specified standard streams.                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe is the BifrostPipe__ structure containing the standard input of the child process.                |
//| * ErrPipe is the BifrostPipe__ structure containing the standard error of the child process.                |
//| * OutPipe is the BifrostPipe__ structure containing the standard output of the child process.               |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * InpPipe, ErrPipe, OutPipe must be passed in as non-NULL pointers.                                         |
//| * InpPipe, ErrPipe, OutPipe must not contain any valid pipe descriptors.                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostCreatePipes__(struct BifrostPipe__ *InpPipe, struct BifrostPipe__ *ErrPipe, struct BifrostPipe__ *OutPipe) {
	int Pipe[2] = { -1, -1 };
	int Error = 0;

	if (InpPipe->File != NULL) {
		if (pipe(Pipe) < 0 || fcntl(Pipe[0], F_SETFL, O_RDONLY | O_NONBLOCK) < 0 || fcntl(Pipe[1], F_SETFL, O_WRONLY | O_NONBLOCK) < 0) {
			Error = -errno;
		}

		InpPipe->RdEnd = Pipe[0]; InpPipe->WrEnd = Pipe[1];
	}

	if (ErrPipe->File != NULL) {
		if (pipe(Pipe) < 0 || fcntl(Pipe[0], F_SETFL, O_RDONLY | O_NONBLOCK) < 0 || fcntl(Pipe[1], F_SETFL, O_WRONLY | O_NONBLOCK) < 0) {
			Error = -errno;
		}

		ErrPipe->RdEnd = Pipe[0]; ErrPipe->WrEnd = Pipe[1];
	}

	if (OutPipe->File != NULL) {
		if (pipe(Pipe) < 0 || fcntl(Pipe[0], F_SETFL, O_RDONLY | O_NONBLOCK) < 0 || fcntl(Pipe[1], F_SETFL, O_WRONLY | O_NONBLOCK) < 0) {
			Error = -errno;
		}

		OutPipe->RdEnd = Pipe[0]; OutPipe->WrEnd = Pipe[1];
	}

	return Error;
}

//+=============================================================================================================+
//| Closes unused pipe file descriptors and duplicates the used ones.                                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe is the BifrostPipe__ structure containing the standard input of the child process.                |
//| * ErrPipe is the BifrostPipe__ structure containing the standard error of the child process.                |
//| * OutPipe is the BifrostPipe__ structure containing the standard output of the child process.               |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * InpPipe, ErrPipe, OutPipe must be passed in as non-NULL pointers.                                         |
//| * InpPipe, ErrPipe, OutPipe must either contain valid pipe descriptors or -1.                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostDuplicatePipes__(struct BifrostPipe__ *InpPipe, struct BifrostPipe__ *ErrPipe, struct BifrostPipe__ *OutPipe) {
	int Error = 0;

	if (InpPipe->File != NULL) {
		if (dup2(InpPipe->RdEnd, STDIN_FILENO) < 0) {
			Error = -errno;
		}

		(void)close(InpPipe->RdEnd); InpPipe->RdEnd = -1;
		(void)close(InpPipe->WrEnd); InpPipe->WrEnd = -1;
	}

	if (ErrPipe->File != NULL) {
		if (dup2(ErrPipe->WrEnd, STDERR_FILENO) < 0) {
			Error = -errno;
		}

		(void)close(ErrPipe->RdEnd); ErrPipe->RdEnd = -1;
		(void)close(ErrPipe->WrEnd); ErrPipe->WrEnd = -1;
	}

	if (OutPipe->File != NULL) {
		if (dup2(OutPipe->WrEnd, STDOUT_FILENO) < 0) {
			Error = -errno;
		}

		(void)close(OutPipe->RdEnd); OutPipe->RdEnd = -1;
		(void)close(OutPipe->WrEnd); OutPipe->WrEnd = -1;
	}

	return Error;
}

//+=============================================================================================================+
//| Closes all the pipes descriptors opened by BifrostProcInit() and returns Error.                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPipe is the BifrostPipe__ structure containing the standard input of the child process.                |
//| * ErrPipe is the BifrostPipe__ structure containing the standard error of the child process.                |
//| * OutPipe is the BifrostPipe__ structure containing the standard output of the child process.               |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * InpPipe, ErrPipe, OutPipe must either contain valid pipe descriptors or -1.                               |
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
//| * Argv is the command line of the program to execute.                                                       |
//| * StdInp is the standard input file descriptor of the child process.                                        |
//| * StdErr is the standard error file descriptor of the child process.                                        |
//| * StdOut is the standard output file descriptor of the child process.                                       |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Argv must be passed in as a non-NULL pointer.                                                             |
//| * Argv must be a NULL terminated array containing NUL terminated strings.                                   |
//| * If Std{ Inp, Err, Out } is passed in as NULL:                                                             |
//|   - The specified standard stream will be inherited from the parent process.                                |
//| * The process created by this function should be waited on using BifrostProcWait().                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the PID of the child process on success, and on errors, this function will        |
//| will return a negative number that corresponds to the detected error.                                       |
//+=============================================================================================================+
intptr_t BifrostProcInit(char *const Argv[], int *StdInp, int *StdErr, int *StdOut) {
	if (Argv == NULL || Argv[0] == NULL) {
		return -EINVAL;
	}

	struct BifrostPipe__ InpPipe = { -1, -1, StdInp };
	struct BifrostPipe__ ErrPipe = { -1, -1, StdErr };
	struct BifrostPipe__ OutPipe = { -1, -1, StdOut };
	int Error = 0;

	if ((Error = BifrostCreatePipes__(&InpPipe, &ErrPipe, &OutPipe)) < 0) {
		return BifrostClosePipes__(InpPipe, ErrPipe, OutPipe, Error);
	}

	if ((Error = fork()) > 0) {
		if (StdInp != NULL) {
			(void)close(InpPipe.RdEnd); *StdInp = InpPipe.WrEnd;
		}

		if (StdErr != NULL) {
			(void)close(ErrPipe.WrEnd); *StdErr = ErrPipe.RdEnd;
		}

		if (StdOut != NULL) {
			(void)close(OutPipe.WrEnd); *StdOut = OutPipe.RdEnd;
		}

		return (intptr_t)Error;
	}

	if (Error == 0) {
		if ((Error = BifrostDuplicatePipes__(&InpPipe, &ErrPipe, &OutPipe)) < 0) {
			_exit(Error);
		}

		extern char **environ;

		if (execve(Argv[0], Argv, environ) < 0) {
			_exit(-errno);
		}
	}

	return BifrostClosePipes__(InpPipe, ErrPipe, OutPipe, -errno);
}

//+=============================================================================================================+
//| Waits on a child process spawned by BifrostProcInit().                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Pid is the child process to wait for.                                                                     |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Pid must be a valid identifier to a process created by BifrostProcInit().                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the exit code of the child process on success, and on errors, this function       |
//| will return a negative number that corresponds to the detected error.                                       |
//+=============================================================================================================+
int BifrostProcWait(intptr_t Pid) {
	if (Pid <= 0) {
		return -EINVAL;
	}

	int Error = 0;

	if (waitpid((int)Pid, &Error, 0) < 0) {
		return -errno;
	}

	return (WIFEXITED(Error) != 1) ? 1 : (signed char)WEXITSTATUS(Error);
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif
