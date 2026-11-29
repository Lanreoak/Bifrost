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

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

struct TestArg {
	int Arg;
	int Inp;
	int Out;
	int Padding__;
};

struct BifrostHeap TestHeap[] = {
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
};

static int Test__(struct BifrostHeap Heap[static TEST_HEAP_MAX], struct TestArg Arg) {
	if (Arg.Inp != Arg.Out) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%c'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tOut: [%d]\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tOut: [%d]\n", Arg.Arg, (int)Arg.Inp, (int)Arg.Out
		);
		return -1;
	}

	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: `%c' -> [%d]\n", Arg.Arg, (int)Arg.Out);
	return 0;
}

static void RunTest__(struct BifrostHeap Heap[static TEST_HEAP_MAX]) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running CharType tests.                                                                                       |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.Arg = 'c',
			.Inp = BifrostIsAlnum('c'),
			.Out = 0,
		},
		{
			.Arg = '1',
			.Inp = BifrostIsAlnum('1'),
			.Out = 0,
		},
		{
			.Arg = '-',
			.Inp = BifrostIsAlnum('-'),
			.Out = -1,
		},
		{
			.Arg = 'c',
			.Inp = BifrostIsAlpha('c'),
			.Out = 0,
		},
		{
			.Arg = 'C',
			.Inp = BifrostIsAlpha('C'),
			.Out = 0,
		},
		{
			.Arg = '1',
			.Inp = BifrostIsAlpha('1'),
			.Out = -1,
		},
		{
			.Arg = 'w',
			.Inp = BifrostIsDigit('w'),
			.Out = -1,
		},
		{
			.Arg = '1',
			.Inp = BifrostIsDigit('1'),
			.Out = 0,
		},
		{
			.Arg = 'w',
			.Inp = BifrostIsLower('w'),
			.Out = 0,
		},
		{
			.Arg = 'W',
			.Inp = BifrostIsLower('W'),
			.Out = -1,
		},
		{
			.Arg = ' ',
			.Inp = BifrostIsSpace(' '),
			.Out = 0,
		},
		{
			.Arg = 'w',
			.Inp = BifrostIsUpper('w'),
			.Out = -1,
		},
		{
			.Arg = 'W',
			.Inp = BifrostIsUpper('W'),
			.Out = 0,
		},
		{
			.Arg = 'w',
			.Inp = BifrostToLower('w'),
			.Out = 'w',
		},
		{
			.Arg = 'W',
			.Inp = BifrostToLower('W'),
			.Out = 'w',
		},
		{
			.Arg = 'w',
			.Inp = BifrostToUpper('w'),
			.Out = 'W',
		},
		{
			.Arg = 'W',
			.Inp = BifrostToUpper('W'),
			.Out = 'W',
		},
	};

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		(void)Test__(Heap, Args[Index]);
	}
}

int main(void) {
	RunTest__(TestHeap);

	for (size_t Index = 0; Index < TEST_HEAP_MAX; Index += 1) {
		BifrostFree(TestHeap[Index].Ptr, TestHeap[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
