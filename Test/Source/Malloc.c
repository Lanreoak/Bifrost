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

static void BifrostTestMalloc__(void **Buffer, size_t *BufCap, size_t Offset, size_t NewCap, int ExpRet, int Flag) {
	struct Memory {
		void *Buffer;
		size_t BufCap;
	} OldPtr = { .Buffer = *Buffer, .BufCap = *BufCap };

	int RetVal = BifrostMalloc(Buffer, BufCap, Offset, NewCap, Flag);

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
				"[+] TEST PASSED: Allocating OldCap: '%zu', NewCap: '%zu' Offset: '%zu' failed as expected\n",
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
		"| Running BifrostMalloc() tests.                                                                                |\n"
		"+===============================================================================================================+\n"
	);

	struct BifrostString String = { 0 };
	{
		BifrostTestMalloc__((void **)&String.StrPtr, &String.StrCap, sizeof(*String.StrPtr), 1024 * 1024 * 5, 0, 0);
		{
			BifrostFree((void **)&String.StrPtr, String.StrCap, sizeof(*String.StrPtr), BIFROST_MEM_NULL_AFTER);
		};

		BifrostTestMalloc__((void **)&String.StrPtr, &String.StrCap, sizeof(*String.StrPtr), 1024, 0, BIFROST_MEM_ZERO_RANGE);
		{
			BifrostFree((void **)&String.StrPtr, String.StrCap, sizeof(*String.StrPtr), BIFROST_MEM_NULL_AFTER);
		};

		// Test failure when NewCap >= PTRDIFF_MAX.
		BifrostTestMalloc__((void **)&String.StrPtr, &String.StrCap, sizeof(*String.StrPtr), PTRDIFF_MAX, -EINVAL, 0);

		// Test failure when (NewCap * Offset) >= PTRDIFF_MAX.
		BifrostTestMalloc__((void **)&String.StrPtr, &String.StrCap, sizeof(*String.StrPtr), PTRDIFF_MAX / 8, -ENOMEM, 0);
	};

	struct Array { struct BifrostString *ArrPtr; size_t ArrCap; } Array = { 0 };
	{
		BifrostTestMalloc__((void **)&Array.ArrPtr, &Array.ArrCap, sizeof(*Array.ArrPtr), 1024 * 4, 0, BIFROST_MEM_ZERO_RANGE);
		{
			BifrostFree((void **)&Array.ArrPtr, Array.ArrCap, sizeof(*Array.ArrPtr), BIFROST_MEM_NULL_AFTER);
		};

		BifrostTestMalloc__((void **)&Array.ArrPtr, &Array.ArrCap, sizeof(*Array.ArrPtr), 1024 * 2, 0, 0);
		{
			BifrostFree((void **)&Array.ArrPtr, Array.ArrCap, sizeof(*Array.ArrPtr), BIFROST_MEM_NULL_AFTER);
		};

		// Test failure when NewCap >= PTRDIFF_MAX.
		BifrostTestMalloc__((void **)&Array.ArrPtr, &Array.ArrCap, sizeof(*Array.ArrPtr), PTRDIFF_MAX, -EINVAL, 0);

		// Test failure when (NewCap * Offset) >= PTRDIFF_MAX.
		BifrostTestMalloc__((void **)&Array.ArrPtr, &Array.ArrCap, sizeof(*Array.ArrPtr), PTRDIFF_MAX / 8, -ERANGE, BIFROST_MEM_ZERO_RANGE);
	};

	return EXIT_SUCCESS;
}
