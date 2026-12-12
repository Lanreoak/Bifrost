//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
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

#if !defined (_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#include <errno.h>
#include <fcntl.h>
#include <string.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

struct TestArg {
	const char *DirPath;
	const char *InpPath;
	const char *OutPath;
	int Error;
	unsigned int Padding__;
};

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

static int Test__(struct BifrostHeap Heap[static TEST_HEAP_MAX], struct TestArg Arg) {
	int DirFd = AT_FDCWD;

	if (Arg.DirPath != NULL) {
		DirFd = BifrostOpenat(&Heap[0], AT_FDCWD, Arg.DirPath, O_RDONLY | O_DIRECTORY, 0);

		if (DirFd < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: Failed to open `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Result.                                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tErrNum: `%03d', Description: `%s'\n", Arg.DirPath, -DirFd, strerror(-DirFd)
			);
			return -1;
		}
	}

	int Error = BifrostClose(BifrostReadlinkat(&Heap[1], DirFd, Arg.InpPath), 1, DirFd);

	if (Error != Arg.Error) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to resolve `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", Arg.InpPath, -Error, strerror(-Error)
		);
		return -1;
	}

	if (Error < 0) {
		goto ExitFunction;
	}

	if (strcmp(Heap[1].Ptr, Arg.OutPath) != 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to resolve `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tPath: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tPath: `%s'\n", Arg.InpPath, Arg.OutPath, Heap[1].Ptr
		);
		return -1;
	}

ExitFunction:
	(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: `%s'\n", Arg.InpPath);
	return 0;
}

static void RunTest__(struct BifrostHeap Heap[static TEST_HEAP_MAX]) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running BifrostReadlinkat() tests.                                                                            |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.DirPath = NULL,
			.InpPath = "",
			.OutPath = NULL,
			.Error = -EINVAL,
		},
		{
			.DirPath = NULL,
			.InpPath = NULL,
			.OutPath = NULL,
			.Error = -EINVAL,
		},
		{
			.DirPath = NULL,
			.InpPath = "    ",
			.OutPath = NULL,
			.Error = -ENOENT,
		},
		{
			.DirPath = NULL,
			.InpPath = "/bin",
			.OutPath = "usr/bin",
			.Error = 0,
		},
		{
			.DirPath = "/",
			.InpPath = "bin",
			.OutPath = "usr/bin",
			.Error = 0,
		},
		{
			.DirPath = ".",
			.InpPath = "",
			.OutPath = NULL,
			.Error = -EINVAL,
		},
		{
			.DirPath = ".",
			.InpPath = NULL,
			.OutPath = NULL,
			.Error = -EINVAL,
		},
		{
			.DirPath = ".",
			.InpPath = "    ",
			.OutPath = NULL,
			.Error = -ENOENT,
		},
		{
			.DirPath = "//",
			.InpPath = "/bin",
			.OutPath = "usr/bin",
			.Error = 0,
		},
		{
			.DirPath = "//",
			.InpPath = "bin",
			.OutPath = "usr/bin",
			.Error = 0,
		},
		{
			.DirPath = NULL,
			.InpPath = "//bin",
			.OutPath = "usr/bin",
			.Error = 0,
		},
		{
			.DirPath = "//",
			.InpPath = "bin/bash",
			.OutPath = "usr/bin/bash",
			.Error = -EINVAL,
		},
	};

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		(void)Test__(Heap, Args[Index]);
	}
}

int main(void) {
	RunTest__(TestHeap);

	for (size_t Index = 0; Index < TEST_HEAP_MAX; Index += 1) {
		BifrostFree(TestHeap[Index].Ptr, TestHeap[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
