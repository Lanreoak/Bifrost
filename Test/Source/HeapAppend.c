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
#include <string.h>

struct TestArgs {
	struct BifrostSlice Res;
	int Error;
	int Padding__;
};

static int TestHeapAppend__(struct BifrostHeap *Heap, struct TestArgs Args, int Error) {
	if (Args.Error != Error) {
		(void)fprintf(stderr,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Args.Res.Ptr, -Args.Error, strerror(-Args.Error), -Error, strerror(-Error)
		);
		return -1;
	}

	if (Error == 0 && (Args.Res.Len != Heap->Len || memcmp(Heap->Ptr, Args.Res.Ptr, Heap->Len) != 0)) {
		(void)fprintf(stderr,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: '%zu', Ptr: '%.*s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: '%zu', Ptr: '%.*s'\n", Args.Res.Ptr, Args.Res.Len, (int)Args.Res.Len, Args.Res.Ptr, Heap->Len, (int)Heap->Len, Heap->Ptr
		);
		return -1;
	}

	return fprintf(stderr, "[+] TEST PASSED: '%s'\n", Args.Res.Ptr), 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)fprintf(stderr,
		"+===============================================================================================================+\n"
		"| Running BifrostHeapAppend() tests.                                                                            |\n"
		"+===============================================================================================================+\n"
	);

	{
		struct TestArgs Args = {
			.Res = {
				.Ptr = "TestStr: '0;38;2;71;128;97', TestInt: '232323'",
				.Len = strlen(Args.Res.Ptr),
			},
			.Error = 0,
		};

		(void)TestHeapAppend__(Heap, Args, BifrostHeapAppend(Heap, "TestStr: '%s', TestInt: '%zu'", "0;38;2;71;128;97", (size_t)232323));
	}
	{
		struct TestArgs Args = {
			.Res = {
				.Ptr = "TestStr: '0;38;2;71;128;97', TestInt: '232323' Testing 124, TestStr: '0;38;2;71;128;97', TestInt: '232323'",
				.Len = strlen(Args.Res.Ptr),
			},
			.Error = 0,
		};

		(void)TestHeapAppend__(Heap, Args, BifrostHeapAppend(Heap, " Testing 124, TestStr: '%s', TestInt: '%d'", "0;38;2;71;128;97", 232323));
	}
	{
		struct TestArgs Args = {
			.Res = {
				.Ptr = "Testing 124, TestStr: '0;38;2;71;128;97', TestInt: '232323'\r\n",
				.Len = strlen(Args.Res.Ptr),
			},
			.Error = 0,
		};

		(void)TestHeapAppend__(Heap, Args, BifrostHeapAppend((Heap->Len = 0, Heap), "Testing 124, TestStr: '%s', TestInt: '%d'\r\n", "0;38;2;71;128;97", 232323));
	}
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}
