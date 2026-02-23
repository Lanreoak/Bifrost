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

#if defined(_WIN32)
	#include <fcntl.h>
	#define WIN32_LEAN_AND_MEAN (1)
	#include <windows.h>
#else
	#include <ctype.h>
	#include <limits.h>
	#include <stdlib.h>
	#include <string.h>
	#include <sys/wait.h>
	#include <unistd.h>
#endif

//+=============================================================================================================+
//| The standard streams of an executed child process.                                                          |
//+=============================================================================================================+
struct BifrostPipe {
	//+=====================================================================================================+
	//| The standard input.                                                                                 |
	//+=====================================================================================================+
	#if defined(_WIN32)
		HANDLE Inp[2];
	#else
		int Inp[2];
	#endif

	//+=====================================================================================================+
	//| The standard output.                                                                                |
	//+=====================================================================================================+
	#if defined(_WIN32)
		HANDLE Out[2];
	#else
		int Out[2];
	#endif

	//+=====================================================================================================+
	//| The standard error.                                                                                 |
	//+=====================================================================================================+
	#if defined(_WIN32)
		HANDLE Err[2];
	#else
		int Err[2];
	#endif
};

#if defined(_WIN32)

//+=============================================================================================================+
//| Creates and sets inheritance information on the specified pipe handles.                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the pointer to the BifrostProcess structure containing the execution context of the child      |
//|   process. Process->StdOut and Process->StdErr can be passed as NULL if the contents of the standard        |
//|   output and standard error of the child process are not needed.                                            |
//| * StdInp is the pointer to the BifrostSlice structure containing the arguments to pass to the standard      |
//|   input of the child process. This parameter can be NULL if interaction with the standard input stream      |
//|   is not needed.                                                                                            |
//| * Pipe is the pointer to the BifrostPipe structure containing the standard streams of the child process.    |
//| * SecAttr is the pointer to the structure containing the inheritance information.                           |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Pipe, SecAttr must be non-NULL pointers.                                                         |
//| * If either InpPtr, Process->StdOut or Process->StdErr is non-NULL, the corresponding pipe parameters       |
//|   must have enough memory for two pipe handles.                                                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostCreatePipes__(struct BifrostProcess *Process, struct BifrostSlice *StdInp, struct BifrostPipe *Pipe, SECURITY_ATTRIBUTES *SecAttr) {
	if (StdInp != NULL) {
		if (CreatePipe(&Pipe->Inp[BIFROST_PIPE_RDEND], &Pipe->Inp[BIFROST_PIPE_WREND], SecAttr, 0) == 0) {
			return -BifrostMapError(GetLastError());
		}

		if (SetHandleInformation(Pipe->Inp[BIFROST_PIPE_WREND], HANDLE_FLAG_INHERIT, 0) == 0) {
			return -BifrostMapError(GetLastError());
		}
	}

	if (Process->StdOut != NULL) {
		if (CreatePipe(&Pipe->Out[BIFROST_PIPE_RDEND], &Pipe->Out[BIFROST_PIPE_WREND], SecAttr, 0) == 0) {
			return -BifrostMapError(GetLastError());
		}

		if (SetHandleInformation(Pipe->Out[BIFROST_PIPE_RDEND], HANDLE_FLAG_INHERIT, 0) == 0) {
			return -BifrostMapError(GetLastError());
		}
	}

	if (Process->StdErr != NULL) {
		if (CreatePipe(&Pipe->Err[BIFROST_PIPE_RDEND], &Pipe->Err[BIFROST_PIPE_WREND], SecAttr, 0) == 0) {
			return -BifrostMapError(GetLastError());
		}

		if (SetHandleInformation(Pipe->Err[BIFROST_PIPE_RDEND], HANDLE_FLAG_INHERIT, 0) == 0) {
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
//| * Process is the pointer to the BifrostProcess structure containing the execution context of the child      |
//|   process. Process->StdOut and Process->StdErr can be passed as NULL if the contents of the standard        |
//|   output and standard error of the child process are not needed.                                            |
//| * StdInp is the pointer to the BifrostSlice structure containing the arguments to pass to the standard      |
//|   input of the child process. This parameter can be NULL if interaction with the standard input stream      |
//|   is not needed.                                                                                            |
//| * Pipe is the pointer to the BifrostPipe structure containing the standard streams of the child process.    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Pipe must be non-NULL pointers.                                                                  |
//| * Per the requirements of BifrostRealloc(), (Process->Length + 1) must be < (PTRDIFF_MAX - 1).              |
//| * If StdInp is non-NULL, StdInp->Ptr must refer to a non-empty, (optionally) NUL terminated string and      |
//|   StdInp must be the length of that string, excluding the terminating NUL byte.                             |
//| * If either StdInp, Process->StdOut or Process->StdErr is non-NULL, the corresponding pipe parameters       |
//|   must contain handles to already opened and inherited pipes.                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostProcessStream__(struct BifrostProcess *Process, struct BifrostSlice *StdInp, struct BifrostPipe *Pipe) {
	int FileNo = 0;

	if (StdInp != NULL) {
		if ((FileNo = _open_osfhandle((intptr_t)Pipe->Inp[BIFROST_PIPE_WREND], _O_WRONLY)) == -1) {
			return -errno;
		}

		(void)CloseHandle(Pipe->Inp[BIFROST_PIPE_RDEND]);
		int RetVal = BifrostWrite(*StdInp, FileNo, 0);

		(void)_close(FileNo);
		Pipe->Inp[BIFROST_PIPE_RDEND] = Pipe->Inp[BIFROST_PIPE_WREND] = NULL;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdOut != NULL) {
		if ((FileNo = _open_osfhandle((intptr_t)Pipe->Out[BIFROST_PIPE_RDEND], _O_RDONLY)) == -1) {
			return -errno;
		}

		(void)CloseHandle(Pipe->Out[BIFROST_PIPE_WREND]);
		int RetVal = BifrostRead(Process->StdOut, Process->Length, FileNo, 0);

		(void)_close(FileNo);
		Pipe->Out[BIFROST_PIPE_WREND] = Pipe->Out[BIFROST_PIPE_RDEND] = NULL;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdErr != NULL) {
		if ((FileNo = _open_osfhandle((intptr_t)Pipe->Err[BIFROST_PIPE_RDEND], _O_RDONLY)) == -1) {
			return -errno;
		}

		(void)CloseHandle(Pipe->Err[BIFROST_PIPE_WREND]);
		int RetVal = BifrostRead(Process->StdErr, Process->Length, FileNo, 0);

		(void)_close(FileNo);
		Pipe->Err[BIFROST_PIPE_WREND] = Pipe->Err[BIFROST_PIPE_RDEND] = NULL;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	return 0;
}

//+=============================================================================================================+
//| Closes all the pipes opened by BifrostExec() and returns the provided error code.                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Pipe is the BifrostPipe structure containing the standard streams of the child process.                   |
//| * RetVal is the value to return from this function.                                                         |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Pipe.Inp, Pipe.Out, Pipe.Err must either contain handles to open pipes or NULL.                           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for RetVal.                                           |
//+=============================================================================================================+
static int BifrostExitExec__(struct BifrostPipe Pipe, int RetVal) {
	for (size_t Index = 0; Index < 2; Index += 1) {
		if (Pipe.Inp[Index] != NULL) {
			(void)CloseHandle(Pipe.Inp[Index]);
		}

		if (Pipe.Out[Index] != NULL) {
			(void)CloseHandle(Pipe.Out[Index]);
		}

		if (Pipe.Err[Index] != NULL) {
			(void)CloseHandle(Pipe.Err[Index]);
		}
	}

	return RetVal;
}

//+=============================================================================================================+
//| Executes Command as a child process, waits for it to finish and collects the results of its standard        |
//| output stream, standard error stream and exit code. Note that this function will NUL terminate              |
//| Process->StdOut->Ptr and Process->StdErr->Ptr, if the leading structure (StdOut, StdErr) is non-NULL        |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the pointer to the BifrostProcess structure containing the execution context of the child      |
//|   process. Process->StdOut and Process->StdErr can be passed as NULL if the contents of the standard        |
//|   output and standard error of the child process are not needed.                                            |
//| * Command is the program to run / execute in the child process.                                             |
//| * StdInp is the pointer to the BifrostSlice structure containing the arguments to pass to the standard      |
//|   input of the child process. This parameter can be NULL if interaction with the standard input stream      |
//|   is not needed.                                                                                            |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Command must be non-NULL pointers.                                                               |
//| * Per the requirements of BifrostRealloc(), (Process->Length + 1) must be < (PTRDIFF_MAX - 1).              |
//| * Command must be a non-empty, NUL terminated string.                                                       |
//| * If StdInp is non-NULL, StdInp->Ptr must refer to a non-empty, (optionally) NUL terminated string and      |
//|   StdInp must be the length of that string, excluding the terminating NUL byte.                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostExec(struct BifrostProcess *Process, const char *Command, struct BifrostSlice *StdInp) {
	struct BifrostPipe Pipe = { .Out = { NULL, NULL }, .Err = { NULL, NULL }, .Inp = { NULL, NULL } };

	SECURITY_ATTRIBUTES SecAttr = {
		.nLength = sizeof(SECURITY_ATTRIBUTES),
		.bInheritHandle = TRUE
	};

	int RetVal = BifrostCreatePipes__(Process, StdInp, &Pipe, &SecAttr);

	if (RetVal < 0) {
		return BifrostExitExec__(Pipe, RetVal);
	}

	STARTUPINFO StartInfo = {
		.cb = sizeof(STARTUPINFO),
		.dwFlags = STARTF_USESTDHANDLES,
		.hStdOutput = Pipe.Out[BIFROST_PIPE_WREND],
		.hStdInput  = Pipe.Inp[BIFROST_PIPE_RDEND],
		.hStdError  = Pipe.Err[BIFROST_PIPE_WREND],
	};

	PROCESS_INFORMATION ProcessInfo = { 0 };

	if (CreateProcess(NULL, (LPSTR)Command, NULL, NULL, TRUE, 0, NULL, NULL, &StartInfo, &ProcessInfo) == FALSE) {
		return BifrostExitExec__(Pipe, -BifrostMapError(GetLastError()));
	}

	(void)CloseHandle(ProcessInfo.hThread);
	RetVal = BifrostProcessStream__(Process, StdInp, &Pipe);

	if (RetVal == 0) {
		if (WaitForSingleObject(ProcessInfo.hProcess, INFINITE) == WAIT_FAILED) {
			RetVal = -BifrostMapError(GetLastError());
		}

		if (RetVal == 0 && GetExitCodeProcess(ProcessInfo.hProcess, (void *)&Process->RetVal) == 0) {
			RetVal = -BifrostMapError(GetLastError());
		}
	}

	(void)CloseHandle(ProcessInfo.hProcess);
	return BifrostExitExec__(Pipe, RetVal);
}

//+=============================================================================================================+
//| #if !defined(_WIN32).                                                                                       |
//+=============================================================================================================+
#else

//+=============================================================================================================+
//| Dynamic array containing command line arguments.                                                            |
//+=============================================================================================================+
struct BifrostArray {
	//+=====================================================================================================+
	//| The array.                                                                                          |
	//+=====================================================================================================+
	char **Ptr;

	//+=====================================================================================================+
	//| The total number of elements stored in Ptr.                                                         |
	//+=====================================================================================================+
	size_t Len;

	//+=====================================================================================================+
	//| The total amount of memory allocated for Ptr.                                                       |
	//+=====================================================================================================+
	size_t Cap;
};

//+=============================================================================================================+
//| Duplicates the descriptors in the Pipe.                                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the pointer to the BifrostProcess structure containing the execution context of the child      |
//|   process. Process->StdOut and Process->StdErr can be passed as NULL if the contents of the standard        |
//|   output and standard error of the child process are not needed.                                            |
//| * StdInp is the pointer to the BifrostSlice structure containing the arguments to pass to the standard      |
//|   input of the child process. This parameter can be NULL if interaction with the standard input stream      |
//|   is not needed.                                                                                            |
//| * Pipe is the pointer to the BifrostPipe structure containing the standard streams of the child process.    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Pipe must be non-NULL pointers.                                                                  |
//| * If StdInp is non-NULL, StdInp->Ptr must refer to a non-empty, (optionally) NUL terminated string and      |
//|   StdInp must be the length of that string, excluding the terminating NUL byte.                             |
//| * If either StdInp, Process->StdOut or Process->StdErr is non-NULL, the corresponding pipe parameters       |
//|   must contain descriptors to already open pipes.                                                           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostDuplicatePipes__(struct BifrostProcess *Process, struct BifrostSlice *StdInp, struct BifrostPipe *Pipe) {
	if (StdInp != NULL) {
		int RetVal = (dup2(Pipe->Inp[BIFROST_PIPE_RDEND], STDIN_FILENO) == -1) ? -errno : 0;

		(void)close(Pipe->Inp[BIFROST_PIPE_RDEND]);
		(void)close(Pipe->Inp[BIFROST_PIPE_WREND]);

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdOut != NULL) {
		int RetVal = (dup2(Pipe->Out[BIFROST_PIPE_WREND], STDOUT_FILENO) == -1) ? -errno : 0;

		(void)close(Pipe->Out[BIFROST_PIPE_RDEND]);
		(void)close(Pipe->Out[BIFROST_PIPE_WREND]);

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdErr != NULL) {
		int RetVal = (dup2(Pipe->Err[BIFROST_PIPE_WREND], STDERR_FILENO) == -1) ? -errno : 0;

		(void)close(Pipe->Err[BIFROST_PIPE_RDEND]);
		(void)close(Pipe->Err[BIFROST_PIPE_WREND]);

		if (RetVal < 0) {
			return RetVal;
		}
	}

	return 0;
}

