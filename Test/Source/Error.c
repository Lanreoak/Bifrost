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

#if defined(_WIN32)
	#define WIN32_LEAN_AND_MEAN (1)
	#include <windows.h>
#endif

struct TestArgs {
	int Inp;
	int Out;
};

static int TestMapError__(struct BifrostHeap *Heap, struct TestArgs Args) {
	int Error = BifrostMapError(Args.Inp);

	if (Error != Args.Out) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%d'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Args.Inp, Args.Out, strerror(Args.Out), Error, strerror(Error)
		);
		return -1;
	}

	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: Error '%d' -> errno '%d'\n", Args.Inp, Error);
	return 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BifrostMapError() tests.                                                                              |\n"
		"+===============================================================================================================+\n"
	);

	#if defined(_WIN32)
		struct TestArgs TestArgs[] = {
			{
				.Inp = ERROR_CANNOT_MAKE,
				.Out = ENOSPC,
			},
			{
				.Inp = ERROR_DISK_CHANGE,
				.Out = EXDEV,
			},
			{
				.Inp = ERROR_ACCOUNT_EXPIRED,
				.Out = EINVAL,
			},
		};
	#else
		struct TestArgs TestArgs[] = {
			{
				.Inp = E2BIG,
				.Out = EINVAL,
			},
			{
				.Inp = EPERM,
				.Out = EINVAL,
			},
			{
				.Inp = EINVAL,
				.Out = EINVAL,
			},
		};
	#endif

	for (size_t Index = 0; Index < BIFROST_ARRLEN(TestArgs); Index += 1) {
		(void)TestMapError__(Heap, TestArgs[Index]);
	}
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
		RunTest__(&Heap);
	return (BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0);
}
