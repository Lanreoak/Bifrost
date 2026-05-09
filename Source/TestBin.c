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
#include <string.h>
#include <stdlib.h>

//+=============================================================================================================+
//| Executes the specified program as a child process, waits for it to finish then collects and compares the    |
//| results of its standard streams and exit code with the specified values.                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Argv is the command line of the program to execute.                                                       |
//| * InpPtr is the argument to pass to the standard input of the child process.                                |
//| * ExpErr is the result expected from the standard error stream of the child process.                        |
//| * ExpOut is the result expected from the standard output stream of the child process.                       |
//| * ExpRet is the exit code expected from the child process.                                                  |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Argv, InpPtr, ExpErr, ExpOut must be passed in as non-NULL pointers.                                |
//| * Argv must be a NULL terminated array containing NUL terminated strings.                                   |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * Test results are printed to the standard error stream of the calling process.                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
void BifrostTestBin(struct BifrostHeap *Heap, char *const Argv[], const char *InpPtr, const char *ExpErr, const char *ExpOut, int ExpRet) {
	if (Heap == NULL || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || Argv == NULL || Argv[0] == NULL || InpPtr == NULL || ExpErr == NULL || ExpOut == NULL) {
		(void)fprintf(stderr, "Invalid argument(s) provided to BifrostTestBin()\n");
		abort();
	}

	int StdInp = -1;
	int StdErr = -1;
	int StdOut = -1;

	intptr_t Pid = BifrostProcInit(Argv, &StdInp, &StdErr, &StdOut);

	if (Pid < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Child process failed to spawn.                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%d', Description: '%s'\n", Argv[0], (int)-Pid, strerror((int)-Pid)
		);
		abort();
	}

	int Error = 0;

	// Standard input.
	{
		if (InpPtr[0] != '\0') {
			while ((Error = BifrostWrite(InpPtr, strlen(InpPtr), StdInp, 0)) < 0 && (Error == -EAGAIN || Error == -EWOULDBLOCK)) {
				// Look ma. I'm looping...
			}

			if (Error < 0) {
				(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
					"[-] TEST FAILED: '%s'\n"
					"\t+=======================================================================================================+\n"
					"\t| Failed to write into child process standard input.                                                    |\n"
					"\t+=======================================================================================================+\n"
					"\tError code: '%d', Description: '%s'\n", Argv[0], -Error, strerror(-Error)
				);
				abort();
			}
		}

		(void)close(StdInp);
	}

	// Standard error.
	{
		Heap->Len = 0;

		while ((Error = BifrostRead(Heap, 0, StdErr, 0)) < 0 && (Error == -EAGAIN || Error == -EWOULDBLOCK)) {
			// Look ma, I'm still looping...
		}

		if (Error < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to read from child process standard error.                                                     |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: '%d', Description: '%s'\n", Argv[0], -Error, strerror(-Error)
			);
			abort();
		}

		(void)close(StdErr);

		if ((ExpErr[0] == '\0' && Heap->Len != 0) || (ExpErr[0] != '\0' && strcmp(ExpErr, Heap->Ptr) != 0)) {
			(void)fprintf(stderr,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected standard error.                                                                              |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual standard error.                                                                                |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%s'\n", Argv[0], strlen(ExpErr), ExpErr, Heap->Len, Heap->Ptr
			);
			return;
		}
	}

	// Standard output.
	{
		Heap->Len = 0;

		while ((Error = BifrostRead(Heap, 0, StdOut, 0)) < 0 && (Error == -EAGAIN || Error == -EWOULDBLOCK)) {
			// Sigh. I'm still looping...
		}

		if (Error < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to read from child process standard output.                                                    |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: '%d', Description: '%s'\n", Argv[0], -Error, strerror(-Error)
			);
			abort();
		}

		(void)close(StdOut);

		if ((ExpOut[0] == '\0' && Heap->Len != 0) || (ExpOut[0] != '\0' && strcmp(ExpOut, Heap->Ptr) != 0)) {
			(void)fprintf(stderr,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected standard output.                                                                             |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual standard output.                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%s'\n", Argv[0], strlen(ExpOut), ExpOut, Heap->Len, Heap->Ptr
			);
			return;
		}
	}

	if ((Error = BifrostProcWait(Pid)) < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to wait for child process.                                                                     |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%d', Description: '%s'\n", Argv[0], -Error, strerror(-Error)
		);
		abort();
	}

	if (Error != ExpRet) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected exit code.                                                                                   |\n"
			"\t+=======================================================================================================+\n"
			"\t%d\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual exit code.                                                                                     |\n"
			"\t+=======================================================================================================+\n"
			"\t%d\n", Argv[0], ExpRet, Error
		);
		return;
	}

	for (size_t Index = Heap->Len = 0; Argv[Index] != NULL; Index += 1) {
		if ((Error = BifrostHeapAppend(Heap, "%s%s%s", (Index == 0) ? "[+] TEST PASSED: '" : "", Argv[Index], (Argv[Index + 1] == NULL) ? "'\n" : " ")) < 0) {
			abort();
		}

		if (Argv[Index + 1] == NULL) {
			(void)BifrostWrite(Heap->Ptr, Heap->Len, STDOUT_FILENO, 0);
		}
	}
}