//+=============================================================================================================+
//| Creates an Argv string array from the provided Command.                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Command is the string containing the command line arguments to parse.                                     |
//| * Array is the BifrostArray structure to store the parsed commands into.                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Array, Command must be non-NULL pointers.                                                                 |
//| * Command must be a non-empty, NUL terminated string.                                                       |
//| * Array must be zero initialized before calling this function.                                              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostParseCommand__(struct BifrostArray *Array, const char *Command) {
	struct BifrostMutSlice Slice = { 0 };
	{
		while (Command[0] != '\0' && isspace((unsigned char)Command[0]) != 0) {
			Command += 1;
		}

		if (Command[0] == '\0') {
			return -EINVAL;
		}

		if ((Slice.Ptr = strdup(Command)) == NULL) {
			return -errno;
		}

		Slice.Len = strlen(Command);
	};

	// Search through, Slice.Ptr, splitting by whitespace. This will inevitably lead to overallocation,
	// but that's fine in this context. Doing the actual parsing and allocating based on that would be
	// too expensive.
	for (size_t Cursor = 0; Cursor < Slice.Len + 1; Cursor += 1) {
		if (Slice.Ptr[Cursor] == ' ' || Cursor == Slice.Len) {
			Array->Len += 1;
		}
	}

	int RetVal = BifrostMalloc((void **)&Array->Ptr, &Array->Cap, sizeof(*Array->Ptr), Array->Len + 1, 0);

	if (RetVal < 0) {
		BifrostFree(Slice.Ptr, Slice.Len + 1, sizeof(*Slice.Ptr), BIFROST_MEM_ERASE);
		return RetVal;
	}

	Array->Len = 0;
	struct BifrostMutSlice Token = { 0 };

	for (size_t Cursor = 0; Cursor < Slice.Len + 1; Cursor += 1) {
		if (Slice.Ptr[Cursor] != ' ' && Cursor != Slice.Len) {
			Token.Len += 1;
			continue;
		}

		if (Token.Len == 0) {
			continue;
		}

		Token.Ptr = &Slice.Ptr[Cursor - Token.Len];

		for (size_t Index = 0; Index < Token.Len; Index += 1) {
			if (Token.Ptr[Index] != '\'' && Token.Ptr[Index] != '"') {
				continue;
			}

			char Quote = Token.Ptr[Index];
			size_t Rem = Slice.Len - Cursor + Token.Len;

			for (size_t Index__ = Index + 1, Seen = 0; Index__ < Rem; Index__ += 1) {
				if (Token.Ptr[Index__] != Quote) {
					continue;
				}

				// A matching quote was found, but it's the start of a subquote.
				if (Index__ + 1 < Rem && (Seen != 0 || Token.Ptr[Index__ + 1] != ' ')) {
					Seen += 1;
					continue;
				}

				// Index__ will always be >= Token.Len because of the check above.
				Cursor += (Index__ - Token.Len);

				// Remove the leading and ending quotes.
				if ((Token.Len = Index__ - 1) != 0) {
					(void)memmove(&Token.Ptr[Index], &Token.Ptr[Index + 1], Token.Len - Index);
				}

				break;
			}

			break;
		}

		Token.Ptr[Token.Len] = '\0';
		Token.Len = 0;

		Array->Ptr[Array->Len] = Token.Ptr;
		Array->Len += 1;
	}

	if (Array->Len >= INT_MAX) {
		BifrostFree(Array->Ptr, Array->Cap, sizeof(*Array->Ptr), 0);
		BifrostFree(Slice.Ptr, Slice.Len + 1, sizeof(*Slice.Ptr), BIFROST_MEM_ERASE);
		return -E2BIG;
	}

	Array->Ptr[Array->Len] = NULL;
	return 0;
}

