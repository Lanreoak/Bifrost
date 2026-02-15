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
#include <ctype.h>
#include <errno.h>

//+=============================================================================================================+
//| Parses and converts the provided string into an (un)signed integer within the specified range. Note that    |
//| unlike the strto family of functions, this function will error when provided with a string that starts or   |
//| ends with whitespace.                                                                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPtr is the string containing the digits to parse.                                                      |
//| * OutPtr is a pointer to the integer to store the parsed digits into.                                       |
//| * TypeMin is the minimum valid value that the intended integer type in OutPtr can / should contain.         |
//| * TypeMax is the maximum valid value that the intended integer type in OutPtr can / should contain.         |
//| * Base is the base / radix to parse the contained digits in.                                                |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * InpPtr must be a non-NULL pointer to a non-empty, NUL terminated string.                                  |
//| * OutPtr must be a non-NULL pointer to an integer of type intmax_t or uintmax_t.                            |
//| * TypeMin must be < TypeMax.                                                                                |
//| * Per the requirements of the strto family of functions, Base must either be a value between 2 and 36       |
//|   inclusive, or the special value 0.                                                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostParseInt(const char *InpPtr, void *OutPtr, intmax_t TypeMin, uintmax_t TypeMax, int Base) {
	if (isspace((unsigned char)InpPtr[0]) != 0 || (Base != 0 && Base < 2) || Base > 36) {
		return -EINVAL;
	}

	union PtrType { uintmax_t *U; intmax_t *I; } PtrType = { OutPtr };

	errno = 0;
	char *TmpStr = NULL;

	if (TypeMin < 0) {
		*PtrType.I = strtoimax(InpPtr, &TmpStr, Base);

		if (errno != 0) {
			return -errno;
		}

		if (TmpStr != NULL && TmpStr[0] != '\0') {
			return -EINVAL;
		}

		if (*PtrType.I < TypeMin || *PtrType.I > (intmax_t)TypeMax) {
			return -ERANGE;
		}
	}
	else {
		*PtrType.U = strtoumax(InpPtr, &TmpStr, Base);

		if (errno != 0) {
			return -errno;
		}

		if (TmpStr != NULL && TmpStr[0] != '\0') {
			return -EINVAL;
		}

		if (*PtrType.U < (uintmax_t)TypeMin || *PtrType.U > TypeMax) {
			return -ERANGE;
		}
	}

	return 0;
}
