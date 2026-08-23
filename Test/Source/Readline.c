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
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
	#define BIN "./Build/Utils/Readline.exe"
	#define TAIL "\r\n"
#else
	#define BIN "./Build/Utils/Readline"
	#define TAIL "\n"
#endif

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BIFROST_IO_READLINE tests.                                                                            |\n"
		"+===============================================================================================================+\n"
	);

	//+=============================================================================================================+
	//| Earthworm... |> Readline.                                                                                   |
	//+=============================================================================================================+
	long long int Pid = 0;

	int StdInp = -1;
	int StdErr = -1;
	int StdOut = -1;

	int Error = BifrostProcInit((char *[]) { BIN, NULL }, NULL, NULL, &StdInp, &StdErr, &StdOut, &Pid);

	if (Error < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Child process failed to spawn.                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%d', Description: '%s'\n", BIN, -Error, strerror(-Error)
		);
		abort();
	}

	struct BifrostSlice Slice = { 0 };

#if defined (_WIN32)
	char *Message[] = { "Earthworm" TAIL, "like" TAIL, "hiding" TAIL, "in" TAIL, "the" TAIL, "dirt" TAIL, "exit" TAIL };
#else
	char *Message[] = { "Earthworm", "like" TAIL, "hiding" TAIL, "in", "the" TAIL, "dirt" TAIL, "exit" };
#endif

	for (size_t Index = 0; Index < sizeof(Message) / sizeof(Message[0]); Index += 1) {
		Slice.Ptr = Message[Index], Slice.Len = strlen(Slice.Ptr);

	TryWriteAgain:
		Error = BifrostWrite(Slice.Ptr, Slice.Len, StdInp, 0);

		if (Error == -EAGAIN || Error == -EWOULDBLOCK) {
			goto TryWriteAgain;
		}

		if (Error < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to write to child process standard input.                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: '%d', Description: '%s'\n", BIN, -Error, strerror(-Error)
			);
			abort();
		}

		Heap->Len = 0;

	TryReadAgain:
	#if defined (_WIN32)
		Error = BifrostRead(Heap, Slice.Len, StdOut, 0);
	#else
		Error = BifrostRead(Heap, 0, StdOut, 0);
	#endif

		if (Error < 0) {
			if (Error != -EAGAIN && Error != -EWOULDBLOCK) {
				(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
					"[-] TEST FAILED: '%s'\n"
					"\t+=======================================================================================================+\n"
					"\t| Failed to read from child process standard output.                                                    |\n"
					"\t+=======================================================================================================+\n"
					"\tError code: '%d', Description: '%s'\n", BIN, -Error, strerror(-Error)
				);
				abort();
			}

			if (Heap->Len == 0) {
				goto TryReadAgain;
			}
		}

		if (Heap->Len != Slice.Len || memcmp(Slice.Ptr, Heap->Ptr, Slice.Len) != 0) {
			(void)fprintf(stderr,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected standard output.                                                                             |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual standard output.                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%s'\n", BIN, Slice.Len, Slice.Ptr, Heap->Len, Heap->Ptr
			);
			abort();
		}
	}

	Error = BifrostProcWait(Pid);

	(void)close(StdInp);
	(void)close(StdErr);
	(void)close(StdOut);

	if (Error < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to wait for child process.                                                                     |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%d', Description: '%s'\n", BIN, -Error, strerror(-Error)
		);
		abort();
	}

	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: '%s'\n", BIN);
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}
