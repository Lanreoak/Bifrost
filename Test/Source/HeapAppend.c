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
#include <string.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

struct TestArg {
	struct BifrostSlice Res;
	int Error;
	int Padding__;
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

static int Test__(struct BifrostHeap Heap[static TEST_HEAP_MAX], struct TestArg Arg, int Error) {
	if (Arg.Error != Error) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", Arg.Res.Ptr, -Arg.Error, strerror(-Arg.Error), -Error, strerror(-Error)
		);
		return -1;
	}

	if (Error == 0 && (Arg.Res.Len != Heap[1].Len || memcmp(Heap[1].Ptr, Arg.Res.Ptr, Heap[1].Len) != 0)) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: `%zu', Ptr: `%.*s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: `%zu', Ptr: `%.*s'\n", Arg.Res.Ptr, Arg.Res.Len, (int)Arg.Res.Len, Arg.Res.Ptr, Heap[1].Len, (int)Heap[1].Len, Heap[1].Ptr
		);
		return -1;
	}

	(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: `%s'\n", Arg.Res.Ptr);
	return 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running BifrostHeapAppend() tests.                                                                            |\n"
		"+===============================================================================================================+\n"
	);

	{
		struct TestArg Arg = {
			.Res = {
				.Ptr = "TestStr: `0;38;2;71;128;97', TestInt: `232323'",
				.Len = strlen(Arg.Res.Ptr),
			},
			.Error = 0,
		};

		(void)Test__(Heap, Arg, BifrostHeapAppend(&Heap[1], "TestStr: `%s', TestInt: `%zu'", "0;38;2;71;128;97", (size_t)232323));
	}
	{
		struct TestArg Arg = {
			.Res = {
				.Ptr = "TestStr: `0;38;2;71;128;97', TestInt: `232323' Testing 124, TestStr: `0;38;2;71;128;97', TestInt: `232323'",
				.Len = strlen(Arg.Res.Ptr),
			},
			.Error = 0,
		};

		(void)Test__(Heap, Arg, BifrostHeapAppend(&Heap[1], " Testing 124, TestStr: `%s', TestInt: `%d'", "0;38;2;71;128;97", 232323));
	}
	{
		struct TestArg Arg = {
			.Res = {
				.Ptr = "Testing 124, TestStr: `0;38;2;71;128;97', TestInt: `232323'\r\n",
				.Len = strlen(Arg.Res.Ptr),
			},
			.Error = 0,
		};

		Heap[1].Len = 0;
		(void)Test__(Heap, Arg, BifrostHeapAppend(&Heap[1], "Testing 124, TestStr: `%s', TestInt: `%d'\r\n", "0;38;2;71;128;97", 232323));
	}
}

int main(void) {
	RunTest__(TestHeap);

	for (size_t Index = 0; Index < TEST_HEAP_MAX; Index += 1) {
		BifrostFree(TestHeap[Index].Ptr, TestHeap[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
