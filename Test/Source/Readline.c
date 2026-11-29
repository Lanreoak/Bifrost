//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
//+=============================================================================================================+
//| This file is part of Bifrost: `https://codeberg.org/Lanre/Bifrost'.                                         |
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
//| `https://www.gnu.org/licenses'.                                                                             |
//+=============================================================================================================+

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))
#define TAIL "\n"

struct BifrostHeap TestHeap[] = {
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
};

static void RunTest__(struct BifrostHeap Heap[static TEST_HEAP_MAX]) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running BIFROST_IO_READLINE tests.                                                                            |\n"
		"+===============================================================================================================+\n"
	);

	const char *Program = "ReadlineTest";
	int Error = BifrostExecPath(&Heap[0]);

	if (Error < 0) {
		(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "Failed to resolve current executable filepath: %s.\n", strerror(-Error));
		return;
	}

	Error = BifrostDirname(&Heap[1], Heap[0].Ptr);

	if (Error < 0) {
		(void)BifrostHeapWrite(&Heap[1], STDERR_FILENO, 0, "Failed to extract `%s' basename: %s.\n", Heap[0].Ptr, strerror(-Error));
		return;
	}

	Error = BifrostHeapAppend(&Heap[1], "%s%s", (Heap[1].Ptr[Heap[1].Len - 1] == BIFROST_PATHSEP[0]) ? "" : BIFROST_PATHSEP, Program);

	if (Error < 0) {
		(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "Failed to append test executable filepath: %s.\n", strerror(-Error));
		return;
	}

	//+=============================================================================================================+
	//| Earthworm... |> ReadlineTest.                                                                               |
	//+=============================================================================================================+
	struct BifrostStdio Stdinp = { .Flag = BIFROST_STDIO_ASPIPE };
	struct BifrostStdio Stderr = { .Flag = BIFROST_STDIO_ASPIPE };
	struct BifrostStdio Stdout = { .Flag = BIFROST_STDIO_ASPIPE };

	Error = BifrostProcInit((char *[]) { Heap[1].Ptr, NULL }, NULL, NULL, &Stdinp, &Stderr, &Stdout);

	if (Error < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Child process failed to spawn.                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: `%d', Description: `%s'\n", Program, -Error, strerror(-Error)
		);
		_exit(1);
	}

	struct BifrostSlice Slice = { 0 };
	int Pid = Error;

	char *Message[] = { "Earthworm", "like" TAIL, "hiding" TAIL, "in", "the" TAIL, "dirt" TAIL, "exit" };

	for (size_t Index = 0; Index < sizeof(Message) / sizeof(Message[0]); Index += 1) {
		Slice.Ptr = Message[Index];
		Slice.Len = strlen(Slice.Ptr);

	TryWriteAgain:
		Error = BifrostWrite(Slice.Ptr, Slice.Len, Stdinp.File, 0);

		if (Error == -EAGAIN || Error == -EWOULDBLOCK) {
			goto TryWriteAgain;
		}

		if (Error < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to write to child process standard input.                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: `%d', Description: `%s'\n", Program, -Error, strerror(-Error)
			);
			_exit(1);
		}

		Heap[1].Len = 0;

	TryReadAgain:
		Error = BifrostRead(&Heap[1], 0, Stdout.File, 0);

		if (Error < 0) {
			if (Error != -EAGAIN && Error != -EWOULDBLOCK) {
				(void)BifrostHeapWrite(
					&Heap[0],
					STDERR_FILENO,
					0,
					"[-] TEST FAILED: `%s'\n"
					"\t+=======================================================================================================+\n"
					"\t| Failed to read from child process standard output.                                                    |\n"
					"\t+=======================================================================================================+\n"
					"\tError code: `%d', Description: `%s'\n", Program, -Error, strerror(-Error)
				);
				_exit(1);
			}

			if (Heap[1].Len == 0) {
				goto TryReadAgain;
			}
		}

		if (Heap[1].Len != Slice.Len || memcmp(Slice.Ptr, Heap[1].Ptr, Slice.Len) != 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected standard output.                                                                             |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: `%zu', Ptr: `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual standard output.                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: `%zu', Ptr: `%s'\n", Program, Slice.Len, Slice.Ptr, Heap[1].Len, Heap[1].Ptr
			);
			_exit(1);
		}
	}

	Error = BifrostClose(BifrostProcWait(Pid), 3, Stdinp.File, Stderr.File, Stdout.File);

	if (Error < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to wait for child process.                                                                     |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: `%d', Description: `%s'\n", Program, -Error, strerror(-Error)
		);
		_exit(1);
	}

	(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: `%s'\n", Program);
}

int main(void) {
	RunTest__(TestHeap);

	for (size_t Index = 0; Index < TEST_HEAP_MAX; Index += 1) {
		BifrostFree(TestHeap[Index].Ptr, TestHeap[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
