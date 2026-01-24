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

#define TEST_FILE_NAME (".gitignore")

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

static int BifrostTestRead__(struct BifrostString *Source, size_t Length, int FileNo, size_t ExpLen, size_t ExpCap, int ExpRet, int Flag) {
	struct Original {
		size_t StrLen;
		size_t StrCap;
		off_t Cursor;
	} Original = { .StrLen = Source->StrLen, .StrCap = Source->StrCap, .Cursor = lseek(FileNo, 0, SEEK_CUR) };

	if (Original.Cursor == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to get file cursor position: %s\n\n", BifrostStrError(errno));
		abort();
	}

	int RetVal = BifrostRead(&Source->StrPtr, &Source->StrLen, &Source->StrCap, Length, FileNo, Flag);

	if (RetVal != ExpRet) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Filename: '%s', Length: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			TEST_FILE_NAME, Length, -ExpRet, BifrostStrError(-ExpRet), -RetVal, BifrostStrError(-RetVal)
		);
		return -1;
	}

	if (Source->StrCap != ExpCap || Source->StrLen != ExpLen || ((Flag & BIFROST_IO_NULLBYTE) == BIFROST_IO_NULLBYTE && Source->StrPtr[Source->StrLen] != '\0')) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Filename: '%s', Length: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrCap: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrCap: '%zu'\n\n",
			TEST_FILE_NAME, Length, ExpLen, ExpCap, Source->StrLen, Source->StrCap
		);
		return -1;
	}

	if (strncmp(GitIgnore + (size_t)Original.Cursor, Source->StrPtr + Original.StrLen, (Length == 0) ? Source->StrLen - Original.StrLen : Length) != 0) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Filename: '%s', Length: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrPtr: '",
			TEST_FILE_NAME, Length, ExpLen
		);
		(void)BifrostFwrite(GitIgnore + (size_t)Original.Cursor, Length, stderr, 0);

		(void)fprintf(
			stderr,
			"'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrPtr: '",
			Source->StrLen - Original.StrLen
		);
		(void)BifrostFwrite(Source->StrPtr + Original.StrLen, Source->StrLen - Original.StrLen, stderr, 0);
		(void)fprintf(stderr, "'\n\n");
		return -1;
	}

	(void)fprintf(
		stderr,
		"[+] TEST PASSED: Filename: '%s', Length: '%zu', ReadLen: '%zu', Allocated: '%zu', StrLen: '%zu', StrCap: '%zu'\n",
		TEST_FILE_NAME, Length, Source->StrLen - Original.StrLen, Source->StrCap - Original.StrCap, Source->StrLen, Source->StrCap
	);
	return 0;
}

int main(void) {
	struct TestArgs {
		size_t ExpLen;
		size_t ExpCap;
		size_t Length;
		int ExpRet;
		int ResetStream;
		int ResetStrLen;
		int Flag;
	};

	struct BifrostString Source = { 0 };

	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostRead() tests.                                                                                  |\n"
		"+===============================================================================================================+\n"
	);

	int FileNo = open(TEST_FILE_NAME, O_RDONLY);

	if (FileNo == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to open test file '%s': %s\n\n", TEST_FILE_NAME, BifrostStrError(errno));
		return EXIT_FAILURE;
	}

	size_t GitIgnoreLen = strlen(GitIgnore);

	struct TestArgs TestArgs[] = {
		{
			.ExpLen = 20,
			.ExpCap = 21,
			.Length = 20,
			.ExpRet = 0,
			.ResetStream = 0,
			.ResetStrLen = 0,
			.Flag = BIFROST_IO_SIZEHINT | BIFROST_IO_NULLBYTE
		},
		{
			.ExpLen = 20,
			.ExpCap = 21,
			.Length = 20,
			.ExpRet = 0,
			.ResetStream = 0,
			.ResetStrLen = 1,
			.Flag = BIFROST_IO_SIZEHINT
		},
		{
			.ExpLen = 20,
			.ExpCap = 21,
			.Length = 20,
			.ExpRet = 0,
			.ResetStream = 0,
			.ResetStrLen = 1,
			.Flag = BIFROST_IO_NULLBYTE
		},
		{
			.ExpLen = 30,
			.ExpCap = 31,
			.Length = 10,
			.ExpRet = 0,
			.ResetStream = 0,
			.ResetStrLen = 0,
			.Flag = BIFROST_IO_NULLBYTE
		},
		{
			.ExpLen = 10,
			.ExpCap = 31,
			.Length = 10,
			.ExpRet = 0,
			.ResetStream = 1,
			.ResetStrLen = 1,
			.Flag = BIFROST_IO_SIZEHINT | BIFROST_IO_NULLBYTE
		},
		{
			.ExpLen = GitIgnoreLen,
			.ExpCap = GitIgnoreLen + 1,
			.Length = 0,
			.ExpRet = 0,
			.ResetStream = 1,
			.ResetStrLen = 1,
			.Flag = BIFROST_IO_SIZEHINT | BIFROST_IO_NULLBYTE
		},
		{
			.ExpLen = GitIgnoreLen,
			.ExpCap = GitIgnoreLen + 1,
			.Length = 0,
			.ExpRet = 0,
			.ResetStream = 0,
			.ResetStrLen = 0,
			.Flag = BIFROST_IO_NULLBYTE
		},
		{
			.ExpLen = GitIgnoreLen,
			.ExpCap = (GitIgnoreLen * 2) + 1,
			.Length = 0,
			.ExpRet = 0,
			.ResetStream = 0,
			.ResetStrLen = 0,
			.Flag = BIFROST_IO_SIZEHINT | BIFROST_IO_NULLBYTE
		},
		{
			.ExpLen = GitIgnoreLen * 2,
			.ExpCap = (GitIgnoreLen * 2) + 1,
			.Length = 0,
			.ExpRet = 0,
			.ResetStream = 1,
			.ResetStrLen = 0,
			.Flag = BIFROST_IO_SIZEHINT | BIFROST_IO_NULLBYTE
		},
		{
			.ExpLen = GitIgnoreLen,
			.ExpCap = (GitIgnoreLen * 2) + 1,
			.Length = 0,
			.ExpRet = 0,
			.ResetStream = 1,
			.ResetStrLen = 1,
			.Flag = BIFROST_IO_SIZEHINT | BIFROST_IO_NULLBYTE
		},
		{
			.ExpLen = GitIgnoreLen,
			.ExpCap = (GitIgnoreLen * 2) + 1,
			.Length = 0,
			.ExpRet = 0,
			.ResetStream = 1,
			.ResetStrLen = 1,
			.Flag = 0
		},
	};

	for (size_t Index = 0; Index < BIFROST_ARRAY_SIZE(TestArgs); Index += 1) {
		if (TestArgs[Index].ResetStrLen == 1) {
			Source.StrLen = 0;
		}

		if (TestArgs[Index].ResetStream == 1 && lseek(FileNo, 0, SEEK_SET) == -1) {
			(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to reset '%s' file cursor: %s\n\n", TEST_FILE_NAME, BifrostStrError(errno));
			return EXIT_FAILURE;
		}

		(void)BifrostTestRead__(&Source, TestArgs[Index].Length, FileNo, TestArgs[Index].ExpLen, TestArgs[Index].ExpCap, TestArgs[Index].ExpRet, TestArgs[Index].Flag);
	}

	(void)close(FileNo);
	BifrostFree((void **)&Source.StrPtr, Source.StrCap, sizeof(*Source.StrPtr), BIFROST_MEM_ZERO_RANGE);

	return EXIT_SUCCESS;
}
