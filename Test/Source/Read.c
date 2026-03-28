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

#define TEST_FILE_NAME ".gitignore"

struct TestArgs {
	size_t Len;
	size_t Cap;
	size_t Length;
	int RetVal;
	int ResetStream;
	int ResetLen;
	int Flag;
};

static int BifrostTestRead__(struct BifrostString *String, struct TestArgs Args, struct BifrostSlice Slice, int File) {
	struct OldStats { size_t Len; size_t Cap; off_t Cursor; } Old = {
		.Len = String->Len,
		.Cap = String->Cap,
		.Cursor = lseek(File, 0, SEEK_CUR)
	};

	if (Old.Cursor == -1) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to get file cursor position: %s\n\n", strerror(errno));
		abort();
	}

	int RetVal = BifrostRead(String, Args.Length, File, Args.Flag);

	if (Args.RetVal != RetVal) {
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
			TEST_FILE_NAME, Args.Length, -Args.RetVal, strerror(-Args.RetVal), -RetVal, strerror(-RetVal)
		);
		return -1;
	}

	if (String->Cap != Args.Cap || String->Len != Args.Len) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Filename: '%s', Length: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Cap: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Cap: '%zu'\n\n",
			TEST_FILE_NAME, Args.Length, Args.Len, Args.Cap, String->Len, String->Cap
		);
		return -1;
	}

	if (strncmp(Slice.Ptr + (size_t)Old.Cursor, String->Ptr + Old.Len, (Args.Length == 0) ? String->Len - Old.Len : Args.Length) != 0) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Filename: '%s', Length: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Ptr: '",
			TEST_FILE_NAME, Args.Length, Args.Len
		);

		Slice.Ptr += (size_t)Old.Cursor;
		(void)BifrostFwrite(Slice, stderr, 0);

		(void)fprintf(
			stderr,
			"'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Ptr: '",
			String->Len - Old.Len
		);

		Slice.Ptr = String->Ptr + Old.Len;
		Slice.Len = String->Len - Old.Len;
		(void)BifrostFwrite(Slice, stderr, 0);

		(void)fprintf(stderr, "'\n\n");
		return -1;
	}

	(void)fprintf(
		stderr,
		"[+] TEST PASSED: Filename: '%s', Length: '%zu', ReadLen: '%zu', Allocated: '%zu', Len: '%zu', Cap: '%zu'\n",
		TEST_FILE_NAME, Args.Length, String->Len - Old.Len, String->Cap - Old.Cap, String->Len, String->Cap
	);
	return 0;
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostRead() tests.                                                                                  |\n"
		"+===============================================================================================================+\n"
	);
	
	int File = open(TEST_FILE_NAME, O_RDONLY);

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
			"Cake\n"
		},
		.Len = strlen(Slice.Ptr)
	};

	struct TestArgs Args[] = {
		{
			.Len = 1,
			.Cap = 2,
			.Length = 1,
			.RetVal = 0,
			.ResetStream = 0,
			.ResetLen = 0,
			.Flag = 0
		},
		{
			.Len = 2,
			.Cap = 3,
			.Length = 1,
			.RetVal = 0,
			.ResetStream = 0,
			.ResetLen = 0,
			.Flag = 0
		},
		{
			.Len = 20,
			.Cap = 21,
			.Length = 20,
			.RetVal = 0,
			.ResetStream = 0,
			.ResetLen = 1,
			.Flag = BIFROST_IO_SIZEHINT
		},
		{
			.Len = 20,
			.Cap = 21,
			.Length = 20,
			.RetVal = 0,
			.ResetStream = 0,
			.ResetLen = 1,
			.Flag = BIFROST_IO_SIZEHINT
		},
		{
			.Len = 20,
			.Cap = 21,
			.Length = 20,
			.RetVal = 0,
			.ResetStream = 0,
			.ResetLen = 1,
			.Flag = 0
		},
		{
			.Len = 30,
			.Cap = 31,
			.Length = 10,
			.RetVal = 0,
			.ResetStream = 0,
			.ResetLen = 0,
			.Flag = 0
		},
		{
			.Len = 10,
			.Cap = 31,
			.Length = 10,
			.RetVal = 0,
			.ResetStream = 1,
			.ResetLen = 1,
			.Flag = BIFROST_IO_SIZEHINT
		},
		{
			.Len = Slice.Len,
			.Cap = Slice.Len + 1,
			.Length = 0,
			.RetVal = 0,
			.ResetStream = 1,
			.ResetLen = 1,
			.Flag = BIFROST_IO_SIZEHINT
		},
		{
			.Len = Slice.Len,
			.Cap = Slice.Len + 1,
			.Length = 0,
			.RetVal = 0,
			.ResetStream = 0,
			.ResetLen = 0,
			.Flag = 0
		},
		{
			.Len = Slice.Len,
			.Cap = (Slice.Len * 2) + 1,
			.Length = 0,
			.RetVal = 0,
			.ResetStream = 0,
			.ResetLen = 0,
			.Flag = BIFROST_IO_SIZEHINT
		},
		{
			.Len = Slice.Len * 2,
			.Cap = (Slice.Len * 2) + 1,
			.Length = 0,
			.RetVal = 0,
			.ResetStream = 1,
			.ResetLen = 0,
			.Flag = BIFROST_IO_SIZEHINT
		},
		{
			.Len = Slice.Len,
			.Cap = (Slice.Len * 2) + 1,
			.Length = 0,
			.RetVal = 0,
			.ResetStream = 1,
			.ResetLen = 1,
			.Flag = BIFROST_IO_SIZEHINT
		},
		{
			.Len = Slice.Len,
			.Cap = (Slice.Len * 2) + 1,
			.Length = 0,
			.RetVal = 0,
			.ResetStream = 1,
			.ResetLen = 1,
			.Flag = 0
		},
	};

	struct BifrostString String = { 0 };

	for (size_t Index = 0; Index < BIFROST_ARRLEN(Args); Index += 1) {
		if (Args[Index].ResetLen == 1) {
			String.Len = 0;
		}

		if (Args[Index].ResetStream == 1 && lseek(File, 0, SEEK_SET) == -1) {
			(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to reset '%s' file cursor: %s\n\n", TEST_FILE_NAME, strerror(errno));
			return EXIT_FAILURE;
		}

		(void)BifrostTestRead__(&String, Args[Index], Slice, File);
	}

	(void)close(File);
	BifrostFree(String.Ptr, String.Cap, sizeof(*String.Ptr), BIFROST_MEM_ERASE);

	return EXIT_SUCCESS;
}
