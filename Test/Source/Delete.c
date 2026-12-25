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
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))
#define TEST_FILE "Test/Utils/LongPath"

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
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
};

static int Test__(struct BifrostHeap Heap[static TEST_HEAP_MAX], struct TestArg Arg) {
	int DirFd = AT_FDCWD;
	int Error = 0;

	if (Arg.IsFile == 1) {
		Error = BifrostDirname(&Heap[1], Arg.Path, NULL);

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

		Error = BifrostCreateDir(&Heap[0], AT_FDCWD, Heap[1].Ptr, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH, BIFROST_PATH_CREATEALL);

		if (Error >= 0) {
			DirFd = BifrostClose(Error, 1, BifrostOpen(&Heap[0], AT_FDCWD, Arg.Path, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR));
		}
	}
	else {
		Error = BifrostCreateDir(&Heap[0], AT_FDCWD, Arg.Path, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH, BIFROST_PATH_CREATEALL);
		(void)BifrostClose(0, 1, Error);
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
		return BifrostClose(-1, 1, DirFd);
	}

	if (DirFd == AT_FDCWD) {
		Error = BifrostFlatten(&Heap[1], Arg.Path, NULL);
	}
	else {
		Error = BifrostBasename(&Heap[1], Arg.Path, NULL);
	}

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
		return BifrostClose(-1, 1, DirFd);
	}

	Error = BifrostDelete(&Heap[0], DirFd, Heap[1].Ptr, Arg.Flag);

	if (Error != Arg.Error) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to delete `%s'\n"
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
		"| Running BifrostDelete() tests.                                                                                |\n"
		"+===============================================================================================================+\n"
	);

	int Error = BifrostOpen(&Heap[0], AT_FDCWD, TEST_FILE, O_RDONLY, 0);

	if (Error < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to open `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", TEST_FILE, -Error, strerror(-Error)
		);
		return;
	}

	Error = BifrostClose(BifrostRead(&Heap[2], 0, Error, BIFROST_IO_SIZEHINT), 1, Error);

	if (Error < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to read from `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", TEST_FILE, -Error, strerror(-Error)
		);
		return;
	}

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
			.Flag = BIFROST_PATH_DELETEALL,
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
			.Flag = BIFROST_PATH_DELETEALL,
			.Error = 0,
		},
		{
			.Path = "A",
			.IsFile = 1,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = Heap[2].Ptr,
			.IsFile = 1,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "DeleteTestPath",
			.IsFile = 0,
			.Flag = BIFROST_PATH_DELETEALL,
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
