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

#define TAIL "\n"

static void RunTest__(struct BifrostHeap Stack[]) {
	(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BIFROST_IO_READLINE tests.                                                                            |\n"
		"+===============================================================================================================+\n"
	);

	const char *Program = "ReadlineTest"; int Error = BifrostExecPath(&Stack[0]);

	if (Error < 0) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "Failed to resolve current executable filepath: %s.\n", strerror(-Error));
		return;
	}

	Error = BifrostDirname(&Stack[1], Stack[0].Ptr);

	if (Error < 0) {
		(void)BifrostHeapWrite(&Stack[1], STDERR_FILENO, 0, "Failed to extract '%s' basename: %s.\n", Stack[0].Ptr, strerror(-Error));
		return;
	}

	if (Stack[1].Ptr[Stack[1].Len - 1] == BIFROST_PATHSEP[0]) {
		Stack[1].Ptr[Stack[1].Len -= 1] = '\0';
	}

	Error = BifrostHeapAppend(&Stack[1], "%s%s", BIFROST_PATHSEP, Program);

	if (Error < 0) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "Failed to append test executable filepath: %s.\n", strerror(-Error));
		return;
	}

	//+=============================================================================================================+
	//| Earthworm... |> ReadlineTest.                                                                               |
	//+=============================================================================================================+
	struct BifrostStdio Stdinp = { .Flag = BIFROST_STDIO_ASPIPE };
	struct BifrostStdio Stderr = { .Flag = BIFROST_STDIO_ASPIPE };
	struct BifrostStdio Stdout = { .Flag = BIFROST_STDIO_ASPIPE };

	Error = BifrostProcInit((char *[]) { Stack[1].Ptr, NULL }, NULL, NULL, &Stdinp, &Stderr, &Stdout);

	if (Error < 0) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Child process failed to spawn.                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%d', Description: '%s'\n", Program, -Error, strerror(-Error)
		);
		abort();
	}

	struct BifrostSlice Slice = { 0 };
	int Pid = Error;

	char *Message[] = { "Earthworm", "like" TAIL, "hiding" TAIL, "in", "the" TAIL, "dirt" TAIL, "exit" };

	for (size_t Index = 0; Index < sizeof(Message) / sizeof(Message[0]); Index += 1) {
		Slice.Ptr = Message[Index], Slice.Len = strlen(Slice.Ptr);

	TryWriteAgain:
		Error = BifrostWrite(Slice.Ptr, Slice.Len, Stdinp.File, 0);

		if (Error == -EAGAIN || Error == -EWOULDBLOCK) {
			goto TryWriteAgain;
		}

		if (Error < 0) {
			(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to write to child process standard input.                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: '%d', Description: '%s'\n", Program, -Error, strerror(-Error)
			);
			abort();
		}

		Stack[1].Len = 0;

	TryReadAgain:
		Error = BifrostRead(&Stack[1], 0, Stdout.File, 0);

		if (Error < 0) {
			if (Error != -EAGAIN && Error != -EWOULDBLOCK) {
				(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
					"[-] TEST FAILED: '%s'\n"
					"\t+=======================================================================================================+\n"
					"\t| Failed to read from child process standard output.                                                    |\n"
					"\t+=======================================================================================================+\n"
					"\tError code: '%d', Description: '%s'\n", Program, -Error, strerror(-Error)
				);
				abort();
			}

			if (Stack[1].Len == 0) {
				goto TryReadAgain;
			}
		}

		if (Stack[1].Len != Slice.Len || memcmp(Slice.Ptr, Stack[1].Ptr, Slice.Len) != 0) {
			(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected standard output.                                                                             |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual standard output.                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Ptr: '%s'\n", Program, Slice.Len, Slice.Ptr, Stack[1].Len, Stack[1].Ptr
			);
			abort();
		}
	}

	Error = BifrostProcWait(Pid);

	(void)close(Stdinp.File);
	(void)close(Stderr.File);
	(void)close(Stdout.File);

	if (Error < 0) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to wait for child process.                                                                     |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%d', Description: '%s'\n", Program, -Error, strerror(-Error)
		);
		abort();
	}

	(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "[+] TEST PASSED: '%s'\n", Program);
}

int main(void) {
	struct BifrostHeap Stack[] = {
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

	RunTest__(Stack);

	for (size_t Index = 0; Index < sizeof(Stack) / sizeof(Stack[0]); Index += 1) {
		BifrostMemFree(Stack[Index].Ptr, Stack[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
