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

static void BifrostTestRealloc__(void **Buffer, size_t *BufCap, size_t Offset, size_t NewCap, int ExpRet, int Flag) {
	struct Memory {
		void *Buffer;
		size_t BufCap;
	} OldPtr = { .Buffer = *Buffer, .BufCap = *BufCap };

	int RetVal = BifrostRealloc(Buffer, BufCap, Offset, NewCap, Flag);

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
			OldPtr.BufCap, NewCap, Offset, -ExpRet, BifrostStrError(-ExpRet), -RetVal, BifrostStrError(-RetVal)
		);
		abort();
	}

	if (RetVal < 0) {
		if (*BufCap != NewCap || *BufCap == OldPtr.BufCap) {
			(void)fprintf(
				stderr,
				"[+] TEST PASSED: Reallocating OldCap: '%zu', NewCap: '%zu' Offset: '%zu' failed as expected\n",
				OldPtr.BufCap, NewCap, Offset
			);
			return;
		}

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
			OldPtr.BufCap, NewCap, Offset, OldPtr.Buffer, OldPtr.BufCap, *Buffer, *BufCap
		);
		abort();
	}

	if (*BufCap != NewCap) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: OldCap: '%zu', NewCap: '%zu', Offset: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"BufCap: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"BufCap: '%zu'\n\n",
			OldPtr.BufCap, NewCap, Offset, NewCap, *BufCap
		);
		abort();
	}

	(void)fprintf(stderr, "[+] TEST PASSED: Allocated memory OldCap: '%zu', 'NewCap: '%zu', Offset: '%zu'\n", OldPtr.BufCap, NewCap, Offset);
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostRealloc() tests.                                                                               |\n"
		"+===============================================================================================================+\n"
	);

	struct Array { struct BifrostString *ArrPtr; size_t ArrCap; } Array = { 0 };

	struct BifrostString String = {
		.StrPtr = (char []) { "I want to believe" },
		.StrLen = strlen(String.StrPtr),
		.StrCap = String.StrLen + 1,
	};

	BifrostTestRealloc__((void **)&Array.ArrPtr, &Array.ArrCap, sizeof(*Array.ArrPtr), 1024, 0, 0);
	{
		Array.ArrPtr[0] = Array.ArrPtr[1023] = String;

		// Test zeroing only the newly allocated range.
		BifrostTestRealloc__((void **)&Array.ArrPtr, &Array.ArrCap, sizeof(*Array.ArrPtr), 1024 * 2, 0, BIFROST_MEM_ZERO_RANGE);
		{
			if (memcmp(&Array.ArrPtr[0], &String, sizeof(*Array.ArrPtr)) != 0 || memcmp(&Array.ArrPtr[1023], &String, sizeof(*Array.ArrPtr)) != 0) {
				fprintf(stderr, "\n[-] TEST FAILED: Fatal error detected in '%s', Line: '%d'\n", __FILE__, __LINE__);
				abort();
			}
		};

		// Test zeroing the entire block.
		Array.ArrCap = 0;
		BifrostTestRealloc__((void **)&Array.ArrPtr, &Array.ArrCap, sizeof(*Array.ArrPtr), 1024 * 2, 0, BIFROST_MEM_ZERO_RANGE);
		{
			if (memcmp(&Array.ArrPtr[0], &String, sizeof(*Array.ArrPtr)) == 0 || memcmp(&Array.ArrPtr[1023], &String, sizeof(*Array.ArrPtr)) == 0) {
				fprintf(stderr, "\n[-] TEST FAILED: Fatal error detected in '%s', Line: '%d'\n", __FILE__, __LINE__);
				abort();
			}
		};
	};

	Array.ArrPtr[0] = Array.ArrPtr[1023] = String;
	{
		// Test failure when Array.ArrCap == NewCap.
		BifrostTestRealloc__((void **)&Array.ArrPtr, &Array.ArrCap, sizeof(*Array.ArrPtr), 1024 * 2, -EINVAL, BIFROST_MEM_ZERO_RANGE);

		// Test failure when Array.ArrCap < NewCap.
		BifrostTestRealloc__((void **)&Array.ArrPtr, &Array.ArrCap, sizeof(*Array.ArrPtr), 1024, -EINVAL, BIFROST_MEM_ZERO_RANGE);

		// Test failure when NewCap >= PTRDIFF_MAX.
		BifrostTestRealloc__((void **)&Array.ArrPtr, &Array.ArrCap, sizeof(*Array.ArrPtr), PTRDIFF_MAX, -EINVAL, BIFROST_MEM_ZERO_RANGE);

		// Test failure when (NewCap * Offset) >= PTRDIFF_MAX.
		BifrostTestRealloc__((void **)&Array.ArrPtr, &Array.ArrCap, sizeof(*Array.ArrPtr), PTRDIFF_MAX / 8, -ERANGE, BIFROST_MEM_ZERO_RANGE);

		if (memcmp(&Array.ArrPtr[0], &String, sizeof(*Array.ArrPtr)) != 0 || memcmp(&Array.ArrPtr[1023], &String, sizeof(*Array.ArrPtr)) != 0) {
			fprintf(stderr, "\n[-] TEST FAILED: Fatal error detected in '%s', Line: '%d'\n", __FILE__, __LINE__);
			abort();
		}
	};

	BifrostFree((void **)&Array.ArrPtr, Array.ArrCap, sizeof(*Array.ArrPtr), 0);
	return EXIT_SUCCESS;
}
