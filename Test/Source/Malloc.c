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

static void BifrostTestMalloc__(void **Ptr, size_t *Cap, size_t Offset, size_t NewCap, int ExpRet, int Flag) {
	struct Memory { void *Ptr; size_t Cap; } Old = {
		.Ptr = *Ptr,
		.Cap = (Cap == NULL) ? 0 : *Cap,
	};

	int RetVal = BifrostMalloc(Ptr, Cap, Offset, NewCap, Flag);

	if (ExpRet != RetVal) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: OldCap: '%zu', NewCap: '%zu', Offset: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			Old.Cap, NewCap, Offset, -ExpRet, strerror(-ExpRet), -RetVal, strerror(-RetVal)
		);
		abort();
	}

	Cap = (Cap == NULL) ? &NewCap : Cap;

	if (RetVal < 0 && (*Cap != NewCap || *Cap == Old.Cap)) {
		(void)fprintf(
			stderr,
			"[+] TEST PASSED: Allocating OldCap: '%zu', NewCap: '%zu' Offset: '%zu' failed as expected\n",
			Old.Cap, NewCap, Offset
		);
		return;
	}

	if (RetVal < 0 || *Cap != NewCap) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: OldCap: '%zu', NewCap: '%zu', Offset: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"Ptr: '%p', Cap: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"Ptr: '%p', Cap: '%zu'\n\n",
			Old.Cap, NewCap, Offset, Old.Ptr, Old.Cap, *Ptr, *Cap
		);
		abort();
	}

	(void)fprintf(stderr, "[+] TEST PASSED: Allocated OldCap: '%zu', 'NewCap: '%zu', Offset: '%zu'\n", Old.Cap, NewCap, Offset);
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostMalloc() tests.                                                                                |\n"
		"+===============================================================================================================+\n"
	);

	struct BifrostString String = { 0 };
	{
		// Test failure when NewCap >= PTRDIFF_MAX.
		BifrostTestMalloc__((void **)&String.Ptr, &String.Cap, sizeof(*String.Ptr), PTRDIFF_MAX, -EINVAL, 0);

		// Test failure when (NewCap * Offset) >= PTRDIFF_MAX.
		BifrostTestMalloc__((void **)&String.Ptr, &String.Cap, sizeof(*String.Ptr), PTRDIFF_MAX / 8, -ENOMEM, 0);
	};

	struct Array { struct BifrostString *Ptr; size_t Cap; } Array = { 0 };
	{
		// Test failure when NewCap >= PTRDIFF_MAX.
		BifrostTestMalloc__((void **)&Array.Ptr, &Array.Cap, sizeof(*Array.Ptr), PTRDIFF_MAX, -EINVAL, BIFROST_MEM_ERASE);

		// Test failure when (NewCap * Offset) >= PTRDIFF_MAX.
		BifrostTestMalloc__((void **)&Array.Ptr, &Array.Cap, sizeof(*Array.Ptr), PTRDIFF_MAX / 8, -ERANGE, 0);
	};

	BifrostTestMalloc__((void **)&String.Ptr, &String.Cap, sizeof(*String.Ptr), 1024 * 1024 * 5, 0, 0);
	{
		String.Ptr[String.Cap - 1] = 'a';
		BifrostFree(String.Ptr, String.Cap, sizeof(*String.Ptr), BIFROST_MEM_ERASE);
	};

	BifrostTestMalloc__((void **)&String.Ptr, &String.Cap, sizeof(*String.Ptr), 1024, 0, BIFROST_MEM_ERASE);
	{
		String.Ptr[String.Cap - 1] = 't';
		BifrostFree(String.Ptr, String.Cap, sizeof(*String.Ptr), 0);
	};

	BifrostTestMalloc__((void **)&String.Ptr, NULL, sizeof(*String.Ptr), 1024 * 2, 0, BIFROST_MEM_ERASE);
	{
		String.Ptr[String.Cap - 1] = 'p';
		BifrostFree(String.Ptr, String.Cap, sizeof(*String.Ptr), 0);
	};

	BifrostTestMalloc__((void **)&Array.Ptr, &Array.Cap, sizeof(*Array.Ptr), 1024 * 4, 0, BIFROST_MEM_ERASE);
	{
		Array.Ptr[Array.Cap - 1] = (struct BifrostString) { .Ptr = NULL, .Len = 2322, .Cap = 2323 };
		BifrostFree(Array.Ptr, Array.Cap, sizeof(*Array.Ptr), BIFROST_MEM_ERASE);
	};

	BifrostTestMalloc__((void **)&Array.Ptr, &Array.Cap, sizeof(*Array.Ptr), 1024 * 2, 0, 0);
	{
		Array.Ptr[Array.Cap - 1] = (struct BifrostString) { .Ptr = NULL, .Len = 2321, .Cap = 2322 };
		BifrostFree(Array.Ptr, Array.Cap, sizeof(*Array.Ptr), 0);
	};

	return EXIT_SUCCESS;
}
