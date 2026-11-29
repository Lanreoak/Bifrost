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
#include <stdlib.h>
#include <string.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

struct TestArg {
	size_t Bound;
	size_t Align;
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

static void Test__(struct BifrostHeap Heap[static TEST_HEAP_MAX], struct TestArg Arg) {
	if (Heap[1].Cap < Arg.Bound) {
		int Error = BifrostAlloc(&Heap[1].Ptr, &Heap[1].Cap, 1, Arg.Bound, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "Failed to allocate memory: %s\n", strerror(-Error));
			_exit(1);
		}
	}

	void *Out = BifrostAlignPtr(Heap[1].Ptr, Arg.Align);

	if (Out == NULL || (unsigned long long int)Out % Arg.Align != 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: OldPtr: `%p', Align: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Unaligned pointer.                                                                                    |\n"
			"\t+=======================================================================================================+\n"
			"\tNewPtr: `%p'\n", Heap[1].Ptr, Arg.Align, Out
		);
		_exit(1);
	}

	(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: OldPtr: `%p', Align: `%zu', NewPtr: `%p'\n", Heap[1].Ptr, Arg.Align, Out);
}

static void RunTest__(struct BifrostHeap Heap[static TEST_HEAP_MAX]) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running BifrostAlign{Len,Ptr}() tests.                                                                        |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.Align = 4,
			.Bound = BifrostAlignLen(6, 4, 4),
		},
		{
			.Align = 8,
			.Bound = BifrostAlignLen(24, 24, 8),
		},
		{
			.Align = 3,
			.Bound = BifrostAlignLen(37, 144, 3),
		},
		{
			.Align = 61,
			.Bound = BifrostAlignLen(91, 256, 61),
		},
		{
			.Align = 101,
			.Bound = BifrostAlignLen(1009, 1000, 101),
		},
		{
			.Align = 37,
			.Bound = BifrostAlignLen(2101, 30000, 37),
		},
	};

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		Test__(Heap, Args[Index]);
	}
}

int main(void) {
	RunTest__(TestHeap);

	for (size_t Index = 0; Index < TEST_HEAP_MAX; Index += 1) {
		BifrostFree(TestHeap[Index].Ptr, TestHeap[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
