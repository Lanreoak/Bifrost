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

#define TEST_FILE_NAME "GitIgnoreEscaped"

static const char Arg0[] = {
	"TestBasic: Option: '--help\\' Argument: ''\n"
	"TestBasic:\r Option: '-k' Argument: ''\n"
	"TestBasic:\a Option:\xFF '-p' Argument: 'pow'\n"
	"TestBasic:\v Option: '-p' Argument: '12'\n"
	"TestBasic: Option:\0\0\0 '-p' Argument: '1445'\n"
	"TestBasic: Option: '-p' Argument: '56675'\n"
	"TestBasic: Invalid option -- '𘚟'\n",
};

static const char Res0[] = {
	"TestBasic: Option: '--help\\' Argument: ''\\n\n"
	"TestBasic:\\r Option: '-k' Argument: ''\\n\n"
	"TestBasic:\\a Option:\\xFF '-p' Argument: 'pow'\\n\n"
	"TestBasic:\\v Option: '-p' Argument: '12'\\n\n"
	"TestBasic: Option:\\0\\0\\0 '-p' Argument: '1445'\\n\n"
	"TestBasic: Option: '-p' Argument: '56675'\\n\n"
	"TestBasic: Invalid option -- '\\xF0\\x98\\x9A\\x9F'\\n\n",
};

static const char Arg1[] = {
	"/bin/rm /does/not/exist",
};

static const char Res1[] = {
	"/bin/rm /does/not/exist",
};

static const char Arg2[] = {
	"\x1b[34m>>>\x1b[0m ",
};

static const char Res2[] = {
	"\\x1B[34m>>>\\x1B[0m ",
};

static int BifrostTestWriteEscaped__(struct BifrostString *String, struct BifrostSlice Arg, struct BifrostSlice Res, int File, int Flag) {
	int Error = BifrostWriteEscaped(Arg, File, Flag);

	if (Error < 0) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to write into test file '%s': %s\n\n", TEST_FILE_NAME, strerror(-Error));
		return -1;
	}

	if (lseek(File, 0, SEEK_SET) == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to reset '%s' file cursor: %s\n\n", TEST_FILE_NAME, strerror(errno));
		abort();
	}

	String->Len = 0;

	if ((Error = BifrostRead(String, Res.Len, File, 0)) < 0) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to read from test file '%s': %s\n\n", TEST_FILE_NAME, strerror(-Error));
		return -1;
	}

	if (strcmp(String->Ptr, Res.Ptr) != 0) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Filename: '%s'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Ptr: '%.*s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Ptr: '%.*s'\n\n",
			TEST_FILE_NAME, Res.Len, (int)Res.Len, Res.Ptr, String->Len, (int)String->Len, String->Ptr
		);
		return -1;
	}

	if (lseek(File, 0, SEEK_SET) == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to reset '%s' file cursor: %s\n\n", TEST_FILE_NAME, strerror(errno));
		abort();
	}

	(void)fprintf(stderr, "[+] TEST PASSED: Filename: '%s', WriteLen: '%zu'\n", TEST_FILE_NAME, Arg.Len);
	return 0;
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostWriteEscaped() tests.                                                                          |\n"
		"+===============================================================================================================+\n"
	);

	int File = open(TEST_FILE_NAME, O_RDWR | O_CREAT | O_EXCL);

	if (File == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to open test file '%s': %s\n\n", TEST_FILE_NAME, strerror(errno));
		return EXIT_FAILURE;
	}

	struct BifrostString String = { 0 };

	{
		struct BifrostSlice Arg = {
			.Ptr = Arg0,
			.Len = BIFROST_ARRLEN(Arg0) - 1
		};

		struct BifrostSlice Res = {
			.Ptr = Res0,
			.Len = BIFROST_ARRLEN(Res0) - 1
		};

		(void)BifrostTestWriteEscaped__(&String, Arg, Res, File, BIFROST_IO_SYNCDATA);
	}

	{
		struct BifrostSlice Arg = {
			.Ptr = Arg1,
			.Len = BIFROST_ARRLEN(Arg1) - 1
		};

		struct BifrostSlice Res = {
			.Ptr = Res1,
			.Len = BIFROST_ARRLEN(Res1) - 1
		};

		(void)BifrostTestWriteEscaped__(&String, Arg, Res, File, 0);
	}

	{
		struct BifrostSlice Arg = {
			.Ptr = Arg2,
			.Len = BIFROST_ARRLEN(Arg2) - 1
		};

		struct BifrostSlice Res = {
			.Ptr = Res2,
			.Len = BIFROST_ARRLEN(Res2) - 1
		};

		(void)BifrostTestWriteEscaped__(&String, Arg, Res, File, 0);
	}

	(void)close(File);
	BifrostFree(String.Ptr, String.Cap, sizeof(*String.Ptr), BIFROST_MEM_ERASE);

	return remove(TEST_FILE_NAME);
}
