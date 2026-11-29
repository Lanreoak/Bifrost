//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
//+=============================================================================================================+
//| This file is part of Bifrost: `https://codeberg.org/Lanre/Bifrost'.                                         |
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
#include <sys/stat.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))
#define TEST_FILE "GitIgnore"

struct TestArg {
	struct BifrostSlice Inp;
	struct BifrostSlice Res;
	unsigned int Flag;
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

static int Test__(struct BifrostHeap Heap[static TEST_HEAP_MAX], int File, struct TestArg Arg) {
	long Cursor = lseek(File, 0, SEEK_CUR);

	if (Cursor < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to get file cursor position.                                                                   |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: `%d', Description: `%s'\n", TEST_FILE, errno, strerror(errno)
		);
		_exit(1);
	}

	int Error = BifrostHeapWrite(&Heap[0], File, Arg.Flag, "%.*s", (int)Arg.Inp.Len, Arg.Inp.Ptr);

	if (lseek(File, Cursor, SEEK_SET) < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to reset file cursor position.                                                                 |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: `%d', Description: `%s'\n", TEST_FILE, errno, strerror(errno)
		);
		_exit(1);
	}

	if (Arg.Error != Error) {
		goto TestFailure;
	}

	Heap[1].Len = 0;
	Error = BifrostRead(&Heap[1], 0, File, 0);

	if (Error < 0) {
	TestFailure:
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s', WriteLen: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", TEST_FILE, Arg.Inp.Len, -Arg.Error, strerror(-Arg.Error), -Error, strerror(-Error)
		);
		return -1;
	}

	if (Heap[1].Len != Arg.Res.Len || (Heap[1].Len != 0 && memcmp(Arg.Res.Ptr, Heap[1].Ptr, Arg.Res.Len) != 0)) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s', WriteLen: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: `%zu', Ptr: `%.*s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: `%zu', Ptr: `%.*s'\n", TEST_FILE, Arg.Inp.Len, Arg.Res.Len, (int)Arg.Res.Len, Arg.Res.Ptr, Heap[1].Len, (int)Heap[1].Len, Heap[1].Ptr
		);
		return -1;
	}

	(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: `%s', WriteLen: `%zu'\n", TEST_FILE, Arg.Inp.Len);
	return 0;
}

