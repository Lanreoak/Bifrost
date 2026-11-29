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
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

struct TestArg {
	const char *Path;
	short int IsFile;
	unsigned short int Flag;
	int Error;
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
	int Error = 0;

	if (Arg.IsFile == 1) {
		Error = BifrostDirname(&Heap[1], Arg.Path);

		if (Error < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: Failed to resolve `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Result.                                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tErrNum: `%03d', Description: `%s'\n", Arg.Path, -Error, strerror(-Error)
			);
			return -1;
		}

		Error = BifrostCreateDir(&Heap[0], Heap[1].Ptr, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH, BIFROST_PATH_CREATEALL);

		if (Error == 0 || Error == -EEXIST) {
			Error = BifrostOpen(&Heap[0], Arg.Path, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
			(void)BifrostClose(0, 1, Error);
		}
	}
	else {
		Error = BifrostCreateDir(&Heap[0], Arg.Path, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH, BIFROST_PATH_CREATEALL);
	}

	if (Error < 0 && Error != -EEXIST) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to create `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", Arg.Path, -Error, strerror(-Error)
		);
		return -1;
	}

	Error = BifrostRemove(&Heap[0], Arg.Path, Arg.Flag);

	if (Error != Arg.Error) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to remove `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", Arg.Path, -Arg.Error, strerror(-Arg.Error), -Error, strerror(-Error)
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
		"| Running BifrostRemove() tests.                                                                                |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.Path = "Does/Not/Exist",
			.IsFile = 0,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "Does/Not/Exist/At/All/",
			.IsFile = 0,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "Does",
			.IsFile = 0,
			.Flag = 0,
			.Error = -ENOTEMPTY,
		},
		{
			.Path = "Does",
			.IsFile = 0,
			.Flag = BIFROST_PATH_REMOVEALL,
			.Error = 0,
		},
		{
			.Path = "Does/Not/Exist",
			.IsFile = 1,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "Does",
			.IsFile = 0,
			.Flag = 0,
			.Error = -ENOTEMPTY,
		},
		{
			.Path = "Does/Not/Exist/Yet",
			.IsFile = 1,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "Does",
			.IsFile = 0,
			.Flag = BIFROST_PATH_REMOVEALL,
			.Error = 0,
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