//+=============================================================================================================+
//| Reads and writes data to and from the child process as needed.                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the pointer to the BifrostProcess structure containing the execution context of the child      |
//|   process. Process->StdOut and Process->StdErr can be passed as NULL if the contents of the standard        |
//|   output and standard error of the child process are not needed.                                            |
//| * StdInp is the pointer to the BifrostSlice structure containing the arguments to pass to the standard      |
//|   input of the child process. This parameter can be NULL if interaction with the standard input stream      |
//|   is not needed.                                                                                            |
//| * Pipe is the pointer to the BifrostPipe structure containing the standard streams of the child process.    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Pipe must be non-NULL pointers.                                                                  |
//| * Per the requirements of BifrostRealloc(), (Process->Length + 1) must be < (PTRDIFF_MAX - 1).              |
//| * If StdInp is non-NULL, StdInp->Ptr must refer to a non-empty, (optionally) NUL terminated string and      |
//|   StdInp must be the length of that string, excluding the terminating NUL byte.                             |
//| * If either StdInp, Process->StdOut or Process->StdErr is non-NULL, the corresponding pipe parameters       |
//|   must contain descriptors to already opened and duplicated pipes.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostProcessStream__(struct BifrostProcess *Process, struct BifrostSlice *StdInp, struct BifrostPipe *Pipe) {
	if (StdInp != NULL) {
		(void)close(Pipe->Inp[BIFROST_PIPE_RDEND]);
		int RetVal = BifrostWrite(*StdInp, Pipe->Inp[BIFROST_PIPE_WREND], 0);

		(void)close(Pipe->Inp[BIFROST_PIPE_WREND]);
		Pipe->Inp[BIFROST_PIPE_WREND] = Pipe->Inp[BIFROST_PIPE_RDEND] = -1;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdOut != NULL) {
		(void)close(Pipe->Out[BIFROST_PIPE_WREND]);
		int RetVal = BifrostRead(Process->StdOut, Process->Length, Pipe->Out[BIFROST_PIPE_RDEND], 0);

		(void)close(Pipe->Out[BIFROST_PIPE_RDEND]);
		Pipe->Out[BIFROST_PIPE_WREND] = Pipe->Out[BIFROST_PIPE_RDEND] = -1;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (Process->StdErr != NULL) {
		(void)close(Pipe->Err[BIFROST_PIPE_WREND]);
		int RetVal = BifrostRead(Process->StdErr, Process->Length, Pipe->Err[BIFROST_PIPE_RDEND], 0);

		(void)close(Pipe->Err[BIFROST_PIPE_RDEND]);
		Pipe->Err[BIFROST_PIPE_WREND] = Pipe->Err[BIFROST_PIPE_RDEND] = -1;

		if (RetVal < 0) {
			return RetVal;
		}
	}

	return 0;
}

