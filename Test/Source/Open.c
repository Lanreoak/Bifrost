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

#if !defined (_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

struct TestArg {
	const char *InpPath;
	const char *OutPath;
	int OpenFlag;
	int OpenMode;
	int Error;
	int Padding__;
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
	int DirFd = BifrostOpen(&Heap[0], Arg.InpPath, Arg.OpenFlag, Arg.OpenMode);

	if (DirFd < 0) {
		if (DirFd == Arg.Error) {
			goto ExitFunction;
		}

		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to open `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", Arg.InpPath, -DirFd, strerror(-DirFd)
		);
		return -1;
	}

	int Error = BifrostClose(BifrostGetPath(&Heap[1], DirFd), 1, DirFd);

	if (Error < 0) {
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
		"| Running BifrostOpen() tests.                                                                                  |\n"
		"+===============================================================================================================+\n"
	);

	int Error = BifrostExecPath(&Heap[2]);

	if (Error < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to get executable path\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", -Error, strerror(-Error)
		);
		return;
	}

	struct TestArg Args[] = {
		{
			.InpPath = "",
			.OutPath = NULL,
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = -EINVAL,
		},
		{
			.InpPath = NULL,
			.OutPath = NULL,
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = -EINVAL,
		},
		{
			.InpPath = "    ",
			.OutPath = NULL,
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = -ENOENT,
		},
		{
			.InpPath = "/bin",
			.OutPath = "/usr/bin",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "/bin////////////////////////////////////////////////////////////////////////////////",
			.OutPath = "/usr/bin",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "//bin",
			.OutPath = "/usr/bin",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "//bin/bash",
			.OutPath = "/usr/bin/bash",
			.OpenFlag = O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "//bin/bash",
			.OutPath = NULL,
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = -ENOTDIR,
		},
		{
			.InpPath = "//bin/bash/",
			.OutPath = NULL,
			.OpenFlag = O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = -ENOTDIR,
		},
		{
			.InpPath = "//",
			.OutPath = "/",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "/",
			.OutPath = "/",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "///////////",
			.OutPath = "/",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = ".",
			.OutPath = "/home/lanre/Programming/Bifrost",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "./",
			.OutPath = "/home/lanre/Programming/Bifrost",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "././",
			.OutPath = "/home/lanre/Programming/Bifrost",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "././",
			.OutPath = "/home/lanre/Programming/Bifrost",
			.OpenFlag = O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = -EISDIR,
		},
		{
			.InpPath = "./../",
			.OutPath = "/home/lanre/Programming",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "./..",
			.OutPath = "/home/lanre/Programming",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "..",
			.OutPath = "/home/lanre/Programming",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "Test",
			.OutPath = "/home/lanre/Programming/Bifrost/Test",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.InpPath = "/proc/self/exe",
			.OutPath = Heap[2].Ptr,
			.OpenFlag = O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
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
