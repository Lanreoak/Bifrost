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
#include <limits.h>
#include <stdarg.h>

//+=============================================================================================================+
//| Appends the specified string to the BifrostString structure, (re)allocating String->Ptr and updating        |
//| String->Len and String->Cap as required.                                                                    |
//| Note that this function adds a terminating NUL byte to String->Ptr.                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * String is the pointer to the BifrostString structure to append the provided string to.                    |
//| * Format is the printf style format string to use for parsing the variadic arguments.                       |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * String, Format must be non-NULL pointers. Additionally, Format must contain a valid printf format         |
//|   string.                                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostStringConcat(struct BifrostString *String, const char *Format, ...) {
	va_list Args;

	va_start(Args, Format);
		int Len = vsnprintf(NULL, 0, Format, Args);
	va_end(Args);

	if (Len > 0) {
		if (String->Len >= SIZE_MAX - ((size_t)Len + 1)) {
			return -ERANGE;
		}

		size_t Cap = (size_t)Len + String->Len + 1;

		if (String->Cap < Cap) {
			int RetVal = BifrostRealloc((void **)&String->Ptr, &String->Cap, sizeof(*String->Ptr), Cap, 0);

			if (RetVal < 0) {
				return RetVal;
			}
		}

		va_start(Args, Format);
			int RetVal = vsnprintf(&String->Ptr[String->Len], String->Cap - String->Len, Format, Args);
		va_end(Args);

		if (RetVal != Len) {
			return -errno;
		}
	}

	return (Len < 0) ? -errno : (String->Ptr[String->Len += (size_t)Len] = '\0');
}
