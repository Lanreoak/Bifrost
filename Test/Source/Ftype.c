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

#if !defined (_GNU_SOURCE)
	#define _GNU_SOURCE (1)
#endif

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

struct TestArg {
	const char *Path;
	const char *Type;
	int Flag;
	int Padding__;
};

struct BifrostHeap TestHeap[] = {
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
};

static int TestFtype__(struct BifrostHeap Heap[static TEST_HEAP_MAX], struct TestArg Arg) {
	int Error = BifrostOpen(&Heap[0], Arg.Path, Arg.Flag, 0);
	struct stat Stat = { 0 };

	if (Error >= 0) {
		Error = BifrostClose((fstat(Error, &Stat) < 0) ? -errno : 0, 1, Error);
	}

	if (Error < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to stat `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", Arg.Path, -Error, strerror(-Error)
		);
		return -1;
	}

	const char *Type = BifrostFtype((int)Stat.st_mode);

	if (strcmp(Arg.Type, Type) != 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Filetype mismatch for `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tType: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tType: `%s'\n", Arg.Path, Arg.Type, Type
		);
		return -1;
	}

	(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: `%s'\n", Arg.Path);
	return 0;
}

static void RunTest__(struct BifrostHeap Heap[static TEST_HEAP_MAX]) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running BifrostFtype() tests.                                                                                 |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.Path = "/bin",
			.Type = "symbolic link",
			.Flag = O_RDONLY | O_PATH | O_NOFOLLOW,
		},
		{
			.Path = "/bin",
			.Type = "directory",
			.Flag = O_RDONLY,
		},
		{
			.Path = "/bin/bash",
			.Type = "regular file",
			.Flag = O_RDONLY,
		},
		{
			.Path = "/dev/null",
			.Type = "character device file",
			.Flag = O_RDONLY,
		},
		{
			.Path = "/dev/sda1",
			.Type = "block device file",
			.Flag = O_RDONLY | O_PATH | O_NOFOLLOW,
		},
	};

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		(void)TestFtype__(Heap, Args[Index]);
	}
}

int main(void) {
	RunTest__(TestHeap);

	for (size_t Index = 0; Index < TEST_HEAP_MAX; Index += 1) {
		BifrostFree(TestHeap[Index].Ptr, TestHeap[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
