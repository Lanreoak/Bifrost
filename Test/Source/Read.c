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

#define TEST_FILE__ "Test/Utils/GitIgnore"

struct TestArgs {
	size_t Len;
	size_t Cap;
	size_t Max;
	int Flag;
	int ResetStream;
	int ResetLen;
	int Error;
};

static int TestRead__(struct BifrostHeap *Heap, int File, struct BifrostSlice Slice, struct TestArgs Args) {
	if (Args.ResetStream == 1 && lseek(File, 0, SEEK_SET) < 0) {
		(void)fprintf(stderr,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to reset file cursor position.                                                                 |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%d', Description: '%s'\n", TEST_FILE__, errno, strerror(errno)
		);
		abort();
	}

	if (Args.ResetLen == 1) {
		Heap->Len = 0;
	}

	struct OldStat { size_t Len; size_t Cap; long long int Cursor; } Old = {
		.Len = Heap->Len,
		.Cap = Heap->Cap,
		.Cursor = lseek(File, 0, SEEK_CUR),
	};

	if (Old.Cursor < 0) {
		(void)fprintf(stderr,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to get file cursor position.                                                                   |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%d', Description: '%s'\n", TEST_FILE__, errno, strerror(errno)
		);
		abort();
	}

	int Error = BifrostRead(Heap, Args.Max, File, Args.Flag);
	size_t ReadLen = Heap->Len - Old.Len;

	if (Error != Args.Error) {
		(void)fprintf(stderr,
			"[-] TEST FAILED: '%s', ReadLen: '%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", TEST_FILE__, ReadLen, -Args.Error, strerror(-Args.Error), -Error, strerror(-Error)
		);
		return -1;
	}

	if (Error < 0 && (Heap->Len != Old.Len || Heap->Cap != Old.Cap)) {
		(void)fprintf(stderr,
			"[-] TEST FAILED: '%s', ReadLen: '%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: '%zu', Cap: '%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: '%zu', Cap: '%zu'\n", TEST_FILE__, ReadLen, Old.Len, Old.Cap, Heap->Len, Heap->Cap
		);
		return -1;
	}

	if (Error == 0) {
		size_t ExpLen = (Args.Max == 0 || Args.Max > (Slice.Len - (size_t)Old.Cursor)) ? Slice.Len - (size_t)Old.Cursor : Args.Max;
		size_t ActLen = Heap->Len - Old.Len;

		if (Args.Len != Heap->Len || Args.Cap != Heap->Cap || ExpLen != ActLen || memcmp(&Slice.Ptr[(size_t)Old.Cursor], &Heap->Ptr[Old.Len], ExpLen) != 0) {
			(void)fprintf(stderr,
				"[-] TEST FAILED: '%s', ReadLen: '%zu'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected Result.                                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Cap: '%zu', Ptr: '%.*s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual Result.                                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: '%zu', Cap: '%zu', Ptr: '%.*s'\n",
				TEST_FILE__, ReadLen, Args.Len, Args.Cap, (int)ExpLen, &Slice.Ptr[(size_t)Old.Cursor], Heap->Len, Heap->Cap, (int)ActLen, &Heap->Ptr[Old.Len]
			);
			return -1;
		}
	}

	return fprintf(stderr, "[+] TEST PASSED: '%s', ReadLen: '%zu'\n", TEST_FILE__, ReadLen), 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)fprintf(stderr,
		"+===============================================================================================================+\n"
		"| Running BifrostRead() tests.                                                                                  |\n"
		"+===============================================================================================================+\n"
	);

	int File = open(TEST_FILE__, O_RDONLY | O_MSLOP);

	if (File < 0) {
		(void)fprintf(stderr,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to open test file.                                                                             |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: '%d', Description: '%s'\n", TEST_FILE__, errno, strerror(errno)
		);
		abort();
	}

	struct BifrostSlice Slice = {
		.Ptr = (char[]) {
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
		.Len = strlen(Slice.Ptr),
	};

	struct TestArgs Args[] = {
		{
			.Len = 1,
			.Cap = BIFROST_BUFSIZE,
			.Max = 1,
			.Flag = 0,
			.ResetStream = 0,
			.ResetLen = 0,
			.Error = 0,
		},
		{
			.Len = 2,
			.Cap = BIFROST_BUFSIZE,
			.Max = 1,
			.Flag = 0,
			.ResetStream = 0,
			.ResetLen = 0,
			.Error = 0,
		},
		{
			.Len = 20,
			.Cap = BIFROST_BUFSIZE,
			.Max = 20,
			.Flag = BIFROST_IO_SIZEHINT,
			.ResetStream = 0,
			.ResetLen = 1,
			.Error = 0,
		},
		{
			.Len = 20,
			.Cap = BIFROST_BUFSIZE,
			.Max = 20,
			.Flag = BIFROST_IO_SIZEHINT,
			.ResetStream = 0,
			.ResetLen = 1,
			.Error = 0,
		},
		{
			.Len = 20,
			.Cap = BIFROST_BUFSIZE,
			.Max = 20,
			.Flag = 0,
			.ResetStream = 0,
			.ResetLen = 1,
			.Error = 0,
		},
		{
			.Len = 30,
			.Cap = BIFROST_BUFSIZE,
			.Max = 10,
			.Flag = 0,
			.ResetStream = 0,
			.ResetLen = 0,
			.Error = 0,
		},
		{
			.Len = 10,
			.Cap = BIFROST_BUFSIZE,
			.Max = 10,
			.Flag = BIFROST_IO_SIZEHINT,
			.ResetStream = 1,
			.ResetLen = 1,
			.Error = 0,
		},
		{
			.Len = Slice.Len,
			.Cap = BIFROST_BUFSIZE,
			.Max = 0,
			.Flag = BIFROST_IO_SIZEHINT,
			.ResetStream = 1,
			.ResetLen = 1,
			.Error = 0,
		},
		{
			.Len = Slice.Len,
			.Cap = BIFROST_BUFSIZE,
			.Max = 0,
			.Flag = 0,
			.ResetStream = 0,
			.ResetLen = 0,
			.Error = 0,
		},
		{
			.Len = Slice.Len,
			.Cap = BIFROST_BUFSIZE,
			.Max = 0,
			.Flag = BIFROST_IO_SIZEHINT,
			.ResetStream = 0,
			.ResetLen = 0,
			.Error = 0,
		},
		{
			.Len = Slice.Len * 2,
			.Cap = BIFROST_BUFSIZE,
			.Max = 0,
			.Flag = BIFROST_IO_SIZEHINT,
			.ResetStream = 1,
			.ResetLen = 0,
			.Error = 0,
		},
		{
			.Len = Slice.Len,
			.Cap = BIFROST_BUFSIZE,
			.Max = 0,
			.Flag = BIFROST_IO_SIZEHINT,
			.ResetStream = 1,
			.ResetLen = 1,
			.Error = 0,
		},
		{
			.Len = Slice.Len,
			.Cap = BIFROST_BUFSIZE,
			.Max = 0,
			.Flag = 0,
			.ResetStream = 1,
			.ResetLen = 1,
			.Error = 0,
		},
	};

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		(void)TestRead__(Heap, File, Slice, Args[Index]);
	}

	(void)close(File);
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}
