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

#define TEST_FILE_NAME "GitIgnore"

struct TestArgs {
	const char *Ptr;
	size_t Len;
	int RetVal;
	int Flag;
};

static int BifrostTestWrite__(struct BifrostString *String, struct TestArgs Args, int File) {
	long Cursor = lseek(File, 0, SEEK_CUR);

	if (Cursor == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to get file cursor position: %s\n\n", strerror(errno));
		abort();
	}

	int RetVal = BifrostWrite((struct BifrostSlice) { Args.Ptr, Args.Len }, File, Args.Flag);

	if (lseek(File, Cursor, SEEK_SET) == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to reset file cursor position: %s\n\n", strerror(errno));
		abort();
	}

	String->Len = 0;

	if (Args.RetVal != RetVal || (RetVal = BifrostRead(String, Args.Len, File, 0)) < 0) {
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
			TEST_FILE_NAME, Args.Len, -Args.RetVal, strerror(-Args.RetVal), -RetVal, strerror(-RetVal)
		);
		return -1;
	}

	if (String->Len != Args.Len || strncmp(Args.Ptr, String->Ptr, Args.Len) != 0) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Filename: '%s', WriteLen: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Ptr: '",
			TEST_FILE_NAME, Args.Len, Args.Len
		);
		(void)BifrostFwrite((struct BifrostSlice) { Args.Ptr, Args.Len }, stderr, 0);

		(void)fprintf(
			stderr,
			"'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Ptr: '%s'\n\n",
			String->Len, String->Ptr
		);
		return -1;
	}

	(void)fprintf(stderr, "[+] TEST PASSED: Filename: '%s', WriteLen: '%zu'\n", TEST_FILE_NAME, Args.Len);
	return 0;
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostWrite() tests.                                                                                 |\n"
		"+===============================================================================================================+\n"
	);

	int File = open(TEST_FILE_NAME, O_RDWR | O_CREAT | O_EXCL);

	if (File == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to open test file '%s': %s\n\n", TEST_FILE_NAME, strerror(errno));
		return EXIT_FAILURE;
	}

	struct BifrostSlice Slice = {
		.Ptr = (const char []) {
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
		},
		.Len = strlen(Slice.Ptr)
	};

	struct TestArgs Args[] = {
		{
			.Ptr = "",
			.Len = 0,
			.RetVal = 0,
			.Flag = 0
		},
		{
			.Ptr = NULL,
			.Len = 0,
			.RetVal = 0,
			.Flag = 0
		},
		{
			.Ptr = "",
			.Len = 0,
			.RetVal = 0,
			.Flag = BIFROST_IO_SYNCDATA
		},
		{
			.Ptr = NULL,
			.Len = 0,
			.RetVal = 0,
			.Flag = BIFROST_IO_SYNCDATA
		},
		{
			.Ptr = Slice.Ptr,
			.Len = Slice.Len,
			.RetVal = 0,
			.Flag = BIFROST_IO_SYNCDATA
		},
		{
			.Ptr = Slice.Ptr + 21,
			.Len = 100,
			.RetVal = 0,
			.Flag = 0
		},
		{
			.Ptr = Slice.Ptr + 21,
			.Len = 122,
			.RetVal = 0,
			.Flag = 0
		},
		{
			.Ptr = Slice.Ptr + 21,
			.Len = 200,
			.RetVal = 0,
			.Flag = 0
		},
		{
			.Ptr = Slice.Ptr + 31,
			.Len = 10,
			.RetVal = 0,
			.Flag = 0
		},
		{
			.Ptr = Slice.Ptr + 31,
			.Len = 50,
			.RetVal = 0,
			.Flag = BIFROST_IO_SYNCDATA
		},
		{
			.Ptr = Slice.Ptr + 120,
			.Len = 70,
			.RetVal = 0,
			.Flag = 0
		},
		{
			.Ptr = Slice.Ptr + 140,
			.Len = 10,
			.RetVal = 0,
			.Flag = 0
		},
		{
			.Ptr = Slice.Ptr + 200,
			.Len = 2,
			.RetVal = 0,
			.Flag = 0
		},
		{
			.Ptr = Slice.Ptr + 200,
			.Len = 40,
			.RetVal = 0,
			.Flag = 0
		},
		{
			.Ptr = Slice.Ptr + 10,
			.Len = 200,
			.RetVal = 0,
			.Flag = 0
		},
	};

	struct BifrostString String = { 0 };

	for (size_t Index = 0; Index < BIFROST_ARRLEN(Args); Index += 1) {
		if (lseek(File, 0, SEEK_SET) == -1) {
			(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to reset '%s' file cursor: %s\n\n", TEST_FILE_NAME, strerror(errno));
			return EXIT_FAILURE;
		}

		(void)BifrostTestWrite__(&String, Args[Index], File);
	}

	(void)close(File);
	BifrostFree(String.Ptr, String.Cap, sizeof(*String.Ptr), BIFROST_MEM_ERASE);

	return remove(TEST_FILE_NAME);
}
