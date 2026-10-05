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
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

struct TestArg {
	const char *Path;
	short int IsFile;
	unsigned short int Flag;
	int Error;
};

static int TestRemove__(struct BifrostHeap *Heap, struct TestArg Arg) {
	int Error = 0;

	if (Arg.IsFile == 1) {
		Error = BifrostCreateDir(Heap, Arg.Path, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH, BIFROST_PATH_CREATEALL | BIFROST_PATH_SKIPBNAME);

		if (Error == 0 || Error == -EEXIST) {
			Error = ((Error = open(Arg.Path, O_WRONLY | O_CREAT)) < 0) ? -errno : (close(Error), 0);
		}
	}
	else {
		Error = BifrostCreateDir(Heap, Arg.Path, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH, BIFROST_PATH_CREATEALL);
	}

	if (Error < 0 && Error != -EEXIST) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to create '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Arg.Path, -Error, strerror(-Error)
		);
		return -1;
	}

	Error = BifrostRemove(Heap, Arg.Path, Arg.Flag);

	if (Error != Arg.Error) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to remove '%s'\n"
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

	return BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: '%s'\n", Arg.Path), 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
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
		(void)TestRemove__(Heap, Args[Index]);
	}
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}
