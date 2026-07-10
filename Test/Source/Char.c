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

struct TestArgs {
	int Arg;
	int Inp;
	int Out;
	int Padding__;
};

static int TestChar__(struct BifrostHeap *Heap, struct TestArgs Args) {
	if (Args.Inp != Args.Out) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%c'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tOut: [%d]\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tOut: [%d]\n", Args.Arg, (int)Args.Inp, (int)Args.Out
		);
		return -1;
	}

	return BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: '%c' -> [%d]\n", Args.Arg, (int)Args.Out), 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running CharType tests.                                                                                       |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArgs Args[] = {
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
		(void)TestChar__(Heap, Args[Index]);
	}
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}
