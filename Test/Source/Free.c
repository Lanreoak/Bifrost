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

static void BifrostTestFree__(size_t Capacity, int Flag) {
	struct BifrostString String = { 0 };

	int RetVal = BifrostMalloc((void **)&String.StrPtr, &String.StrCap, sizeof(*String.StrPtr), Capacity, 0);

	if (RetVal != 0) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: Capacity: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			Capacity, 0, BifrostStrError(0), -RetVal, BifrostStrError(-RetVal)
		);
		abort();
	}

	BifrostFree((void **)&String.StrPtr, String.StrCap, sizeof(*String.StrPtr), Flag);

	if ((Flag & BIFROST_MEM_NULL_AFTER) == BIFROST_MEM_NULL_AFTER && String.StrPtr != NULL) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Capacity: '%zu', Expected NULL pointer, Actual '%p'\n\n", Capacity, String.StrPtr);
		abort();
	}

	if ((Flag & BIFROST_MEM_NULL_AFTER) != BIFROST_MEM_NULL_AFTER && String.StrPtr == NULL) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Capacity: '%zu', Expected non-NULL pointer, Actual '%p'\n\n", Capacity, String.StrPtr);
		abort();
	}

	(void)fprintf(stderr, "[+] TEST PASSED: Capacity: '%zu'\n", Capacity);
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostFree() tests.                                                                                  |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArgs { size_t Capacity; int Flags; } TestArgs[] = {
		{
			.Capacity = 1024,
			.Flags = BIFROST_MEM_ZERO_RANGE
		},
		{
			.Capacity = 1024 * 1024 * 5,
			.Flags = BIFROST_MEM_ZERO_RANGE | BIFROST_MEM_NULL_AFTER
		},
		{
			.Capacity = 512,
			.Flags = BIFROST_MEM_NULL_AFTER
		},
	};

	for (size_t Index = 0; Index < BIFROST_ARRAY_SIZE(TestArgs); Index += 1) {
		BifrostTestFree__(TestArgs[Index].Capacity, TestArgs[Index].Flags);
	}

	return EXIT_SUCCESS;
}
