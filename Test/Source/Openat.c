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

#if !defined(_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#include <Bifrost.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>

struct TestArg {
	const char *DirPath;
	const char *InpPath;
	const char *OutPath;
	int OpenFlag;
	int OpenMode;
	unsigned int Flag;
	int Error;
};

static int TestOpenat__(struct BifrostHeap Stack[], struct TestArg Arg) {
	int DirFd = BifrostOpen(&Stack[0], Arg.DirPath, O_RDONLY | O_DIRECTORY, 0);

	if (DirFd < 0) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to open '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Arg.DirPath, -DirFd, strerror(-DirFd)
		);
		return -1;
	}

	int InpFd = BifrostOpenat(&Stack[0], DirFd, Arg.InpPath, Arg.OpenFlag, Arg.OpenMode); (void)close(DirFd);

	if (InpFd < 0) {
		if (InpFd == Arg.Error) {
			goto ExitFunction;
		}

		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to open '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Arg.InpPath, -InpFd, strerror(-InpFd)
		);
		return -1;
	}

	int Error = BifrostGetPath(&Stack[1], InpFd); (void)close(InpFd);

	if (Error < 0) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to resolve '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Arg.InpPath, -Error, strerror(-Error)
		);
		return -1;
	}

	if (strcmp(Stack[1].Ptr, Arg.OutPath) != 0) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to resolve '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tPath: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tPath: '%s'\n", Arg.InpPath, Arg.OutPath, Stack[1].Ptr
		);
		return -1;
	}

ExitFunction:
	return BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "[+] TEST PASSED: '%s'\n", Arg.InpPath), 0;
}

static void RunTest__(struct BifrostHeap Stack[]) {
	(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BifrostOpenat() tests.                                                                                |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.DirPath = "/",
			.InpPath = "bin",
			.OutPath = "/usr/bin",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = ".",
			.InpPath = "",
			.OutPath = NULL,
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = -EINVAL,
		},
		{
			.DirPath = ".",
			.InpPath = NULL,
			.OutPath = NULL,
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = -EINVAL,
		},
		{
			.DirPath = ".",
			.InpPath = "    ",
			.OutPath = NULL,
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = -ENOENT,
		},
		{
			.DirPath = "/",
			.InpPath = "bin",
			.OutPath = "/usr/bin",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = "/",
			.InpPath = "bin////////////////////////////////////////////////////////////////////////////////",
			.OutPath = "/usr/bin",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = "//",
			.InpPath = "bin",
			.OutPath = "/usr/bin",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = "//",
			.InpPath = "bin/bash",
			.OutPath = "/usr/bin/bash",
			.OpenFlag = O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = "//",
			.InpPath = "bin/bash",
			.OutPath = "/usr/bin/bash",
			.OpenFlag = O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = "//",
			.InpPath = "bin/bash",
			.OutPath = "/usr/bin/bash",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = -ENOTDIR,
		},
		{
			.DirPath = "//",
			.InpPath = "bin/bash/",
			.OutPath = "/usr/bin/bash",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = -ENOTDIR,
		},
		{
			.DirPath = ".",
			.InpPath = ".",
			.OutPath = "/home/lanre/Programming/Bifrost",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = ".",
			.InpPath = ".",
			.OutPath = "/home/lanre/Programming/Bifrost",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = "./",
			.InpPath = "./",
			.OutPath = "/home/lanre/Programming/Bifrost",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = "././",
			.InpPath = "././",
			.OutPath = "/home/lanre/Programming/Bifrost",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = "./../",
			.InpPath = "./../",
			.OutPath = "/home/lanre",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = "./..",
			.InpPath = "./..",
			.OutPath = "/home/lanre",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
		{
			.DirPath = ".",
			.InpPath = "Test",
			.OutPath = "/home/lanre/Programming/Bifrost/Test",
			.OpenFlag = O_DIRECTORY | O_RDONLY | O_NONBLOCK,
			.OpenMode = 0,
			.Error = 0,
		},
	};

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		(void)TestOpenat__(Stack, Args[Index]);
	}

	{
		int Error = BifrostOpenat(&Stack[0], AT_FDCWD, ".", O_RDONLY | O_DIRECTORY, 0);

		if (Error != -EINVAL) {
			(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "[-] TEST FAILED: Unexpected result '%d'\n", Error);
			return;
		}
	}

	{
		int DirFd = BifrostOpen(&Stack[0], "/", O_RDONLY | O_DIRECTORY, 0);

		if (DirFd < 0) {
			(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0,
				"[-] TEST FAILED: Failed to open '/'\n"
				"\t+=======================================================================================================+\n"
				"\t| Result.                                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tErrNum: '%03d', Description: '%s'\n", -DirFd, strerror(-DirFd)
			);
			return;
		}

		int Error = BifrostOpenat(&Stack[0], DirFd, "/home", O_RDONLY | O_DIRECTORY, 0); (void)close(DirFd);

		if (Error != -EINVAL) {
			(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "[-] TEST FAILED: Unexpected result '%d'\n", Error);
			return;
		}
	}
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
