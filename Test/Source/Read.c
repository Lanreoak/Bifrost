//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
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
//| `https://www.gnu.org/licenses'.                                                                             |
//+=============================================================================================================+

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

#define TEST_FILE1 "Test/Utils/GitIgnore"
#define TEST_FILE2 "Test/Utils/Random"

struct TestArg {
	size_t Len;
	size_t Cap;
	size_t Max;
	unsigned int Flag;
	int ResetStream;
	int ResetLen;
	int Error;
};

struct BifrostHeap TestHeap[] = {
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
};

static int Test1__(struct BifrostHeap Heap[static TEST_HEAP_MAX], int File, struct BifrostSlice Slice, struct TestArg Arg) {
	if (Arg.ResetStream == 1 && lseek(File, 0, SEEK_SET) < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to reset file cursor position.                                                                 |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: `%d', Description: `%s'\n", TEST_FILE1, errno, strerror(errno)
		);
		_exit(1);
	}

	if (Arg.ResetLen == 1) {
		Heap[1].Len = 0;
	}

	struct OldStat { size_t Len; size_t Cap; long long int Cursor; } Old = {
		.Len = Heap[1].Len,
		.Cap = Heap[1].Cap,
		.Cursor = lseek(File, 0, SEEK_CUR),
	};

	if (Old.Cursor < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to get file cursor position.                                                                   |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: `%d', Description: `%s'\n", TEST_FILE1, errno, strerror(errno)
		);
		_exit(1);
	}

	int Error = BifrostRead(&Heap[1], Arg.Max, File, Arg.Flag);
	size_t ReadLen = Heap[1].Len - Old.Len;

	if (Error != Arg.Error) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s', ReadLen: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", TEST_FILE1, ReadLen, -Arg.Error, strerror(-Arg.Error), -Error, strerror(-Error)
		);
		return -1;
	}

	if (Error < 0 && (Heap[1].Len != Old.Len || Heap[1].Cap != Old.Cap)) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s', ReadLen: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: `%zu', Cap: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: `%zu', Cap: `%zu'\n", TEST_FILE1, ReadLen, Old.Len, Old.Cap, Heap[1].Len, Heap[1].Cap
		);
		return -1;
	}

	if (Error == 0) {
		if (Arg.Len != Heap[1].Len || Arg.Cap != Heap[1].Cap || memcmp(&Slice.Ptr[(size_t)Old.Cursor], &Heap[1].Ptr[Old.Len], ReadLen) != 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s', ReadLen: `%zu'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected Result.                                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: `%zu', Cap: `%zu', Ptr: `%.*s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual Result.                                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: `%zu', Cap: `%zu', Ptr: `%.*s'\n",
				TEST_FILE1, ReadLen, Arg.Len, Arg.Cap, (int)ReadLen, &Slice.Ptr[(size_t)Old.Cursor], Heap[1].Len, Heap[1].Cap, (int)ReadLen, &Heap[1].Ptr[Old.Len]
			);
			return -1;
		}
	}

	(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: `%s', ReadLen: `%zu'\n", TEST_FILE1, ReadLen);
	return 0;
}

static int Test2__(struct BifrostHeap Heap[static TEST_HEAP_MAX], int File, struct TestArg Arg) {
	if (Arg.ResetStream == 1 && lseek(File, 0, SEEK_SET) < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to reset file cursor position.                                                                 |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: `%d', Description: `%s'\n", TEST_FILE2, errno, strerror(errno)
		);
		_exit(1);
	}

	if (Arg.ResetLen == 1) {
		Heap[1].Len = 0;
	}

	struct OldStat { size_t Len; size_t Cap; long long int Cursor; } Old = {
		.Len = Heap[1].Len,
		.Cap = Heap[1].Cap,
		.Cursor = lseek(File, 0, SEEK_CUR),
	};

	if (Old.Cursor < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to get file cursor position.                                                                   |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: `%d', Description: `%s'\n", TEST_FILE2, errno, strerror(errno)
		);
		_exit(1);
	}

	int Error = BifrostRead(&Heap[1], Arg.Max, File, Arg.Flag);
	size_t ReadLen = Heap[1].Len - Old.Len;

	if (Error != Arg.Error) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s', ReadLen: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", TEST_FILE2, ReadLen, -Arg.Error, strerror(-Arg.Error), -Error, strerror(-Error)
		);
		return -1;
	}

	if (Error < 0 && (Heap[1].Len != Old.Len || Heap[1].Cap != Old.Cap)) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s', ReadLen: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: `%zu', Cap: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: `%zu', Cap: `%zu'\n", TEST_FILE2, ReadLen, Old.Len, Old.Cap, Heap[1].Len, Heap[1].Cap
		);
		return -1;
	}

	if (Error == 0) {
		if (Arg.Len != Heap[1].Len || Arg.Cap != Heap[1].Cap) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s', ReadLen: `%zu'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected Result.                                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: `%zu', Cap: `%zu'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual Result.                                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tLen: `%zu', Cap: `%zu'\n",
				TEST_FILE2, ReadLen, Arg.Len, Arg.Cap, Heap[1].Len, Heap[1].Cap
			);
			return -1;
		}
	}

	(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: `%s', ReadLen: `%zu'\n", TEST_FILE2, ReadLen);
	return 0;
}

