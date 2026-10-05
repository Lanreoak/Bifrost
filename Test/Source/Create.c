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
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

struct TestArg {
	const char *Path;
	unsigned int Mode;
	unsigned int Flag;
	int Error;
	int Padding__;
};

static int TestCreateDir__(struct BifrostHeap *Heap, struct TestArg Arg) {
	int Error = BifrostCreateDir(Heap, Arg.Path, Arg.Mode, Arg.Flag);

	if (Error != Arg.Error) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to create '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Arg.Path, -Arg.Error, strerror(-Arg.Error), -Error, strerror(-Error)
		);
		return -1;
	}

	if (Error < 0) {
		goto ExitFunction;
	}

	int DirFd = BifrostOpen(Heap, Arg.Path, O_DIRECTORY | O_RDONLY | O_NONBLOCK, 0, Arg.Flag);

	if (DirFd < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to open '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Arg.Path, -DirFd, strerror(-DirFd)
		);
		return -1;
	}

	Error = BifrostGetPath(Heap, DirFd);

	if (Error < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to resolve '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Arg.Path, -Error, strerror(-Error)
		);
		return close(DirFd), -1;
	}

	struct stat InpStat = { 0 }; struct stat OutStat = { 0 };

	if (fstat(DirFd, &InpStat) < 0 || stat(Heap->Ptr, &OutStat) < 0 || InpStat.st_ino != OutStat.st_ino || InpStat.st_dev != OutStat.st_dev || InpStat.st_mode != OutStat.st_mode || (OutStat.st_mode & (mode_t)~S_IFMT) != Arg.Mode) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to resolve '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tMode: '%o', Dev: '%ld', Ino: '%ld'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tMode: '%o', Dev: '%ld', Ino: '%ld'\n", Arg.Path, InpStat.st_mode, (long int)InpStat.st_dev, (long int)InpStat.st_ino, OutStat.st_mode, (long int)OutStat.st_dev, (long int)OutStat.st_ino
		);
		return close(DirFd), -1;
	}

	(void)close(DirFd);

ExitFunction:
	return BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: '%s'\n", Arg.Path), 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BifrostCreateDir() tests.                                                                             |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.Path = "",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EINVAL,
		},
		{
			.Path = NULL,
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EINVAL,
		},
		{
			.Path = "    ",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "/Does/Not/Exist",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = BIFROST_PATH_CREATEALL,
			.Error = -EACCES,
		},
		{
			.Path = "/Does/Not/Exist",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -ENOENT,
		},
		{
			.Path = "/Does",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EACCES,
		},
		{
			.Path = "Does/NewFolder",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -ENOENT,
		},
		{
			.Path = "/bin",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EEXIST,
		},
		{
			.Path = "/bin////////////////////////////////////////////////////////////////////////////////",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EEXIST,
		},
		{
			.Path = "//bin",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EEXIST,
		},
		{
			.Path = "//bin",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = BIFROST_PATH_CREATEALL,
			.Error = -EEXIST,
		},
		{
			.Path = "//bin/bash",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = BIFROST_PATH_CREATEALL,
			.Error = -ENOTDIR,
		},
		{
			.Path = "/usr/bin",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EEXIST,
		},
		{
			.Path = "/bin/Cannot/Create",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -ENOENT,
		},
		{
			.Path = "/bin/Cannot/Create",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = BIFROST_PATH_CREATEALL,
			.Error = -EACCES,
		},
		{
			.Path = "/bin/Cannot",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EACCES,
		},
		{
			.Path = "/bin/Cannot",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = BIFROST_PATH_CREATEALL,
			.Error = -EACCES,
		},
		{
			.Path = "Does/Not/Exist",
			.Mode = S_IRWXU,
			.Flag = BIFROST_PATH_CREATEALL,
			.Error = 0,
		},
		{
			.Path = "Does/Not/Exist",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = BIFROST_PATH_CREATEALL,
			.Error = -EEXIST,
		},
		{
			.Path = "Does/Not/Exist/In/This/Location/Yet",
			.Mode = S_IRWXU | S_IXGRP,
			.Flag = BIFROST_PATH_CREATEALL,
			.Error = 0,
		},
		{
			.Path = "Does/Not//////////Exist////At////All",
			.Mode = S_IRWXU,
			.Flag = BIFROST_PATH_CREATEALL,
			.Error = 0,
		},
		{
			.Path = "Testing",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = BIFROST_PATH_SKIPBNAME,
			.Error = -EEXIST,
		},
		{
			.Path = "Testing/Test1/Test2/../..",
			.Mode = S_IRWXU | S_IXGRP | S_IXOTH,
			.Flag = BIFROST_PATH_CREATEALL,
			.Error = -EEXIST,
		},
		{
			.Path = "Testing",
			.Mode = S_IRWXU | S_IXGRP | S_IXOTH,
			.Flag = 0,
			.Error = -EEXIST,
		},
		{
			.Path = "Testing/Test1",
			.Mode = S_IRWXU | S_IXGRP | S_IXOTH,
			.Flag = BIFROST_PATH_CREATEALL,
			.Error = -EEXIST,
		},
		{
			.Path = "Testing/Test1/Test2",
			.Mode = S_IRWXU | S_IXGRP | S_IXOTH,
			.Flag = BIFROST_PATH_SKIPBNAME,
			.Error = -EEXIST,
		},
		{
			.Path = "Testing/Test1/Test2",
			.Mode = S_IRWXU | S_IXGRP | S_IXOTH,
			.Flag = 0,
			.Error = -EEXIST,
		},
		{
			.Path = "Testing/Test1/Test2/Test3/Test4",
			.Mode = S_IRWXU | S_IXGRP | S_IXOTH,
			.Flag = BIFROST_PATH_SKIPBNAME,
			.Error = 0,
		},
		{
			.Path = "Testing/Test1/Test2/Test3/Test4",
			.Mode = S_IRWXU | S_IXGRP | S_IXOTH,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "AnotherTest///////////",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH | 001000,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "///////////",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EEXIST,
		},
		{
			.Path = ".",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EEXIST,
		},
		{
			.Path = ".",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = BIFROST_PATH_SKIPBNAME,
			.Error = -EEXIST,
		},
		{
			.Path = "./",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = BIFROST_PATH_SKIPBNAME,
			.Error = -EEXIST,
		},
		{
			.Path = "././",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = BIFROST_PATH_SKIPBNAME,
			.Error = -EEXIST,
		},
		{
			.Path = "././",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EEXIST,
		},
		{
			.Path = "./../",
			.Mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
			.Flag = 0,
			.Error = -EEXIST,
		},
	};

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		(void)TestCreateDir__(Heap, Args[Index]);
	}

	const char *ToRemove[] = { "    ", "Does", "Testing", "AnotherTest/" };
	int Error = 0;

	for (size_t Index = 0; Index < sizeof(ToRemove) / sizeof(ToRemove[0]); Index += 1) {
		Error = BifrostRemove(Heap, ToRemove[Index], BIFROST_PATH_REMOVEALL);

		if (Error < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "\nFailed to remove test directory '%s': %s\n", ToRemove[Index], strerror(-Error));
			abort();
		}
	}
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}
