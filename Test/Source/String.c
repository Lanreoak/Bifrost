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
	char *Ptr;
	char **OutL;
	char **OutR;
	const char *Delim;
};

static int TestSplitString__(struct BifrostHeap *Heap, struct BifrostToken *Token, struct TestArgs Args) {
	struct BifrostSlice Input = { .Ptr = Args.Ptr, .Len = strlen(Args.Ptr) };
	struct BifrostSlice Slice = { 0 };

	for (size_t Index = Token->Ind = 0; /* (* ~ *) */; Index += 1) {
		Slice.Ptr = Args.OutL[Index], Slice.Len = (Slice.Ptr != NULL) ? strlen(Slice.Ptr) : 0;

		if (Args.OutL[Index] != NULL) {
			if (BifrostSplit(Token, Input.Ptr, Input.Len, Args.Delim) == 0 && Token->Len == Slice.Len && memcmp(Token->Ptr, Slice.Ptr, Token->Len) == 0) {
				continue;
			}

			goto PrintSplitError;
		}

		if (BifrostSplit(Token, Input.Ptr, Input.Len, Args.Delim) != -1) {
		PrintSplitError:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: Ptr: '%s', Index: '%zu'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected Result.                                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tPtr: '%s', Len: '%zu'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual Result.                                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tPtr: '%.*s', Len: '%zu'\n", Input.Ptr, Index, Slice.Ptr, Slice.Len, (int)Token->Len, Token->Ptr, Token->Len
			);
			return -1;
		}

		break;
	}

	for (size_t Index = Token->Ind = 0; /* (* ~ *) */; Index += 1) {
		Slice.Ptr = Args.OutR[Index], Slice.Len = (Slice.Ptr != NULL) ? strlen(Slice.Ptr) : 0;

		if (Args.OutR[Index] != NULL) {
			if (BifrostRsplit(Token, Input.Ptr, Input.Len, Args.Delim) == 0 && Token->Len == Slice.Len && memcmp(Token->Ptr, Slice.Ptr, Token->Len) == 0) {
				continue;
			}

			goto PrintRsplitError;
		}

		if (BifrostRsplit(Token, Input.Ptr, Input.Len, Args.Delim) != -1) {
		PrintRsplitError:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: Ptr: '%s', Index: '%zu'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected Result.                                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tPtr: '%s', Len: '%zu'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual Result.                                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tPtr: '%.*s', Len: '%zu'\n", Input.Ptr, Index, Slice.Ptr, Slice.Len, (int)Token->Len, Token->Ptr, Token->Len
			);
			return -1;
		}

		break;
	}

	return BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: Ptr: '%s', Len: '%zu'\n", Input.Ptr, Input.Len), 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running Bifrost{Rs,S}plit() tests.                                                                            |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArgs Args[] = {
		{
			.Ptr = "",
			.OutL = (char *[]) { "", NULL },
			.OutR = (char *[]) { "", NULL },
			.Delim = "/",
		},
		{
			.Ptr = "/",
			.OutL = (char *[]) { "", "", NULL },
			.OutR = (char *[]) { "", "", NULL },
			.Delim = "/",
		},
		{
			.Ptr = "/home/user/Testing/",
			.OutL = (char *[]) { "", "home", "user", "Testing", "", NULL },
			.OutR = (char *[]) { "", "Testing", "user", "home", "", NULL },
			.Delim = "/",
		},
		{
			.Ptr = "/home/user/Testing",
			.OutL = (char *[]) { "", "home", "user", "Testing", NULL },
			.OutR = (char *[]) { "Testing", "user", "home", "", NULL },
			.Delim = "/",
		},
		{
			.Ptr = "/home/user/\f\n\t\nTesting\n/Example\n",
			.OutL = (char *[]) { "/home/user/", "Testing", "/Example", NULL },
			.OutR = (char *[]) { "/Example", "Testing", "/home/user/", NULL },
			.Delim = NULL,
		},
		{
			.Ptr = "/home/user/\f\n\t\nTesting\n/Example\n",
			.OutL = (char *[]) { "/home/user/", "Testing", "/Example", NULL },
			.OutR = (char *[]) { "/Example", "Testing", "/home/user/", NULL },
			.Delim = NULL,
		},
		{
			.Ptr = "/home/user/\f\n\r\nTesting\n/Example\n",
			.OutL = (char *[]) { "/home/user/", "Testing", "/Example", NULL },
			.OutR = (char *[]) { "/Example", "Testing", "/home/user/", NULL },
			.Delim = NULL,
		},
		{
			.Ptr = "/home/user/\f\n\t\rTesting\n/Example\n",
			.OutL = (char *[]) { "/home/user/", "Testing", "/Example", NULL },
			.OutR = (char *[]) { "/Example", "Testing", "/home/user/", NULL },
			.Delim = NULL,
		},
		{
			.Ptr = "/home/user/\f\nTesting\n/Example\n",
			.OutL = (char *[]) { "/home/user/", "Testing", "/Example", NULL },
			.OutR = (char *[]) { "/Example", "Testing", "/home/user/", NULL },
			.Delim = NULL,
		},
		{
			.Ptr = "/home/user/\fTesting\n/Example\n",
			.OutL = (char *[]) { "/home/user/", "Testing", "/Example", NULL },
			.OutR = (char *[]) { "/Example", "Testing", "/home/user/", NULL },
			.Delim = NULL,
		},
		{
			.Ptr = "/home/user/\fTesting\r/Example\n",
			.OutL = (char *[]) { "/home/user/", "Testing", "/Example", NULL },
			.OutR = (char *[]) { "/Example", "Testing", "/home/user/", NULL },
			.Delim = NULL,
		},
		{
			.Ptr = "/home/user/Testing\r/Example\n",
			.OutL = (char *[]) { "/home/user/Testing", "/Example", NULL },
			.OutR = (char *[]) { "/Example", "/home/user/Testing", NULL },
			.Delim = NULL,
		},
		{
			.Ptr = "/home/user/Testing/Example",
			.OutL = (char *[]) { "/home/user/Testing/Example", NULL },
			.OutR = (char *[]) { "/home/user/Testing/Example", NULL },
			.Delim = NULL,
		},
		{
			.Ptr = "/home/user/Testing\\r/Example",
			.OutL = (char *[]) { "/home/user/Testing\\r/Example", NULL },
			.OutR = (char *[]) { "/home/user/Testing\\r/Example", NULL },
			.Delim = NULL,
		},
		{
			.Ptr = "/home/user/Testing/Example",
			.OutL = (char *[]) { "/home/", "/Testing/Example", NULL },
			.OutR = (char *[]) { "/Testing/Example", "/home/", NULL },
			.Delim = "user",
		},
	};

	struct BifrostToken Token = { 0 };

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		TestSplitString__(Heap, &Token, Args[Index]);
	}
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}