static void RunTest__(struct BifrostHeap Heap[static TEST_HEAP_MAX]) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running BifrostRead() tests.                                                                                  |\n"
		"+===============================================================================================================+\n"
	);

	{
		int File = open(TEST_FILE1, O_RDONLY);

		if (File < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to open test file.                                                                             |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: `%d', Description: `%s'\n", TEST_FILE1, errno, strerror(errno)
			);
			_exit(1);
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

		struct TestArg Args[] = {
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
			(void)Test1__(Heap, File, Slice, Args[Index]);
		}

		(void)BifrostClose(0, 1, File);
	}

	{
		int File = open(TEST_FILE2, O_RDONLY);

		if (File < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to open test file.                                                                             |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: `%d', Description: `%s'\n", TEST_FILE2, errno, strerror(errno)
			);
			_exit(1);
		}

		struct TestArg Args[] = {
			{
				.Len = 1,
				.Cap = BIFROST_BUFSIZE,
				.Max = 1,
				.Flag = 0,
				.ResetStream = 0,
				.ResetLen = 1,
				.Error = 0,
			},
			{
				.Len = BIFROST_BUFSIZE - 1,
				.Cap = BIFROST_BUFSIZE,
				.Max = BIFROST_BUFSIZE - 2,
				.Flag = 0,
				.ResetStream = 0,
				.ResetLen = 0,
				.Error = 0,
			},
			{
				.Len = BIFROST_BUFSIZE - 1,
				.Cap = BIFROST_BUFSIZE,
				.Max = BIFROST_BUFSIZE - 1,
				.Flag = 0,
				.ResetStream = 0,
				.ResetLen = 1,
				.Error = 0,
			},
			{
				.Len = BIFROST_BUFSIZE,
				.Cap = 24574,
				.Max = BIFROST_BUFSIZE,
				.Flag = 0,
				.ResetStream = 0,
				.ResetLen = 1,
				.Error = 0,
			},
			{
				.Len = 24574,
				.Cap = 57338,
				.Max = 24574,
				.Flag = 0,
				.ResetStream = 0,
				.ResetLen = 1,
				.Error = 0,
			},
			{
				.Len = 24574,
				.Cap = 57338,
				.Max = 24574,
				.Flag = BIFROST_IO_SIZEHINT,
				.ResetStream = 0,
				.ResetLen = 1,
				.Error = 0,
			},
			{
				.Len = 10412038,
				.Cap = 10493953,
				.Max = 0,
				.Flag = BIFROST_IO_SIZEHINT,
				.ResetStream = 0,
				.ResetLen = 1,
				.Error = 0,
			},
			{
				.Len = 10485760,
				.Cap = 10493953,
				.Max = 0,
				.Flag = BIFROST_IO_SIZEHINT,
				.ResetStream = 1,
				.ResetLen = 1,
				.Error = 0,
			},
			{
				.Len = 10485760,
				.Cap = 10493953,
				.Max = 0,
				.Flag = 0,
				.ResetStream = 1,
				.ResetLen = 1,
				.Error = 0,
			},
		};

		for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
			(void)Test2__(Heap, File, Args[Index]);
		}

		(void)BifrostClose(0, 1, File);
	}
}

int main(void) {
	RunTest__(TestHeap);

	for (size_t Index = 0; Index < TEST_HEAP_MAX; Index += 1) {
		BifrostFree(TestHeap[Index].Ptr, TestHeap[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
