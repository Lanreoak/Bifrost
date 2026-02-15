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

static void BifrostTestRealloc__(void **Ptr, size_t *Cap, size_t Offset, size_t NewCap, int ExpRet, int Flag) {
	struct Memory { void *Ptr; size_t Cap; } Old = {
		.Ptr = *Ptr,
		.Cap = *Cap,
	};

	int RetVal = BifrostRealloc(Ptr, Cap, Offset, NewCap, Flag);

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

	if (RetVal < 0 && (*Cap != NewCap || *Cap == Old.Cap)) {
		(void)fprintf(
			stderr,
			"[+] TEST PASSED: Reallocating OldCap: '%zu', NewCap: '%zu' Offset: '%zu' failed as expected\n",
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
			"Buffer: '%p', BufCap: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"Buffer: '%p', BufCap: '%zu'\n\n",
			Old.Cap, NewCap, Offset, Old.Ptr, Old.Cap, *Ptr, *Cap
		);
		abort();
	}

	(void)fprintf(stderr, "[+] TEST PASSED: Reallocated OldCap: '%zu', 'NewCap: '%zu', Offset: '%zu'\n", Old.Cap, NewCap, Offset);
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostRealloc() tests.                                                                               |\n"
		"+===============================================================================================================+\n"
	);

	struct Array { struct BifrostString *Ptr; size_t Cap; } Array = { 0 };

	struct BifrostString String = {
		.Ptr = (char []) { "I want to believe" },
		.Len = strlen(String.Ptr),
		.Cap = String.Len + 1,
	};

	BifrostTestRealloc__((void **)&Array.Ptr, &Array.Cap, sizeof(*Array.Ptr), 1024, 0, 0);
	{
		Array.Ptr[0] = Array.Ptr[1023] = String;

		// Test zeroing only the newly allocated range.
		BifrostTestRealloc__((void **)&Array.Ptr, &Array.Cap, sizeof(*Array.Ptr), 1024 * 2, 0, BIFROST_MEM_ERASE);
		{
			if (memcmp(&Array.Ptr[0], &String, sizeof(*Array.Ptr)) != 0 || memcmp(&Array.Ptr[1023], &String, sizeof(*Array.Ptr)) != 0) {
				fprintf(stderr, "\n[-] TEST FAILED: Fatal error detected in '%s', Line: '%d'\n", __FILE__, __LINE__);
				abort();
			}
		};

		// Test zeroing the entire block.
		Array.Cap = 0;
		BifrostTestRealloc__((void **)&Array.Ptr, &Array.Cap, sizeof(*Array.Ptr), 1024 * 2, 0, BIFROST_MEM_ERASE);
		{
			if (memcmp(&Array.Ptr[0], &String, sizeof(*Array.Ptr)) == 0 || memcmp(&Array.Ptr[1023], &String, sizeof(*Array.Ptr)) == 0) {
				fprintf(stderr, "\n[-] TEST FAILED: Fatal error detected in '%s', Line: '%d'\n", __FILE__, __LINE__);
				abort();
			}
		};
	};

	Array.Ptr[0] = Array.Ptr[1023] = String;
	{
		// Test failure when Array.ArrCap == NewCap.
		BifrostTestRealloc__((void **)&Array.Ptr, &Array.Cap, sizeof(*Array.Ptr), 1024 * 2, -EINVAL, BIFROST_MEM_ERASE);

		// Test failure when Array.ArrCap < NewCap.
		BifrostTestRealloc__((void **)&Array.Ptr, &Array.Cap, sizeof(*Array.Ptr), 1024, -EINVAL, BIFROST_MEM_ERASE);

		// Test failure when NewCap >= PTRDIFF_MAX.
		BifrostTestRealloc__((void **)&Array.Ptr, &Array.Cap, sizeof(*Array.Ptr), PTRDIFF_MAX, -EINVAL, BIFROST_MEM_ERASE);

		// Test failure when (NewCap * Offset) >= PTRDIFF_MAX.
		BifrostTestRealloc__((void **)&Array.Ptr, &Array.Cap, sizeof(*Array.Ptr), PTRDIFF_MAX / 8, -ERANGE, BIFROST_MEM_ERASE);

		if (memcmp(&Array.Ptr[0], &String, sizeof(*Array.Ptr)) != 0 || memcmp(&Array.Ptr[1023], &String, sizeof(*Array.Ptr)) != 0) {
			fprintf(stderr, "\n[-] TEST FAILED: Fatal error detected in '%s', Line: '%d'\n", __FILE__, __LINE__);
			abort();
		}
	};

	BifrostFree(Array.Ptr, Array.Cap, sizeof(*Array.Ptr), 0);
	return EXIT_SUCCESS;
}
