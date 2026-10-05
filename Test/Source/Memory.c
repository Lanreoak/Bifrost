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
#include <stdlib.h>
#include <string.h>

struct TestArgs {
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

static void TestMemAlloc__(struct BifrostHeap *Heap, struct DynArray *Array, struct TestArgs Args) {
	if (Args.Free == 1) {
		BifrostMemFree(Array->Ptr, Array->Cap, sizeof(Array->Ptr[0]), 0);
		Array->Cap = 0; Array->Ptr = NULL;
	}

	struct Mem { char **Ptr; size_t Cap; } Old = {
		.Ptr = Array->Ptr,
		.Cap = Array->Cap,
	};

	int Error = BifrostMemAlloc((void **)&Array->Ptr, &Array->Cap, sizeof(Array->Ptr[0]), Args.NewCap, Args.Flag);

	if (Error != Args.Error) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: OldCap: '%zu', Requested: '%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Old.Cap, Args.NewCap, -Args.Error, strerror(-Args.Error), -Error, strerror(-Error)
		);
		abort();
	}

	if ((Error < 0 && Array->Cap != Old.Cap) || (Error == 0 && Args.NewCap != Array->Cap)) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: OldCap: '%zu', Requested: '%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tPtr: '%p', Cap: '%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tPtr: '%p', Cap: '%zu'\n", Old.Cap, Args.NewCap, (void *)Old.Ptr, Old.Cap, (void *)Array->Ptr, Array->Cap
		);
		abort();
	}

	if (Error == 0) {
		const char *Arg0 = (Array->Ptr[0] = "testing");
		const char *Arg1 = (Array->Ptr[Array->Cap - 1] = "testing again");

		if (strcmp(Array->Ptr[0], Arg0) != 0 || strcmp(Array->Ptr[Array->Cap - 1], Arg1) != 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: OldCap: '%zu', Requested: '%zu'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected Result.                                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tArg0: '%s', Args1: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual Result.                                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tArg0: '%s', Args1: '%s'\n", Old.Cap, Args.NewCap, Arg0, Arg1, Array->Ptr[0], Array->Ptr[Array->Cap - 1]
			);
			abort();
		}
	}

	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: OldCap: '%zu', Requested: '%zu', NewCap: '%zu'\n", Old.Cap, Args.NewCap, Array->Cap);
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BifrostMemAlloc() tests.                                                                              |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArgs Args[] = {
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
		TestMemAlloc__(Heap, &Array, Args[Index]);
	}

	BifrostMemFree(Array.Ptr, Array.Cap, sizeof(Array.Ptr[0]), BIFROST_MEM_ZEROED);
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}
