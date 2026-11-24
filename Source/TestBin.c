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
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

//+=============================================================================================================+
//| Flattens the Argv array into a single string and stores it in Heap.                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the flatten string into. Heap must be passed in as a non-NULL pointer and Heap->Cap   |
//|   must be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed   |
//|   by the caller.                                                                                            |
//|                                                                                                             |
//| - Argv:                                                                                                     |
//|   The command line of the executed program. Argv must be passed in as a non-NULL pointer to a NULL          |
//|   terminated array of NUL terminated strings.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
static void BifrostArgvString__(struct BifrostHeap *Heap, char *Argv[]) {
	int Error = 0;

	for (size_t Index = 0; Argv[Index] != NULL; Index += 1) {
		Error = BifrostHeapAppend(Heap, "%s%s", Argv[Index], (Argv[Index + 1] == NULL) ? "" : " ");

		if (Error < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "Failed to flatten Argv array: %s\n", strerror(-Error));
			abort();
		}
	}
}

//+=============================================================================================================+
//| Executes the specified program as a child process, waits for it to finish then collects and compares the    |
//| results of its standard streams and exit code with the specified values.                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - Argv:                                                                                                     |
//|   The command line of the program to execute. Argv must be passed in as a non-NULL pointer to a NULL        |
//|   terminated array of NUL terminated strings. Argv[0] must contain an absolute filepath.                    |
//|                                                                                                             |
//| - Envp:                                                                                                     |
//|   The environment of the program to execute. If Envp is passed in as NULL, the environment of the parent    |
//|   process will be inherited by the child process. If Envp is non-NULL, it must refer to a NULL terminated   |
//|   array of NUL terminated strings in the form 'NAME=CONTENT'.                                               |
//|                                                                                                             |
//| - Cwd:                                                                                                      |
//|   The current working directory of the program to execute. If Cwd is passed in as NULL, the current         |
//|   working directory of the parent process will be inherited by the child process. If Cwd is non-NULL,       |
//|   it must refer to a non-empty, NUL terminated string.                                                      |
//|                                                                                                             |
//| - InpPtr:                                                                                                   |
//|   The argument to pass to the standard input of the spawned child process. InpPtr must be passed in as      |
//|   a non-NULL pointer to a NUL terminated string.                                                            |
//|                                                                                                             |
//| - ExpErr:                                                                                                   |
//|   The result expected from the standard error stream of the spawned child process. ExpErr must be passed    |
//|   in as a non-NULL pointer to a NUL terminated string.                                                      |
//|                                                                                                             |
//| - ExpOut:                                                                                                   |
//|   The result expected from the standard output stream of the spawned child process. ExpOut must be passed   |
//|   in as a non-NULL pointer to a NUL terminated string.                                                      |
//|                                                                                                             |
//| - ExpRet:                                                                                                   |
//|   The exit code expected from the spawned child process.                                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value. Invalid function parameters or execution failures will cause this        |
//| function to abort(3).                                                                                       |
//+=============================================================================================================+
void BifrostTestBin(struct BifrostHeap *Heap, char *Argv[], char *Envp[], const char *Cwd, const char *InpPtr, const char *ExpErr, const char *ExpOut, int ExpRet) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX) {
		(void)fprintf(stderr, "Invalid Heap structure provided to BifrostTestBin()\n");
		abort();
	}

	if (Argv == NULL || Argv[0] == NULL || Argv[0][0] != BIFROST_PATHSEP[0]) {
		(void)fprintf(stderr, "Invalid Argv array provided to BifrostTestBin()\n");
		abort();
	}

	if (Cwd != NULL && Cwd[0] == '\0') {
		(void)fprintf(stderr, "Invalid current working directory provided to BifrostTestBin()\n");
		abort();
	}

	if (InpPtr == NULL || ExpErr == NULL || ExpOut == NULL) {
		(void)fprintf(stderr, "Invalid standard stream result provided to BifrostTestBin()\n");
		abort();
	}

	struct BifrostStdio Stdinp = { .Flag = BIFROST_STDIO_ASPIPE };
	struct BifrostStdio Stderr = { .Flag = BIFROST_STDIO_ASPIPE };
	struct BifrostStdio Stdout = { .Flag = BIFROST_STDIO_ASPIPE };

	int Pid = BifrostProcInit(Argv, Envp, Cwd, &Stdinp, &Stderr, &Stdout);

	if (Pid < 0) {
		(void)fprintf(stderr,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Child process failed to spawn.                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%d', Description: '%s'\n", (BifrostArgvString__((Heap->Len = 0, Heap), Argv), Heap->Ptr), -Pid, strerror(-Pid)
		);
		abort();
	}

	int Error = 0;

	for (/* (*. * ) */; (Error = BifrostWrite(InpPtr, strlen(InpPtr), Stdinp.File, 0)) < 0; /* ( * .*) */) {
		if (Error != -EAGAIN && Error != -EWOULDBLOCK) {
			(void)fprintf(stderr,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to write into child process standard input.                                                    |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: '%d', Description: '%s'\n", (BifrostArgvString__((Heap->Len = 0, Heap), Argv), Heap->Ptr), -Error, strerror(-Error)
			);
			abort();
		}
	}

	{
		for (Heap->Len = 0; (Error = BifrostRead(Heap, 0, Stderr.File, 0)) < 0; /* ( * .*) */) {
			if (Error != -EAGAIN && Error != -EWOULDBLOCK) {
				(void)fprintf(stderr,
					"[-] TEST FAILED: '%s'\n"
					"\t+=======================================================================================================+\n"
					"\t| Failed to read from child process standard error.                                                     |\n"
					"\t+=======================================================================================================+\n"
					"\tError code: '%d', Description: '%s'\n", (BifrostArgvString__((Heap->Len = 0, Heap), Argv), Heap->Ptr), -Error, strerror(-Error)
				);
				abort();
			}
		}

		struct BifrostSlice Slice = { .Ptr = (char *)ExpErr, .Len = strlen(ExpErr) };

		if (Slice.Len != Heap->Len || memcmp(Heap->Ptr, Slice.Ptr, Heap->Len) != 0) {
			size_t OldLen = Heap->Len; BifrostArgvString__(Heap, Argv);

			(void)fprintf(stderr,
				"[-] TEST FAILED: '%.*s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected standard error.                                                                              |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual standard error.                                                                                |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%.*s'\n", (int)(Heap->Len - OldLen), &Heap->Ptr[OldLen], Slice.Len, Slice.Ptr, OldLen, (int)OldLen, Heap->Ptr
			);
			return;
		}
	}

	{
		for (Heap->Len = 0; (Error = BifrostRead(Heap, 0, Stdout.File, 0)) < 0; /* ( * .*) */) {
			if (Error != -EAGAIN && Error != -EWOULDBLOCK) {
				(void)fprintf(stderr,
					"[-] TEST FAILED: '%s'\n"
					"\t+=======================================================================================================+\n"
					"\t| Failed to read from child process standard output.                                                    |\n"
					"\t+=======================================================================================================+\n"
					"\tError code: '%d', Description: '%s'\n", (BifrostArgvString__((Heap->Len = 0, Heap), Argv), Heap->Ptr), -Error, strerror(-Error)
				);
				abort();
			}
		}

		struct BifrostSlice Slice = { .Ptr = (char *)ExpOut, .Len = strlen(ExpOut) };

		if (Slice.Len != Heap->Len || memcmp(Heap->Ptr, Slice.Ptr, Heap->Len) != 0) {
			size_t OldLen = Heap->Len; BifrostArgvString__(Heap, Argv);

			(void)fprintf(stderr,
				"[-] TEST FAILED: '%.*s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected standard output.                                                                             |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual standard output.                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%.*s'\n", (int)(Heap->Len - OldLen), &Heap->Ptr[OldLen], Slice.Len, Slice.Ptr, OldLen, (int)OldLen, Heap->Ptr
			);
			return;
		}
	}

	Error = BifrostProcWait(Pid);

	if (Error < 0) {
		(void)fprintf(stderr,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to wait for child process.                                                                     |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%d', Description: '%s'\n", (BifrostArgvString__((Heap->Len = 0, Heap), Argv), Heap->Ptr), -Error, strerror(-Error)
		);
		abort();
	}

	(void)close(Stdinp.File);
	(void)close(Stderr.File);
	(void)close(Stdout.File);

	if (Error != ExpRet) {
		(void)fprintf(stderr,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected exit code.                                                                                   |\n"
			"\t+=======================================================================================================+\n"
			"\t%d\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual exit code.                                                                                     |\n"
			"\t+=======================================================================================================+\n"
			"\t%d\n", (BifrostArgvString__((Heap->Len = 0, Heap), Argv), Heap->Ptr), ExpRet, Error
		);
		return;
	}

	(void)fprintf(stderr, "[+] TEST PASSED: '%s'\n", (BifrostArgvString__((Heap->Len = 0, Heap), Argv), Heap->Ptr));
}