static void RunTest__(struct BifrostHeap Heap[static TEST_HEAP_MAX]) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running BifrostHeapWrite() tests.                                                                             |\n"
		"+===============================================================================================================+\n"
	);

	int File = open(TEST_FILE, O_RDWR | O_CREAT | O_EXCL, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);

	if (File < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to open test file.                                                                             |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: `%d', Description: `%s'\n", TEST_FILE, errno, strerror(errno)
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

	struct BifrostSlice InpEscaped = {
		.Ptr = (char[]) {
			"TestBasic: Option: `--help\\' Argument: `'\n"
			"TestBasic:\r Option: `-k' Argument: `'\n"
			"TestBasic:\a Option:\xFF `-p' Argument: `pow'\n"
			"TestBasic:\v Option: `-p' Argument: `12'\n"
			"TestBasic: Option:\0\0\0 `-p' Argument: `1445'\n"
			"TestBasic: Option: `-p' Argument: `56675'\n"
			"TestBasic: Invalid option -- `𘚟'\n",
		},
		.Len = 284,
	};

	struct BifrostSlice ResEscaped = {
		.Ptr = (char[]) {
			"TestBasic: Option: `--help\\' Argument: `'\\n\n"
			"TestBasic:\\r Option: `-k' Argument: `'\\n\n"
			"TestBasic:\\a Option:\\xFF `-p' Argument: `pow'\\n\n"
			"TestBasic:\\v Option: `-p' Argument: `12'\\n\n"
			"TestBasic: Option:\\0\\0\\0 `-p' Argument: `1445'\\n\n"
			"TestBasic: Option: `-p' Argument: `56675'\\n\n"
			"TestBasic: Invalid option -- `\\xF0\\x98\\x9A\\x9F'\\n\n",
		},
		.Len = 319,
	};

	struct TestArg Args[] = {
		{
			.Inp = { .Ptr = "", .Len = 0 },
			.Res = { .Ptr = "", .Len = 0 },
			.Flag = 0,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = NULL, .Len = 0 },
			.Res = { .Ptr = NULL, .Len = 0 },
			.Flag = 0,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = "", .Len = 0 },
			.Res = { .Ptr = "", .Len = 0 },
			.Flag = BIFROST_IO_SYNCDATA | BIFROST_IO_DBGPRINT,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = NULL, .Len = 0 },
			.Res = { .Ptr = NULL, .Len = 0 },
			.Flag = BIFROST_IO_SYNCDATA,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = Slice.Ptr, .Len = Slice.Len },
			.Res = { .Ptr = Slice.Ptr, .Len = Slice.Len },
			.Flag = BIFROST_IO_SYNCDATA,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = &Slice.Ptr[21], .Len = 100 },
			.Res = { .Ptr = &Slice.Ptr[21], .Len = 100 },
			.Flag = 0,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = &Slice.Ptr[21], .Len = 122 },
			.Res = { .Ptr = &Slice.Ptr[21], .Len = 122 },
			.Flag = 0,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = &Slice.Ptr[21], .Len = 200 },
			.Res = { .Ptr = &Slice.Ptr[21], .Len = 200 },
			.Flag = 0,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = &Slice.Ptr[31], .Len = 10 },
			.Res = { .Ptr = &Slice.Ptr[31], .Len = 10 },
			.Flag = 0,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = &Slice.Ptr[31], .Len = 50 },
			.Res = { .Ptr = &Slice.Ptr[31], .Len = 50 },
			.Flag = BIFROST_IO_SYNCDATA,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = &Slice.Ptr[120], .Len = 70 },
			.Res = { .Ptr = &Slice.Ptr[120], .Len = 70 },
			.Flag = 0,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = &Slice.Ptr[140], .Len = 10 },
			.Res = { .Ptr = &Slice.Ptr[140], .Len = 10 },
			.Flag = 0,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = &Slice.Ptr[200], .Len = 2 },
			.Res = { .Ptr = &Slice.Ptr[200], .Len = 2 },
			.Flag = 0,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = &Slice.Ptr[200], .Len = 40 },
			.Res = { .Ptr = &Slice.Ptr[200], .Len = 40 },
			.Flag = 0,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = &Slice.Ptr[10], .Len = 200 },
			.Res = { .Ptr = &Slice.Ptr[10], .Len = 200 },
			.Flag = 0,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = Slice.Ptr, .Len = Slice.Len },
			.Res = { .Ptr = Slice.Ptr, .Len = Slice.Len },
			.Flag = BIFROST_IO_SYNCDATA,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = InpEscaped.Ptr, .Len = InpEscaped.Len },
			.Res = { .Ptr = ResEscaped.Ptr, .Len = 194            },
			.Flag = BIFROST_IO_DBGPRINT,
			.Error = 0,
		},
		{
			.Inp = { .Ptr = InpEscaped.Ptr, .Len = InpEscaped.Len },
			.Res = { .Ptr = ResEscaped.Ptr, .Len = 194            },
			.Flag = BIFROST_IO_SYNCDATA | BIFROST_IO_DBGPRINT,
			.Error = 0,
		},
	};

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		(void)Test__(Heap, File, Args[Index]);
	}

	int Error = BifrostClose(BifrostRemove(&Heap[0], TEST_FILE, 0), 1, File);

	if (Error < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Failed to remove test file.                                                                           |\n"
			"\t+=======================================================================================================+\n"
			"\tError code: `%03d', Description: `%s'\n", TEST_FILE, -Error, strerror(-Error)
		);
		_exit(1);
	}
}

int main(void) {
	RunTest__(TestHeap);

	for (size_t Index = 0; Index < TEST_HEAP_MAX; Index += 1) {
		BifrostFree(TestHeap[Index].Ptr, TestHeap[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
