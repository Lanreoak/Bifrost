//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
//+=============================================================================================================+
//| This file is part of Bifrost: `https://codeberg.org/Lanre/Bifrost'.                                         |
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
//| `https://www.gnu.org/licenses'.                                                                             |
//+=============================================================================================================+

#include <string.h>

#include "Bifrost.h"

//+=============================================================================================================+
//| Checks if C is an ASCII alphanumeric character.                                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
int BifrostIsAlnum(char C) {
	return (BifrostIsAlpha(C) == 0 || BifrostIsDigit(C) == 0) ? 0 : -1;
}

//+=============================================================================================================+
//| Checks if C is an ASCII alphabetic character.                                                               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
int BifrostIsAlpha(char C) {
	return (BifrostIsLower(C) == 0 || BifrostIsUpper(C) == 0) ? 0 : -1;
}

//+=============================================================================================================+
//| Checks if C is a numeric digit, i.e., 0 through 9.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
int BifrostIsDigit(char C) {
	return (C >= '0' && C <= '9') ? 0 : -1;
}

//+=============================================================================================================+
//| Checks if C is an ASCII lowercase character.                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
int BifrostIsLower(char C) {
	return (C >= 'a' && C <= 'z') ? 0 : -1;
}

//+=============================================================================================================+
//| Checks if C is an ASCII whitespace character, i.e., space ( ), form-feed(\f), newline (\n), carriage        |
//| return (\r), horizontal tab (\t) and vertical tab (\v).                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
int BifrostIsSpace(char C) {
	return (C == ' ' || C == '\f' || C == '\n' || C == '\r' || C == '\t' || C == '\v') ? 0 : -1;
}

//+=============================================================================================================+
//| Checks if C is an ASCII uppercase character.                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
int BifrostIsUpper(char C) {
	return (C >= 'A' && C <= 'Z') ? 0 : -1;
}

//+=============================================================================================================+
//| Checks and converts C to its ASCII lowercase equivalent.                                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to convert.                                                                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will either return the converted character or the original one, if there is no lower case     |
//| equivalent.                                                                                                 |
//+=============================================================================================================+
char BifrostToLower(char C) {
	return (BifrostIsLower(C) == 0 || BifrostIsAlpha(C) == -1) ? C : C ^ 32;
}

//+=============================================================================================================+
//| Checks and converts C to its ASCII uppercase equivalent.                                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to convert.                                                                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will either return the converted character or the original one, if there is no upper case     |
//| equivalent.                                                                                                 |
//+=============================================================================================================+
char BifrostToUpper(char C) {
	return (BifrostIsUpper(C) == 0 || BifrostIsAlpha(C) == -1) ? C : C ^ 32;
}

//+=============================================================================================================+
//| Parses the provided string from the right, splitting it by the specified delimiter.                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Token:                                                                                                    |
//|   The structure to store the string slice of the parsed token into. Token must be passed in as a non-NULL   |
//|   pointer and Token must be zero-intialized before the calling this function.                               |
//|                                                                                                             |
//| - Ptr:                                                                                                      |
//|   The string to parse through. Ptr must be passed in as a non-NULL pointer.                                 |
//|                                                                                                             |
//| - Len:                                                                                                      |
//|   The amount of bytes to parse in Ptr.                                                                      |
//|                                                                                                             |
//| - Delim:                                                                                                    |
//|   The seperator to search for in Ptr. If Delim is passed in as NULL, this function will search for and      |
//|   and split Ptr by ASCII whitespace characters.                                                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return -1 if Len bytes have been parsed in Ptr, and will return 0 if not. Invalid        |
//| function parameters are not handled by this function.                                                       |
//+=============================================================================================================+
int BifrostRsplit(struct BifrostToken *Token, char *Ptr, size_t Len, const char *Delim) {
	if (Delim == NULL) {
		for (Token->Len = 0; Token->Ind < Len + 1; Token->Ind += 1) {
			if (Token->Ind == Len) {
				Token->Ptr = &Ptr[Len - Token->Ind];
				Token->Ind += 1;
				return (Token->Len == 0) ? -1 : 0;
			}

			if (BifrostIsSpace(Ptr[Len - Token->Ind - 1]) == -1) {
				Token->Len += 1;
				continue;
			}

			if (Token->Len != 0) {
				Token->Ptr = &Ptr[Len - Token->Ind];
				Token->Ind += 1;
				return 0;
			}
		}
	}
	else {
		size_t DelimLen = strlen(Delim);

		for (Token->Len = 0; Token->Ind < Len + 1; Token->Ind += 1, Token->Len += 1) {
			if (Token->Ind == Len) {
				Token->Ptr = &Ptr[Len - Token->Ind];
				Token->Ind += 1;
				return 0;
			}

			if (Token->Ind + DelimLen <= Len && memcmp(&Ptr[Len - Token->Ind - DelimLen], Delim, DelimLen) == 0) {
				Token->Ptr = &Ptr[Len - Token->Ind];
				Token->Ind += DelimLen;
				return 0;
			}
		}
	}

	return (Token->Ind > Len) ? -1 : 0;
}

//+=============================================================================================================+
//| Parses the provided string from the left, splitting it by the specified delimiter.                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Token:                                                                                                    |
//|   The structure to store the string slice of the parsed token into. Token must be passed in as a non-NULL   |
//|   pointer and Token must be zero-intialized before the calling this function.                               |
//|                                                                                                             |
//| - Ptr:                                                                                                      |
//|   The string to parse through. Ptr must be passed in as a non-NULL pointer.                                 |
//|                                                                                                             |
//| - Len:                                                                                                      |
//|   The amount of bytes to parse in Ptr.                                                                      |
//|                                                                                                             |
//| - Delim:                                                                                                    |
//|   The seperator to search for in Ptr. If Delim is passed in as NULL, this function will search for and      |
//|   and split Ptr by ASCII whitespace characters.                                                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return -1 if Len bytes have been parsed in Ptr, and will return 0 if not. Invalid        |
//| function parameters are not handled by this function.                                                       |
//+=============================================================================================================+
int BifrostSplit(struct BifrostToken *Token, char *Ptr, size_t Len, const char *Delim) {
	if (Delim == NULL) {
		for (Token->Len = 0; Token->Ind < Len + 1; Token->Ind += 1) {
			if (Token->Ind == Len) {
				Token->Ptr = &Ptr[Token->Ind - Token->Len];
				Token->Ind += 1;
				return (Token->Len == 0) ? -1 : 0;
			}

			if (BifrostIsSpace(Ptr[Token->Ind]) == -1) {
				Token->Len += 1;
				continue;
			}

			if (Token->Len != 0) {
				Token->Ptr = &Ptr[Token->Ind - Token->Len];
				Token->Ind += 1;
				return 0;
			}
		}
	}
	else {
		size_t DelimLen = strlen(Delim);

		for (Token->Len = 0; Token->Ind < Len + 1; Token->Ind += 1, Token->Len += 1) {
			if (Token->Ind == Len) {
				Token->Ptr = &Ptr[Token->Ind - Token->Len];
				Token->Ind += 1;
				return 0;
			}

			if (Token->Ind + DelimLen <= Len && memcmp(&Ptr[Token->Ind], Delim, DelimLen) == 0) {
				Token->Ptr = &Ptr[Token->Ind - Token->Len];
				Token->Ind += DelimLen;
				return 0;
			}
		}
	}

	return (Token->Ind > Len) ? -1 : 0;
}
