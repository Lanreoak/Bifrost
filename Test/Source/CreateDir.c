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

static int BifrostTestCreateDir__(const char *PathBuf, size_t PathLen, unsigned int Mode, unsigned int ExpMode, int ExpRet, int Flag) {
	int RetVal = BifrostCreateDir(PathBuf, PathLen, Mode, Flag);

	if (ExpRet != RetVal) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: PathBuf: '%s', PathLen: '%zu', Mode: '%o'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			PathBuf, PathLen, Mode, -ExpRet, BifrostStrError(-ExpRet), -RetVal, BifrostStrError(-RetVal)
		);
		return -1;
	}

	if (RetVal < 0) {
		(void)fprintf(
			stderr,
			"[+] TEST PASSED: Creating PathBuf: '%s', PathLen: '%zu', Mode: '%o' failed as expected\n",
			PathBuf, PathLen, Mode
		);
		return 0;
	}

	struct stat StatBuf = { 0 };

	if (stat(PathBuf, &StatBuf) == -1 || (StatBuf.st_mode & ~((mode_t)S_IFMT)) != ExpMode) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: PathBuf: '%s', PathLen: '%zu', Mode: '%o'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"Mode: '%o'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"Mode: '%o'\n\n",
			PathBuf, PathLen, Mode, ExpMode, (StatBuf.st_mode & ~((unsigned int)S_IFMT))
		);
		return -1;
	}

	(void)fprintf(stderr, "[+] TEST PASSED: Created PathBuf: '%s', PathLen: '%zu', Mode: '%o'\n", PathBuf, PathLen, Mode);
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

	#if defined(_WIN32)
		unsigned int CurrentMask = (unsigned int)umask(777);
		umask((int)CurrentMask);
	#else
		unsigned int CurrentMask = umask(777);
		umask(CurrentMask);
	#endif

	struct TestArgs {
		const char *PathBuf;
		unsigned int Mode;
		int ExpRet;
		int Flag;
	};

	#if defined(_WIN32)

	struct TestArgs TestArgs[] = {
		{
			.PathBuf = "C:\\Windows\\System32\\explorer.exe",
			.Mode = 0755,
			.ExpRet = -ENOTDIR,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "does\\newfolder",
			.Mode = 0755,
			.ExpRet = -ENOENT,
			.Flag = 0,
		},
		{
			.PathBuf = "cannot/possibly/even/begin/to/exist/newfolder",
			.Mode = 0755,
			.ExpRet = -ENOENT,
			.Flag = 0,
		},
		{
			.PathBuf = "z:\\does",
			.Mode = 0755,
			.ExpRet = -EACCES,
			.Flag = 0,
		},
		{
			.PathBuf = "Z:\\bin",
			.Mode = 0755,
			.ExpRet = -ENOTDIR,
			.Flag = 0,
		},
		{
			.PathBuf = "Z:\\bin",
			.Mode = 0755,
			.ExpRet = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS,
		},
		{
			.PathBuf = "Z:\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\bin\\\\\\\\\\\\\\\\\\\\\\",
			.Mode = 0755,
			.ExpRet = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS,
		},
		{
			.PathBuf = "Z://////////////\\\\\\\\\\\\\\\\\\//////////////////////////bin\\\\\\\\//////\\\\\\\\",
			.Mode = 0755,
			.ExpRet = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS,
		},
		{
			.PathBuf = "z:/does/not/exist",
			.Mode = 0755,
			.ExpRet = -EACCES,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "z:\\does\\newfolder",
			.Mode = 0755,
			.ExpRet = -ENOENT,
			.Flag = 0,
		},
		{
			.PathBuf = "z:\\/usr/bin",
			.Mode = 0755,
			.ExpRet = -EEXIST,
			.Flag = 0,
		},
		{
			.PathBuf = "Z://bin///cannot\\create",
			.Mode = 0755,
			.ExpRet = -ENOENT,
			.Flag = 0,
		},
		{
			.PathBuf = "z:/bin/cannot/create",
			.Mode = 0755,
			.ExpRet = -ENOTDIR,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "z:\\bin\\cannot\\create",
			.Mode = 0755,
			.ExpRet = -ENOENT,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS,
		},
		{
			.PathBuf = "z:\\bin\\cannot\\create",
			.Mode = 0755,
			.ExpRet = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS | BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "z:///bin///cannot//",
			.Mode = 0755,
			.ExpRet = -EACCES,
			.Flag = 0,
		},
		{
			.PathBuf = "z:/bin/cannot",
			.Mode = 0755,
			.ExpRet = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS,
		},
		{
			.PathBuf = "z:/bin/cannot",
			.Mode = 0755,
			.ExpRet = -ENOTDIR,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "Z:/bin/cannot",
			.Mode = 0755,
			.ExpRet = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS | BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "does/not/exist",
			.Mode = 0777,
			.ExpRet = 0,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "does/not/exist",
			.Mode = 0755,
			.ExpRet = -EEXIST,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "does/not//////////exist////at////all",
			.Mode = 0777,
			.ExpRet = 0,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "does/not//////////exist////at////all",
			.Mode = 0777,
			.ExpRet = -EEXIST,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "trulyunruly",
			.Mode = 0777,
			.ExpRet = 0,
			.Flag = 0,
		},
		{
			.PathBuf = "trulyunruly",
			.Mode = 0755,
			.ExpRet = -EEXIST,
			.Flag = 0,
		},
		{
			.PathBuf = "does/not/exist/in/this/location",
			.Mode = 0777,
			.ExpRet = 0,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
	};

	//+=====================================================================================================+
	//| #if !defined(_WIN32).                                                                               |
	//+=====================================================================================================+
	#else

	struct TestArgs TestArgs[] = {
		{
			.PathBuf = "/does/not/exist",
			.Mode = 0755,
			.ExpRet = -EACCES,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "/does",
			.Mode = 0777,
			.ExpRet = -EACCES,
			.Flag = 0,
		},
		{
			.PathBuf = "does/newfolder",
			.Mode = 0755,
			.ExpRet = -ENOENT,
			.Flag = 0,
		},
		{
			.PathBuf = "/bin",
			.Mode = 0755,
			.ExpRet = -ENOTDIR,
			.Flag = 0,
		},
		{
			.PathBuf = "/bin",
			.Mode = 0755,
			.ExpRet = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS,
		},
		{
			.PathBuf = "/bin////////////////////////////////////////////////////////////////////////////////",
			.Mode = 0755,
			.ExpRet = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS,
		},
		{
			.PathBuf = "//bin",
			.Mode = 0755,
			.ExpRet = -EEXIST,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS,
		},
		{
			.PathBuf = "/usr/bin",
			.Mode = 0755,
			.ExpRet = -EEXIST,
			.Flag = 0,
		},
		{
			.PathBuf = "/bin/cannot/create",
			.Mode = 0755,
			.ExpRet = -ENOENT,
			.Flag = 0,
		},
		{
			.PathBuf = "/bin/cannot/create",
			.Mode = 0755,
			.ExpRet = -ENOTDIR,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "/bin/cannot/create",
			.Mode = 0755,
			.ExpRet = -ENOENT,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS,
		},
		{
			.PathBuf = "/bin/cannot/create",
			.Mode = 0755,
			.ExpRet = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS | BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "/bin/cannot",
			.Mode = 0755,
			.ExpRet = -EACCES,
			.Flag = 0,
		},
		{
			.PathBuf = "/bin/cannot",
			.Mode = 0755,
			.ExpRet = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS,
		},
		{
			.PathBuf = "/bin/cannot",
			.Mode = 0755,
			.ExpRet = -ENOTDIR,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "/bin/cannot",
			.Mode = 0755,
			.ExpRet = -EACCES,
			.Flag = BIFROST_PATH_FOLLOW_SYMLINKS | BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "does/not/exist",
			.Mode = 0755,
			.ExpRet = 0,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "does/not/exist",
			.Mode = 0777,
			.ExpRet = -EEXIST,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "does/not/exist/in/this/location",
			.Mode = 0777,
			.ExpRet = 0,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "does/not//////////exist////at////all",
			.Mode = 0700,
			.ExpRet = 0,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
		{
			.PathBuf = "trulyunruly",
			.Mode = 0711,
			.ExpRet = 0,
			.Flag = BIFROST_PATH_PROCESS_PARENTS,
		},
	};

	//+=====================================================================================================+
	//| _WIN32.                                                                                             |
	//+=====================================================================================================+
	#endif

	for (size_t Index = 0; Index < BIFROST_ARRAY_SIZE(TestArgs); Index += 1) {
		const char *PathBuf = TestArgs[Index].PathBuf;
		(void)BifrostTestCreateDir__(PathBuf, strlen(PathBuf), TestArgs[Index].Mode, TestArgs[Index].Mode & ~CurrentMask, TestArgs[Index].ExpRet, TestArgs[Index].Flag);
	}

	return EXIT_SUCCESS;
}
