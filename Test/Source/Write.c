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
#include <unistd.h>

#define TEST_FILE_NAME ("GitIgnore")

static const char GitIgnore[] = {
	"#+==============================================================================================================+\n"
	"#| Vim swapfiles.                                                                                               |\n"
	"#+==============================================================================================================+\n"
	"*.sw*\n"
	".*.sw*\n\n"
	"#+==============================================================================================================+\n"
	"#| Build artifacts.                                                                                             |\n"
	"#+==============================================================================================================+\n"
	"Bin/\n"
	"Build/\n"
};

static int BifrostTestWrite__(struct BifrostString *Source, const char *StrPtr, size_t StrLen, int FileNo, int ExpRet, int Flag) {
	off_t Cursor = lseek(FileNo, 0, SEEK_CUR);

	if (Cursor == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to get file cursor position: %s\n\n", BifrostStrError(errno));
		abort();
	}

	int RetVal = BifrostWrite(StrPtr, StrLen, FileNo, Flag);

	if (lseek(FileNo, Cursor, SEEK_SET) == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to reset file cursor position: %s\n\n", BifrostStrError(errno));
		abort();
	}

	Source->StrLen = 0;

	if (RetVal != ExpRet || (RetVal = BifrostRead(&Source->StrPtr, &Source->StrLen, &Source->StrCap, StrLen, FileNo, BIFROST_IO_NULLBYTE)) < 0) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Filename: '%s', WriteLen: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			TEST_FILE_NAME, StrLen, -ExpRet, BifrostStrError(-ExpRet), -RetVal, BifrostStrError(-RetVal)
		);
		return -1;
	}

	if (Source->StrLen != StrLen || strncmp(StrPtr, Source->StrPtr, StrLen) != 0) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Filename: '%s', WriteLen: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrPtr: '",
			TEST_FILE_NAME, StrLen, StrLen
		);
		(void)BifrostFwrite(StrPtr, StrLen, stderr, 0);

		(void)fprintf(
			stderr,
			"'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrPtr: '%s'\n\n",
			Source->StrLen, Source->StrPtr
		);
		return -1;
	}

	(void)fprintf(stderr, "[+] TEST PASSED: Filename: '%s', WriteLen: '%zu'\n", TEST_FILE_NAME, StrLen);
	return 0;
}

int main(void) {
	struct TestArgs {
		const char *StrPtr;
		size_t StrLen;
		int ExpRet;
		int Flag;
	};

	struct BifrostString Source = { 0 };

	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostWrite() tests.                                                                                 |\n"
		"+===============================================================================================================+\n"
	);

	int FileNo = open(TEST_FILE_NAME, O_RDWR | O_CREAT | O_EXCL);

	if (FileNo == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to open test file '%s': %s\n\n", TEST_FILE_NAME, BifrostStrError(errno));
		return EXIT_FAILURE;
	}

	struct TestArgs TestArgs[] = {
		{
			.StrPtr = GitIgnore,
			.StrLen = strlen(GitIgnore),
			.ExpRet = 0,
			.Flag = BIFROST_IO_SYNCDATA
		},
		{
			.StrPtr = GitIgnore + 21,
			.StrLen = 100,
			.ExpRet = 0,
			.Flag = 0
		},
		{
			.StrPtr = GitIgnore + 21,
			.StrLen = 122,
			.ExpRet = 0,
			.Flag = 0
		},
		{
			.StrPtr = GitIgnore + 21,
			.StrLen = 200,
			.ExpRet = 0,
			.Flag = 0
		},
		{
			.StrPtr = GitIgnore + 31,
			.StrLen = 10,
			.ExpRet = 0,
			.Flag = 0
		},
		{
			.StrPtr = GitIgnore + 31,
			.StrLen = 50,
			.ExpRet = 0,
			.Flag = BIFROST_IO_SYNCDATA
		},
		{
			.StrPtr = GitIgnore + 120,
			.StrLen = 70,
			.ExpRet = 0,
			.Flag = 0
		},
		{
			.StrPtr = GitIgnore + 140,
			.StrLen = 10,
			.ExpRet = 0,
			.Flag = 0
		},
		{
			.StrPtr = GitIgnore + 200,
			.StrLen = 2,
			.ExpRet = 0,
			.Flag = 0
		},
		{
			.StrPtr = GitIgnore + 200,
			.StrLen = 40,
			.ExpRet = 0,
			.Flag = 0
		},
		{
			.StrPtr = GitIgnore + 10,
			.StrLen = 200,
			.ExpRet = 0,
			.Flag = 0
		},
	};

	for (size_t Index = 0; Index < BIFROST_ARRAY_SIZE(TestArgs); Index += 1) {
		if (lseek(FileNo, 0, SEEK_SET) == -1) {
			(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to reset '%s' file cursor: %s\n\n", TEST_FILE_NAME, BifrostStrError(errno));
			return EXIT_FAILURE;
		}

		(void)BifrostTestWrite__(&Source, TestArgs[Index].StrPtr, TestArgs[Index].StrLen, FileNo, TestArgs[Index].ExpRet, TestArgs[Index].Flag);
	}

	(void)close(FileNo);
	BifrostFree((void **)&Source.StrPtr, Source.StrCap, sizeof(*Source.StrPtr), BIFROST_MEM_ZERO_RANGE);

	return remove(TEST_FILE_NAME);
}
