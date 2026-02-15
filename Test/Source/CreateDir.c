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
	int RetVal;
	int Flag;
};

static int BifrostTestCreateDir__(struct TestArgs Args, unsigned int ExpMode) {
	struct BifrostSlice Path = {
		.Ptr = Args.Ptr,
		.Len = strlen(Args.Ptr)
	};

	int RetVal = BifrostCreateDir(Path, Args.Mode, Args.Flag);

	if (Args.RetVal != RetVal) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Ptr: '%s', Len: '%zu', Mode: '%o'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			Path.Ptr, Path.Len, Args.Mode, -Args.RetVal, strerror(-Args.RetVal), -RetVal, strerror(-RetVal)
		);
		return -1;
	}

	if (RetVal < 0) {
		(void)fprintf(stderr, "[+] TEST PASSED: Creating Ptr: '%s', Len: '%zu', Mode: '%o' failed as expected\n", Path.Ptr, Path.Len, Args.Mode);
		return 0;
	}

	struct stat StatBuf = { 0 };

	if (stat(Path.Ptr, &StatBuf) == -1 || (StatBuf.st_mode & ~((mode_t)S_IFMT)) != ExpMode) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Ptr: '%s', Len: '%zu', Mode: '%o'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"Mode: '%o'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"Mode: '%o'\n\n",
			Path.Ptr, Path.Len, Args.Mode, ExpMode, (StatBuf.st_mode & ~((unsigned int)S_IFMT))
		);
		return -1;
	}

	(void)fprintf(stderr, "[+] TEST PASSED: Created Ptr: '%s', Len: '%zu', Mode: '%o'\n", Path.Ptr, Path.Len, Args.Mode);
	return 0;
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostCreateDir() tests.                                                                             |\n"
		"+===============================================================================================================+\n"
	);

	mode_t Mask = umask(777);
	umask(Mask);

	#if defined(_WIN32)

	struct TestArgs Args[] = {
		{
			.Ptr = "C:\\Windows\\System32\\explorer.exe",
			.Mode = 0755,
			.RetVal = -ENOTDIR,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Does\\NewFolder",
			.Mode = 0755,
			.RetVal = -ENOENT,
			.Flag = 0,
		},
		{
			.Ptr = "Cannot/Possibly/Even/Begin/To/Exist/NewFolder",
			.Mode = 0755,
			.RetVal = -ENOENT,
			.Flag = 0,
		},
		{
			.Ptr = "z:\\Does",
			.Mode = 0755,
			.RetVal = -EACCES,
			.Flag = 0,
		},
		{
			.Ptr = "Z:\\bin",
			.Mode = 0755,
			.RetVal = -ENOTDIR,
			.Flag = 0,
		},
		{
			.Ptr = "Z:\\bin",
			.Mode = 0755,
			.RetVal = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW,
		},
		{
			.Ptr = "Z:\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\bin\\\\\\\\\\\\\\\\\\\\\\",
			.Mode = 0755,
			.RetVal = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW,
		},
		{
			.Ptr = "Z://////////////\\\\\\\\\\\\\\\\\\//////////////////////////bin\\\\\\\\//////\\\\\\\\",
			.Mode = 0755,
			.RetVal = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW,
		},
		{
			.Ptr = "z:/Does/Not/Exist",
			.Mode = 0755,
			.RetVal = -EACCES,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "z:\\Does\\NewFolder",
			.Mode = 0755,
			.RetVal = -ENOENT,
			.Flag = 0,
		},
		{
			.Ptr = "z:\\/usr/bin",
			.Mode = 0755,
			.RetVal = -EEXIST,
			.Flag = 0,
		},
		{
			.Ptr = "Z://bin///Cannot\\Create",
			.Mode = 0755,
			.RetVal = -ENOENT,
			.Flag = 0,
		},
		{
			.Ptr = "z:/bin/Cannot/Create",
			.Mode = 0755,
			.RetVal = -ENOTDIR,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "z:\\bin\\Cannot\\Create",
			.Mode = 0755,
			.RetVal = -ENOENT,
			.Flag = BIFROST_PATH_FOLLOW,
		},
		{
			.Ptr = "z:\\bin\\Cannot\\Create",
			.Mode = 0755,
			.RetVal = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW | BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "z:///bin///Cannot//",
			.Mode = 0755,
			.RetVal = -EACCES,
			.Flag = 0,
		},
		{
			.Ptr = "z:/bin/Cannot",
			.Mode = 0755,
			.RetVal = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW,
		},
		{
			.Ptr = "z:/bin/Cannot",
			.Mode = 0755,
			.RetVal = -ENOTDIR,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Z:/bin/Cannot",
			.Mode = 0755,
			.RetVal = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW | BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Does/Not/Exist",
			.Mode = 0777,
			.RetVal = 0,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Does/Not/Exist",
			.Mode = 0755,
			.RetVal = -EEXIST,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Does/Not//////////Exist////At////All",
			.Mode = 0777,
			.RetVal = 0,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Does/Not//////////Exist////At////All",
			.Mode = 0777,
			.RetVal = -EEXIST,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Testing/",
			.Mode = 0777,
			.RetVal = 0,
			.Flag = 0,
		},
		{
			.Ptr = "Testing",
			.Mode = 0755,
			.RetVal = -EEXIST,
			.Flag = 0,
		},
		{
			.Ptr = "Does/Not/Exist/In/This/Location",
			.Mode = 0777,
			.RetVal = 0,
			.Flag = BIFROST_PATH_CREATE,
		},
	};

	//+=====================================================================================================+
	//| #if !defined(_WIN32).                                                                               |
	//+=====================================================================================================+
	#else

	struct TestArgs Args[] = {
		{
			.Ptr = "/Does/Not/Exist",
			.Mode = 0755,
			.RetVal = -EACCES,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "/Does",
			.Mode = 0777,
			.RetVal = -EACCES,
			.Flag = 0,
		},
		{
			.Ptr = "Does/NewFolder",
			.Mode = 0755,
			.RetVal = -ENOENT,
			.Flag = 0,
		},
		{
			.Ptr = "/bin",
			.Mode = 0755,
			.RetVal = -ENOTDIR,
			.Flag = 0,
		},
		{
			.Ptr = "/bin",
			.Mode = 0755,
			.RetVal = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW,
		},
		{
			.Ptr = "/bin////////////////////////////////////////////////////////////////////////////////",
			.Mode = 0755,
			.RetVal = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW,
		},
		{
			.Ptr = "//bin",
			.Mode = 0755,
			.RetVal = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW,
		},
		{
			.Ptr = "/usr/bin",
			.Mode = 0755,
			.RetVal = -EEXIST,
			.Flag = 0,
		},
		{
			.Ptr = "/bin/Cannot/Create",
			.Mode = 0755,
			.RetVal = -ENOENT,
			.Flag = 0,
		},
		{
			.Ptr = "/bin/Cannot/Create",
			.Mode = 0755,
			.RetVal = -ENOTDIR,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "/bin/Cannot/Create",
			.Mode = 0755,
			.RetVal = -ENOENT,
			.Flag = BIFROST_PATH_FOLLOW,
		},
		{
			.Ptr = "/bin/Cannot/Create",
			.Mode = 0755,
			.RetVal = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW | BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "/bin/Cannot",
			.Mode = 0755,
			.RetVal = -EACCES,
			.Flag = 0,
		},
		{
			.Ptr = "/bin/Cannot",
			.Mode = 0755,
			.RetVal = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW,
		},
		{
			.Ptr = "/bin/Cannot",
			.Mode = 0755,
			.RetVal = -ENOTDIR,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "/bin/Cannot",
			.Mode = 0755,
			.RetVal = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW | BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Does/Not/Exist",
			.Mode = 0755,
			.RetVal = 0,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Does/Not/Exist",
			.Mode = 0777,
			.RetVal = -EEXIST,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Does/Not/Exist/In/This/Location/Yet",
			.Mode = 0777,
			.RetVal = 0,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Does/Not//////////Exist////At////All",
			.Mode = 0700,
			.RetVal = 0,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Testing/",
			.Mode = 0711,
			.RetVal = 0,
			.Flag = BIFROST_PATH_CREATE,
		},
		{
			.Ptr = "Testing",
			.Mode = 0755,
			.RetVal = -EEXIST,
			.Flag = 0,
		},
	};

	//+=====================================================================================================+
	//| _WIN32.                                                                                             |
	//+=====================================================================================================+
	#endif

	for (size_t Index = 0; Index < BIFROST_ARRLEN(Args); Index += 1) {
		(void)BifrostTestCreateDir__(Args[Index], Args[Index].Mode & ~(unsigned int)Mask);
	}

	return EXIT_SUCCESS;
}
