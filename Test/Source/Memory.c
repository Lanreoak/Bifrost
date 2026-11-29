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
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

struct TestArg {
	size_t NewCap;
	int Free;
	unsigned int Flag;
	int Error;
	int Padding__;
};

struct DynArray {
	char **Ptr;
	size_t Len;
	size_t Cap;
};

struct BifrostHeap TestHeap[] = {
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
};

static void Test__(struct BifrostHeap Heap[static TEST_HEAP_MAX], struct DynArray *Array, struct TestArg Arg) {
	if (Arg.Free == 1) {
		BifrostFree(Array->Ptr, Array->Cap, sizeof(Array->Ptr[0]), 0);
		Array->Cap = 0;
		Array->Ptr = NULL;
	}

	struct Mem { char **Ptr; size_t Cap; } Old = {
		.Ptr = Array->Ptr,
		.Cap = Array->Cap,
	};

	int Error = BifrostAlloc(&Array->Ptr, &Array->Cap, sizeof(Array->Ptr[0]), Arg.NewCap, Arg.Flag);

	if (Error != Arg.Error) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: OldCap: `%zu', Requested: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", Old.Cap, Arg.NewCap, -Arg.Error, strerror(-Arg.Error), -Error, strerror(-Error)
		);
		_exit(1);
	}

	if ((Error < 0 && Array->Cap != Old.Cap) || (Error == 0 && Arg.NewCap != Array->Cap)) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: OldCap: `%zu', Requested: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tPtr: `%p', Cap: `%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tPtr: `%p', Cap: `%zu'\n", Old.Cap, Arg.NewCap, (void *)Old.Ptr, Old.Cap, (void *)Array->Ptr, Array->Cap
		);
		_exit(1);
	}

	if (Error == 0) {
		char Arg0[] = { "testing" };
		char Arg1[] = { "testing again" };

		Array->Ptr[0] = "testing";
		Array->Ptr[Array->Cap - 1] = "testing again";

		if (strcmp(Array->Ptr[0], Arg0) != 0 || strcmp(Array->Ptr[Array->Cap - 1], Arg1) != 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: OldCap: `%zu', Requested: `%zu'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected Result.                                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tArg0: `%s', Args1: `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual Result.                                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tArg0: `%s', Args1: `%s'\n", Old.Cap, Arg.NewCap, Arg0, Arg1, Array->Ptr[0], Array->Ptr[Array->Cap - 1]
			);
			_exit(1);
		}
	}

	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: OldCap: `%zu', Requested: `%zu', NewCap: `%zu'\n", Old.Cap, Arg.NewCap, Array->Cap);
}

static void RunTest__(struct BifrostHeap Heap[static TEST_HEAP_MAX]) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running BifrostAlloc() tests.                                                                                 |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.NewCap = PTRDIFF_MAX,
			.Flag = 0,
			.Free = 0,
			.Error = -EINVAL,
		},
		{
			.NewCap = PTRDIFF_MAX / 8,
			.Flag = 0,
			.Free = 0,
			.Error = -ERANGE,
		},
		{
			.NewCap = PTRDIFF_MAX,
			.Flag = BIFROST_MEM_RALLOC,
			.Free = 0,
			.Error = -EINVAL,
		},
		{
			.NewCap = PTRDIFF_MAX / 8,
			.Flag = BIFROST_MEM_RALLOC,
			.Free = 0,
			.Error = -ERANGE,
		},
		{
			.NewCap = 0,
			.Flag = BIFROST_MEM_RALLOC,
			.Free = 0,
			.Error = -EINVAL,
		},
		{
			.NewCap = 1024 * 1024 * 5,
			.Flag = 0,
			.Free = 0,
			.Error = 0,
		},
		{
			.NewCap = 1024,
			.Flag = 0,
			.Free = 0,
			.Error = -EINVAL,
		},
		{
			.NewCap = 1024,
			.Flag = 0,
			.Free = 1,
			.Error = 0,
		},
		{
			.NewCap = 1024,
			.Flag = BIFROST_MEM_ZEROED,
			.Free = 1,
			.Error = 0,
		},
		{
			.NewCap = 1024 * 1024,
			.Flag = BIFROST_MEM_ZEROED | BIFROST_MEM_RALLOC,
			.Free = 0,
			.Error = 0,
		},
		{
			.NewCap = 1024 * 1024,
			.Flag = BIFROST_MEM_ZEROED | BIFROST_MEM_RALLOC,
			.Free = 0,
			.Error = -EINVAL,
		},
		{
			.NewCap = 1024,
			.Flag = BIFROST_MEM_ZEROED | BIFROST_MEM_RALLOC,
			.Free = 0,
			.Error = -EINVAL,
		},
		{
			.NewCap = 1024 * 1024,
			.Flag = BIFROST_MEM_ZEROED | BIFROST_MEM_RALLOC,
			.Free = 1,
			.Error = 0,
		},
	};

	struct DynArray Array = { 0 };

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		Test__(Heap, &Array, Args[Index]);
	}

	BifrostFree(Array.Ptr, Array.Cap, sizeof(Array.Ptr[0]), BIFROST_MEM_ZEROED);
}

int main(void) {
	RunTest__(TestHeap);

	for (size_t Index = 0; Index < TEST_HEAP_MAX; Index += 1) {
		BifrostFree(TestHeap[Index].Ptr, TestHeap[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
