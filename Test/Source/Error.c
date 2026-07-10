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
#include <unistd.h>

#if defined(_WIN32)
	#if !defined(WIN32_LEAN_AND_MEAN)
		#define WIN32_LEAN_AND_MEAN (1)
	#endif
	#include <windows.h>
#endif

struct TestArgs {
	unsigned int Inp;
	int Out;
};

static int TestMapError__(struct BifrostHeap *Heap, struct TestArgs Args) {
	int Error = BifrostMapError(Args.Inp);

	if (Error != Args.Out) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%u'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tError: '%03d', Description: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tError: '%03d', Description: '%s'\n", Args.Inp, Args.Out, strerror(Args.Out), Error, strerror(Error)
		);
		return -1;
	}

	return BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: Error '%d' -> errno '%d'\n", Args.Inp, Error), 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BifrostMapError() tests.                                                                              |\n"
		"+===============================================================================================================+\n"
	);

#if defined(_WIN32)
	struct TestArgs Args[] = {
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
	struct TestArgs Args[] = {
		{
			.Inp = E2BIG,
			.Out = ENOSYS,
		},
		{
			.Inp = EPERM,
			.Out = ENOSYS,
		},
		{
			.Inp = EINVAL,
			.Out = ENOSYS,
		},
	};
#endif

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		(void)TestMapError__(Heap, Args[Index]);
	}
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}
