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

struct TestArgs {
	void *Inp;
	size_t Align;
};

static void TestAlignPtr__(struct BifrostHeap *Heap, struct TestArgs Args) {
	uintptr_t Out = (uintptr_t)BifrostAlignPtr(Args.Inp, Args.Align);

	if ((Args.Align == 0 || Args.Inp == NULL) && Out != 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: OldPtr: '%p', Align: '%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Invalid pointer.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tNewPtr: '%p'\n", Args.Inp, Args.Align, (void *)Out
		);
		abort();
	}

	if (Out != 0 && Out % Args.Align != 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: OldPtr: '%p', Align: '%zu'\n"
			"\t+=======================================================================================================+\n"
			"\t| Unaligned pointer.                                                                                    |\n"
			"\t+=======================================================================================================+\n"
			"\tNewPtr: '%p'\n", Args.Inp, Args.Align, (void *)Out
		);
		abort();
	}

	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: OldPtr: '%p', Align: '%zu', NewPtr: '%p'\n", Args.Inp, Args.Align, (void *)Out);
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BifrostAlignPtr() tests.                                                                              |\n"
		"+===============================================================================================================+\n"
	);

	char Block[1024];

	struct TestArgs Args[] = {
		{
			.Inp = NULL,
			.Align = 8,
		},
		{
			.Inp = Block,
			.Align = 0,
		},
		{
			.Inp = &Block[23],
			.Align = 8,
		},
		{
			.Inp = &Block[9],
			.Align = 64,
		},
		{
			.Inp = &Block[442],
			.Align = 61,
		},
	};

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		TestAlignPtr__(Heap, Args[Index]);
	}
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return (RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0);
}
