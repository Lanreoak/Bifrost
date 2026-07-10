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

enum FileType__ {
	FT_DIR,
	FT_FILE,
};

struct TestArgs {
	const char *Path;
	int FileType;
	int Flag;
	int Error;
	int Padding__;
};

static int TestRemove__(struct BifrostHeap *Heap, struct TestArgs Args) {
	long long int Error = 0;

	if (Args.Path != NULL && Args.Path[0] != '\0') {
		unsigned int Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH;
		Error = BifrostCreateDirName(Heap, Args.Path, Mode);

		if (Args.FileType == FT_FILE) {
			if ((Error >= 0 || Error == -EEXIST) && (Error = open(Heap->Ptr, O_WRONLY | O_CREAT, Mode)) >= 0) {
				(void)close((int)Error);
			}
		}
		else {
			if (Error >= 0 || Error == -EEXIST) {
				Error = BifrostCreateDir(Heap, Args.Path, Mode, 0);
			}
		}
	}

	if (Error < 0 && Error != -EEXIST) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to create test file.                                                                           |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%lld', Description: '%s'\n", Args.Path, -Error, strerror((int)-Error)
		);
		abort();
	}

	if ((Error = BifrostRemove(Heap, Args.Path, Args.Flag)) != Args.Error) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03lld', Description: '%s'\n", Args.Path, -Args.Error, strerror((int)-Args.Error), -Error, strerror((int)-Error)
		);
		return -1;
	}

	return BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: '%s'\n", Args.Path), 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BifrostRemove() tests.                                                                                |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArgs Args[] = {
		{
			.Path = "",
			.FileType = FT_DIR,
			.Flag = 0,
			.Error = -EINVAL,
		},
		{
			.Path = "",
			.FileType = FT_FILE,
			.Flag = 0,
			.Error = -EINVAL,
		},
		{
			.Path = NULL,
			.FileType = FT_FILE,
			.Flag = 0,
			.Error = -EINVAL,
		},
		{
			.Path = NULL,
			.FileType = FT_DIR,
			.Flag = 0,
			.Error = -EINVAL,
		},
		{
			.Path = "Does/Not/Exist",
			.FileType = FT_DIR,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "Does/Not/Exist/At/All/",
			.FileType = FT_DIR,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "Does",
			.FileType = FT_DIR,
			.Flag = 0,
			.Error = -ENOTEMPTY,
		},
		{
			.Path = "Does",
			.FileType = FT_DIR,
			.Flag = BIFROST_PATH_REMOVEALL,
			.Error = 0,
		},
		{
			.Path = "Does/Not/Exist",
			.FileType = FT_FILE,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "Does",
			.FileType = FT_DIR,
			.Flag = 0,
			.Error = -ENOTEMPTY,
		},
		{
			.Path = "Does/Not/Exist/Yet",
			.FileType = FT_FILE,
			.Flag = 0,
			.Error = 0,
		},
		{
			.Path = "Does",
			.FileType = FT_DIR,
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
