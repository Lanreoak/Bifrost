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

#if !defined(__ANDROID__) && !defined(_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#include <Bifrost.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

struct TestArgs {
	const char *Ptr;
	unsigned int Mode;
	int Flag;
	int Error;
};

static int TestCreateDir__(struct BifrostHeap *Heap, struct TestArgs Args) {
	int Error = BifrostCreateDir(Heap, Args.Ptr, Args.Mode, Args.Flag);

	if (Error != Args.Error) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Args.Ptr, -Args.Error, strerror(-Args.Error), -Error, strerror(-Error)
		);
		return -1;
	}

	if (Error == 0) {
		struct stat Stat = { 0 };

		if (stat(Args.Ptr, &Stat) < 0 || (Stat.st_mode & (~(mode_t)S_IFMT)) != Args.Mode) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected Result.                                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tMode: '%o'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual Result.                                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tMode: '%o'\n", Args.Ptr, Args.Mode, Stat.st_mode & (~(mode_t)S_IFMT)
			);
			return -1;
		}
	}

	return (BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: '%s'\n", Args.Ptr), 0);
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BifrostCreateDir() tests.                                                                             |\n"
		"+===============================================================================================================+\n"
	);

	mode_t Mask = umask(777);
	umask(Mask);

	#if defined(_WIN32)
		struct TestArgs Args[] = {
			{
				.Ptr = "",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EINVAL,
				.Flag = 0,
			},
			{
				.Ptr = NULL,
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EINVAL,
				.Flag = 0,
			},
			{
				.Ptr = "    ",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOENT,
				.Flag = 0,
			},
			{
				.Ptr = "C:\\Windows\\System32\\explorer.exe",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOTDIR,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Does\\NewFolder",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOENT,
				.Flag = 0,
			},
			{
				.Ptr = "Cannot/Possibly/Even/Begin/To/Exist/NewFolder",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOENT,
				.Flag = 0,
			},
			{
				.Ptr = "z:\\Does",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = 0,
			},
			{
				.Ptr = "Z:\\bin",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOTDIR,
				.Flag = 0,
			},
			{
				.Ptr = "Z:\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\bin\\\\\\\\\\\\\\\\\\\\\\",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EEXIST,
				.Flag = 0,
			},
			{
				.Ptr = "Z://////////////\\\\\\\\\\\\\\\\\\//////////////////////////bin\\\\\\\\//////\\\\\\\\",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EEXIST,
				.Flag = 0,
			},
			{
				.Ptr = "z:/Does/Not/Exist",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "z:\\Does\\NewFolder",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOENT,
				.Flag = 0,
			},
			{
				.Ptr = "z:\\/usr/bin",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EEXIST,
				.Flag = 0,
			},
			{
				.Ptr = "Z://bin///Cannot\\Create",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOENT,
				.Flag = 0,
			},
			{
				.Ptr = "z:/bin/Cannot/Create",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "z:\\bin\\Cannot\\Create",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOENT,
				.Flag = 0,
			},
			{
				.Ptr = "z:\\bin\\Cannot\\Create",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "z:///bin///Cannot//",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = 0,
			},
			{
				.Ptr = "z:/bin/Cannot",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = 0,
			},
			{
				.Ptr = "Z:/bin/Cannot",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Does/Not/Exist",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH,
				.Error = 0,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Does/Not/Exist",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EEXIST,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Does/Not//////////Exist////At////All",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH,
				.Error = 0,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Does/Not//////////Exist////At////All",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH,
				.Error = -EEXIST,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Testing/",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH,
				.Error = 0,
				.Flag = 0,
			},
			{
				.Ptr = "Testing",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EEXIST,
				.Flag = 0,
			},
			{
				.Ptr = "Does/Not/Exist/In/This/Location",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH,
				.Error = 0,
				.Flag = BIFROST_PATH_CREATEALL,
			},
		};
	#else
		struct TestArgs Args[] = {
			{
				.Ptr = "",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EINVAL,
				.Flag = 0,
			},
			{
				.Ptr = NULL,
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EINVAL,
				.Flag = 0,
			},
			{
				.Ptr = "    ",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = 0,
				.Flag = 0,
			},
			{
				.Ptr = "/Does/Not/Exist",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "/Does",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = 0,
			},
			{
				.Ptr = "Does/NewFolder",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOENT,
				.Flag = 0,
			},
			{
				.Ptr = "/bin",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOTDIR,
				.Flag = 0,
			},
			{
				.Ptr = "/bin////////////////////////////////////////////////////////////////////////////////",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EEXIST,
				.Flag = 0,
			},
			{
				.Ptr = "//bin",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOTDIR,
				.Flag = 0,
			},
			{
				.Ptr = "/usr/bin",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EEXIST,
				.Flag = 0,
			},
			{
				.Ptr = "/bin/Cannot/Create",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOENT,
				.Flag = 0,
			},
			{
				.Ptr = "/bin/Cannot/Create",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "/bin/Cannot/Create",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -ENOENT,
				.Flag = 0,
			},
			{
				.Ptr = "/bin/Cannot/Create",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "/bin/Cannot",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = 0,
			},
			{
				.Ptr = "/bin/Cannot",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EACCES,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Does/Not/Exist",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = 0,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Does/Not/Exist",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH,
				.Error = -EEXIST,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Does/Not/Exist/In/This/Location/Yet",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH,
				.Error = 0,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Does/Not//////////Exist////At////All",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR,
				.Error = 0,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Testing/",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IXGRP | S_IXOTH,
				.Error = 0,
				.Flag = BIFROST_PATH_CREATEALL,
			},
			{
				.Ptr = "Testing",
				.Mode = S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH,
				.Error = -EEXIST,
				.Flag = 0,
			},
		};
	#endif

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		(void)TestCreateDir__(Heap, (Args[Index].Mode &= (~Mask), Args[Index]));
	}

	int Error = 0;

	#if defined(_WIN32)
		const char *ToRemove[] = { "Does", "Testing" };
	#else
		const char *ToRemove[] = { "    ", "Does", "Testing" };
	#endif

	for (size_t Index = 0; Index < sizeof(ToRemove) / sizeof(ToRemove[0]); Index += 1) {
		if ((Error = BifrostRemove(Heap, ToRemove[Index], BIFROST_PATH_REMOVEALL)) < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to remove test directory.                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: '%d', Description: '%s'\n", ToRemove[Index], -Error, strerror(-Error)
			);
			abort();
		}
	}
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return (RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0);
}
