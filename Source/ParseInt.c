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
#include <inttypes.h>

//+=============================================================================================================+
//| Parses and converts the provides string into an (un)signed integer within the specified range.              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Inp:                                                                                                      |
//|   The string containing the digits to parse. Inp must be passed in as a non-NULL pointer to a non-empty,    |
//|   NUL terminated string, without leading or trailing whitespaces.                                           |
//|                                                                                                             |
//| * Out:                                                                                                      |
//|   The integer to store the parsed digits into. Out must be passed in as a non-NULL pointer to an integer    |
//|   of type intmax_t or uintmax_t.                                                                            |
//|                                                                                                             |
//| * Min:                                                                                                      |
//|   The minimum valid value that Out[0] can contain.                                                          |
//|                                                                                                             |
//| * Max:                                                                                                      |
//|   The maximum valid value that Out[0] can contain.                                                          |
//|                                                                                                             |
//| * Base:                                                                                                     |
//|   The base / radix to parse the input digits as. Base must be a value between 2 and 36 inclusive.           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostParseInt(const char *Inp, void *Out, intmax_t Min, uintmax_t Max, int Base) {
	if (Inp == NULL || Inp[0] == '\0' || BifrostIsSpace(Inp[0]) == 0 || Out == NULL || Base < 2 || Base > 36) {
		return -EINVAL;
	}

	union PtrType { uintmax_t *U; intmax_t *I; } PtrType = { Out };

	errno = 0;
	char *TmpStr = NULL;

	if (Min < 0) {
		if (Min >= (intmax_t)Max) {
			return -EINVAL;
		}

		*PtrType.I = strtoimax(Inp, &TmpStr, Base);

		if (errno != 0) {
			return -errno;
		}

		if (TmpStr != NULL && TmpStr[0] != '\0') {
			return -EINVAL;
		}

		if (*PtrType.I < Min || *PtrType.I > (intmax_t)Max) {
			return -ERANGE;
		}
	}
	else {
		if ((uintmax_t)Min >= Max) {
			return -EINVAL;
		}

		*PtrType.U = strtoumax(Inp, &TmpStr, Base);

		if (errno != 0) {
			return -errno;
		}

		if (TmpStr != NULL && TmpStr[0] != '\0') {
			return -EINVAL;
		}

		if (*PtrType.U < (uintmax_t)Min || *PtrType.U > Max) {
			return -ERANGE;
		}
	}

	return 0;
}
