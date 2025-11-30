//+-------------------------------------------------------------------------------------------------------------+
//| Copyright (C) 2025 Kolade Ayomide                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
//| This file is part of libbifrost: <https://codeberg.org/lanre/bifrost/>.                                     |
//+-------------------------------------------------------------------------------------------------------------+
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
//+-------------------------------------------------------------------------------------------------------------+

#include <errno.h>
#include <bifrost.h>

//+-------------------------------------------------------------------------------------------------------------+
//| Parses and converts a string into an integer within the specified range and handles encountered errors.     |
//|                                                                                                             |
//| Note that unlike the strto* family of functions, this function will reject strings beginning or ending      |
//| with whitespace.                                                                                            |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * InpPtr is the string containing the digits to parse.                                                      |
//| * OutPtr is a pointer to the integer to store the parsed digits into.                                       |
//| * TypeMin is the minimum valid value that the integer type in OutPtr can contain. i.e., INT_MIN if OutPtr   |
//|   refers to an signed int.                                                                                  |
//| * TypeMax is the maximum valid value that the integer type in OutPtr can contain. i.e., INT_MAX if OutPtr   |
//|   refers to an signed int.                                                                                  |
//| * Base is the base / radix to parse the contained digits in.                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * InpPtr, OutPtr must be non-NULL pointers. Additionally, InpPtr must be a non-empty, NUL terminated        |
//|   string.                                                                                                   |
//| * TypeMin must be < TypeMax. Additionally TypeMin and TypeMax must be within the range of values that       |
//|   can be represented by the integer referred to by OutPtr.                                                  |
//| * Per the requirements of the strto* family of functions, Base must either be a value between 2 and 36      |
//|   inclusive, or the special value 0.                                                                        |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and if an error is detected, errno is set accordingly, OutPtr is    |
//| is set to an integer that is the first invalid character detected in the input string, and -1 is returned   |
//| instead.                                                                                                    |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostParseInt(const char *InpPtr, void *OutPtr, intmax_t TypeMin, uintmax_t TypeMax, int Base) {
	if (InpPtr[0] == '\0' || (Base != 0 && Base < 2) || Base > 36) {
		errno = EINVAL;
		return -1;
	}

	char *TmpStr = NULL;
	errno = 0;

	if (TypeMin < 0) {
		if (InpPtr[0] == ' ') {
			errno = EINVAL;
			((intmax_t *)OutPtr)[0] = (signed char)InpPtr[0];
			return -1;
		}

		intmax_t TmpInt = strtoimax(InpPtr, &TmpStr, Base);

		if (errno != 0) {
			return -1;
		}

		if (TmpStr != NULL && TmpStr[0] != '\0') {
			errno = EINVAL;
			((intmax_t *)OutPtr)[0] = (signed char)TmpStr[0];
			return -1;
		}

		if (TmpInt < TypeMin || TmpInt > (intmax_t)TypeMax) {
			errno = ERANGE;
			return -1;
		}

		((intmax_t *)OutPtr)[0] = TmpInt;
	}
	else {
		if (InpPtr[0] == ' ') {
			errno = EINVAL;
			((uintmax_t *)OutPtr)[0] = (unsigned char)InpPtr[0];
			return -1;
		}

		uintmax_t TmpInt = strtoumax(InpPtr, &TmpStr, Base);

		if (errno != 0) {
			return -1;
		}

		if (TmpStr != NULL && TmpStr[0] != '\0') {
			errno = EINVAL;
			((uintmax_t *)OutPtr)[0] = (unsigned char)TmpStr[0];
			return -1;
		}

		if (TmpInt < (uintmax_t)TypeMin || TmpInt > TypeMax) {
			errno = ERANGE;
			return -1;
		}

		((uintmax_t *)OutPtr)[0] = TmpInt;
	}

	return 0;
}
