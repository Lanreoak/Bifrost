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
//| Parses and converts a string into an unsigned integer within the specified range.                           |
//|                                                                                                             |
//| Note that unlike the strto* family of functions, this function will reject strings beginning or ending      |
//| with whitespace.                                                                                            |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * InpPtr is the string containing the digits to parse.                                                      |
//| * OutPtr is a pointer to the integer to store the parsed digits into.                                       |
//| * TypeMin is the minimum valid value that the intended integer type in OutPtr can / should contain.         |
//| * TypeMax is the maximum valid value that the intended integer type in OutPtr can / should contain.         |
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
//| This function will return 0 on success, and if an error is detected, errno is set accordingly and -1 is     |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostParseUInt(const char *InpPtr, uintmax_t *OutPtr, uintmax_t TypeMin, uintmax_t TypeMax, int Base) {
	if (InpPtr[0] == '\0' || InpPtr[0] == ' ' || (Base != 0 && Base < 2) || Base > 36) {
		errno = EINVAL;
		return -1;
	}

	char *TmpStr = NULL;

	errno = 0;
	*OutPtr = strtoumax(InpPtr, &TmpStr, Base);

	if (errno != 0) {
		return -1;
	}

	if (TmpStr != NULL && TmpStr[0] != '\0') {
		errno = EINVAL;
		return -1;
	}

	if (*OutPtr < TypeMin || *OutPtr > TypeMax) {
		errno = ERANGE;
		return -1;
	}

	return 0;
}

//+-------------------------------------------------------------------------------------------------------------+
//| Parses and converts a string into a signed integer within the specified range.                              |
//|                                                                                                             |
//| Note that unlike the strto* family of functions, this function will reject strings beginning or ending      |
//| with whitespace.                                                                                            |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * InpPtr is the string containing the digits to parse.                                                      |
//| * OutPtr is a pointer to the integer to store the parsed digits into.                                       |
//| * TypeMin is the minimum valid value that the intended integer type in OutPtr can / should contain.         |
//| * TypeMax is the maximum valid value that the intended integer type in OutPtr can / should contain.         |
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
//| This function will return 0 on success, and if an error is detected, errno is set accordingly and -1 is     |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostParseSInt(const char *InpPtr, intmax_t *OutPtr, intmax_t TypeMin, intmax_t TypeMax, int Base) {
	if (InpPtr[0] == '\0' || InpPtr[0] == ' ' || (Base != 0 && Base < 2) || Base > 36) {
		errno = EINVAL;
		return -1;
	}

	char *TmpStr = NULL;

	errno = 0;
	*OutPtr = strtoimax(InpPtr, &TmpStr, Base);

	if (errno != 0) {
		return -1;
	}

	if (TmpStr != NULL && TmpStr[0] != '\0') {
		errno = EINVAL;
		return -1;
	}

	if (*OutPtr < TypeMin || *OutPtr > TypeMax) {
		errno = ERANGE;
		return -1;
	}

	return 0;
}
