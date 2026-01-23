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
#include <stdarg.h>

//+=============================================================================================================+
//| Appends the specified string to the BifrostString structure, updating the StrLen field, (re)allocating      |
//| memory and updating the StrCap field as required.                                                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * String is the pointer to the structure to append the provided string to.                                  |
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
int BifrostAppendString(struct BifrostString *String, const char *Format, ...) {
	va_list Args;
	{
		va_start(Args, Format);
		va_end(Args);
	};

	int ReqLen = -1;
	{
		va_list Args__;
		va_copy(Args__, Args);

		if ((ReqLen = vsnprintf(NULL, 0, Format, Args__)) < 0) {
			return -errno;
		}
	};

	size_t NewCap = (size_t)ReqLen + String->StrLen + 1;

	if (String->StrCap < NewCap) {
		int RetVal = BifrostRealloc((void **)&String->StrPtr, &String->StrCap, sizeof(*String->StrPtr), NewCap, 0);

		if (RetVal < 0) {
			return RetVal;
		}
	}

	if (vsnprintf(String->StrPtr + String->StrLen, String->StrCap - String->StrLen, Format, Args) < ReqLen) {
		return -errno;
	}

	return (String->StrPtr[(String->StrLen += (size_t)ReqLen)] = '\0');
}