//+=============================================================================================================+
//| Closes all the pipes opened by BifrostExec() and returns the provided error code.                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Pipe is the BifrostPipe structure containing the standard streams of the child process.                   |
//| * RetVal is the value to return from this function.                                                         |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Pipe.Inp, Pipe.Out, Pipe.Err must either contain descriptors to open pipes or -1.                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for RetVal.                                           |
//+=============================================================================================================+
static int BifrostExitExec__(struct BifrostPipe Pipe, int RetVal) {
	for (size_t Index = 0; Index < 2; Index += 1) {
		if (Pipe.Inp[Index] != -1) {
			(void)close(Pipe.Inp[Index]);
		}

		if (Pipe.Out[Index] != -1) {
			(void)close(Pipe.Out[Index]);
		}

		if (Pipe.Err[Index] != -1) {
			(void)close(Pipe.Err[Index]);
		}
	}

	return RetVal;
}

//+=============================================================================================================+
//| Executes Command as a child process, waits for it to finish and collects the results of its standard        |
//| output stream, standard error stream and exit code. Note that this function will NUL terminate              |
//| Process->StdOut->Ptr and Process->StdErr->Ptr, if the leading structure (StdOut, StdErr) is non-NULL        |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the pointer to the BifrostProcess structure containing the execution context of the child      |
//|   process. Process->StdOut and Process->StdErr can be passed as NULL if the contents of the standard        |
//|   output and standard error of the child process are not needed.                                            |
//| * Command is the program to run / execute in the child process.                                             |
//| * StdInp is the pointer to the BifrostSlice structure containing the arguments to pass to the standard      |
//|   input of the child process. This parameter can be NULL if interaction with the standard input stream      |
//|   is not needed.                                                                                            |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Command must be non-NULL pointers.                                                               |
//| * Per the requirements of BifrostRealloc(), (Process->Length + 1) must be < (PTRDIFF_MAX - 1).              |
//| * Command must be a non-empty, NUL terminated string.                                                       |
//| * If StdInp is non-NULL, StdInp->Ptr must refer to a non-empty, (optionally) NUL terminated string and      |
//|   StdInp must be the length of that string, excluding the terminating NUL byte.                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostExec(struct BifrostProcess *Process, const char *Command, struct BifrostSlice *StdInp) {
	struct BifrostPipe Pipe = { .Out = { -1, -1 }, .Err = { -1, -1 }, .Inp = { -1, -1 } };

	if ((StdInp != NULL && pipe(Pipe.Inp) == -1) || (Process->StdOut != NULL && pipe(Pipe.Out) == -1) || (Process->StdErr != NULL && pipe(Pipe.Err) == -1)) {
		return BifrostExitExec__(Pipe, -errno);
	}

	pid_t ChildPid = fork();

	if (ChildPid == -1) {
		return BifrostExitExec__(Pipe, -errno);
	}

	if (ChildPid == 0) {
		int RetVal = BifrostDuplicatePipes__(Process, StdInp, &Pipe);

		if (RetVal < 0) {
			exit(RetVal);
		}

		struct BifrostArray Array = { 0 };

		if ((RetVal = BifrostParseCommand__(&Array, Command)) < 0) {
			exit(RetVal);
		}

		extern char **environ;

		if (execve(Array.Ptr[0], Array.Ptr, environ) == -1) {
			exit(-errno);
		}
	}

	int RetVal = BifrostProcessStream__(Process, StdInp, &Pipe);

	if (RetVal == 0 && waitpid(ChildPid, &Process->RetVal, 0) == -1) {
		RetVal = -errno;
	}

	if (RetVal == 0 && WIFEXITED(Process->RetVal) == 1 && (Process->RetVal = (signed char)WEXITSTATUS(Process->RetVal)) < 0) {
		RetVal = Process->RetVal;
	}

	return BifrostExitExec__(Pipe, RetVal);
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif
