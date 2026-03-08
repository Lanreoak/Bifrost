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

#if defined(_WIN32)

#include <ctype.h>

//+=============================================================================================================+
//| Replaces all UNIX style path seperators in Path->Ptr with the Windows equivalent.                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the BifrostSlice structure containing the filepath to process.                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Path->Ptr must be a non-empty, (optionally) NUL terminated string, and Path->Len must be the exact        |
//|   length of that string, excluding the terminating NUL byte.                                                |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostReplacePathSep__(struct BifrostSlice *Path) {
	struct BifrostString String = { 0 };
	{
		int RetVal = BifrostMalloc((void **)&String.Ptr, &String.Cap, sizeof(*String.Ptr), Path->Len + 1, 0);

		if (RetVal < 0) {
			return RetVal;
		}
	};

	(void)memcpy(String.Ptr, Path->Ptr, (String.Len = Path->Len));
	Path->Ptr = String.Ptr;

	while (String.Len > 0) {
		if (String.Ptr[String.Len -= 1] == '/') {
			String.Ptr[String.Len] = BIFROST_PATHSEP;
		}
	}

	return 0;
}

//+=============================================================================================================+
//| Checks if the provided filepath begins with the prefix '\\?' or '\??'.                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the string containing the filepath to check.                                                       |
//| * Len is the number of characters / bytes stored in Ptr.                                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-empty, (optionally) NUL terminated string, and Len must be the exact length of that     |
//|   string, excluding the terminating NUL byte.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path begins with the matched prefix and -1 if not.                       |
//+=============================================================================================================+
static int BifrostPrefixIsRootLocal__(const char *Ptr, size_t Len) {
	if (Len >= 3 && Ptr[0] == BIFROST_PATHSEP && (Ptr[0] == Ptr[1] || Ptr[1] == '?') && Ptr[2] == '?') {
		if (Len == 3 || Ptr[0] == Ptr[3]) {
			return 0;
		}
	}

	return -1;
}

//+=============================================================================================================+
//| Checks if the provided filepath begins with the prefix '\\.' .                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the string containing the filepath to check.                                                       |
//| * Len is the number of characters / bytes stored in Ptr.                                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-empty, (optionally) NUL terminated string, and Len must be the exact length of that     |
//|   string, excluding the terminating NUL byte.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path begins with the matched prefix and -1 if not.                       |
//+=============================================================================================================+
static int BifrostPrefixIsLocalDevice__(const char *Ptr, size_t Len) {
	if (Len >= 3 && Ptr[0] == BIFROST_PATHSEP && Ptr[0] == Ptr[1] && Ptr[2] == '.') {
		if (Len == 3 || Ptr[0] == Ptr[3]) {
			return 0;
		}
	}

	return -1;
}

//+=============================================================================================================+
//| Checks if the provided filepath begins with the prefix 'X:' or 'X:\', where X is an ASCII letter.           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the string containing the filepath to check.                                                       |
//| * Len is the number of characters / bytes stored in Ptr.                                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-empty, (optionally) NUL terminated string, and Len must be the exact length of that     |
//|   string, excluding the terminating NUL byte.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path begins with the matched prefix and -1 if not.                       |
//+=============================================================================================================+
static int BifrostPrefixIsDriveLetter__(const char *Ptr, size_t Len) {
	if (Len >= 2 && (islower((unsigned char)Ptr[0]) != 0 || isupper((unsigned char)Ptr[0]) != 0) && Ptr[1] == ':') {
		if (Len == 2 || Ptr[2] == BIFROST_PATHSEP) {
			return 0;
		}
	}

	return -1;
}

//+=============================================================================================================+
//| Checks if the provided filepath begins with the prefix '\\server\share'.                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the string containing the filepath to check.                                                       |
//| * Len is the number of characters / bytes stored in Ptr.                                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-empty, (optionally) NUL terminated string, and Len must be the exact length of that     |
//|   string, excluding the terminating NUL byte.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path begins with the matched prefix and -1 if not.                       |
//+=============================================================================================================+
static int BifrostPrefixIsUncAbsolute__(const char *Ptr, size_t Len) {
	if (Len >= 2 && Ptr[0] == BIFROST_PATHSEP && Ptr[0] == Ptr[1]) {
		return 0;
	}

	return -1;
}

//+=============================================================================================================+
//| Checks if the provided filepath begins with the prefix '\' .                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the string containing the filepath to check.                                                       |
//| * Len is the number of characters / bytes stored in Ptr.                                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-empty, (optionally) NUL terminated string, and Len must be the exact length of that     |
//|   string, excluding the terminating NUL byte.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path begins with the matched prefix and -1 if not.                       |
//+=============================================================================================================+
static int BifrostPrefixIsFsystemRoot__(const char *Ptr, size_t Len) {
	if (Len >= 1 && Ptr[0] == BIFROST_PATHSEP && (Len == 1 || Ptr[0] != Ptr[1])) {
		return 0;
	}

	return -1;
}

//+=============================================================================================================+
//| Normalizes the prefix of the UNC absolute filepath in Path->Ptr.                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the BifrostSlice structure containing the UNC absolute filepath to process.                       |
//| * String is the BifrostString structure to store the normalized path prefix into.                           |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * String, Path must be non-NULL pointers.                                                                   |
//| * Path->Ptr must be a non-empty, (optionally) NUL terminated string, and Path->Len must be the exact        |
//|   length of that string, excluding the terminating NUL byte.                                                |
//| * String->Cap must be >= Path->Len + 1.                                                                     |
//| * Path->Ptr must contain a filepath with the UNC absolute path prefix.                                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
static void BifrostProcessUncPrefix__(struct BifrostSlice *Path, struct BifrostString *String) {
	String->Ptr[0] = (String->Ptr[1] = BIFROST_PATHSEP);

	String->Len = 2;
	struct BifrostSlice Token = { 0 };

	for (size_t Cursor = 0, Seen = 0; Cursor < Path->Len + 1; Cursor += 1) {
		if (Path->Ptr[Cursor] != BIFROST_PATHSEP && Cursor != Path->Len) {
			Token.Len += 1;
			continue;
		}

		if (Token.Len == 0) {
			continue;
		}

		Token.Ptr = &Path->Ptr[Cursor - Token.Len];

		if (Token.Ptr[0] == '.' && (Token.Len == 1 || (Token.Ptr[1] == '.' && Token.Len == 2))) {
			break;
		}

		(void)memcpy(&String->Ptr[String->Len], Token.Ptr, Token.Len);
		String->Len += Token.Len;

		if (Cursor != Path->Len) {
			String->Ptr[String->Len] = BIFROST_PATHSEP;
			String->Len += 1;
		}

		if ((Seen += 1) == 2 || Cursor == Path->Len) {
			// Copy the remaining path components (non-prefix) into String->Ptr to preserve it.
			(void)memcpy(&String->Ptr[String->Len], &Path->Ptr[Cursor], Path->Len - Cursor);

			// Copy the full filepath with the normalized prefix back into Path->Ptr.
			(void)memcpy((void *)Path->Ptr, String->Ptr, (Path->Len = String->Len + Path->Len - Cursor));
			break;
		}

		Token.Len = 0;
	}
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif

//+=============================================================================================================+
//| Checks if the last filepath component in String is the parent directory (..) component.                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * String is the BifrostString structure containing the filepath to check.                                   |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * String->Ptr must be a non-empty, (optionally) NUL terminated string, and String->Len must be the exact    |
//|   length of that string, excluding the terminating NUL byte.                                                |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the last component is the parent directory component and -1 if not.          |
//+=============================================================================================================+
static int BifrostLastCompIsParentDir__(struct BifrostString *String) {
	if (String->Len >= 3) {
		struct BifrostSlice Slice = { 0 };
		char Tmp[5] = { BIFROST_PATHSEP, '.', '.', BIFROST_PATHSEP, '\0' };

		Slice.Len = (String->Len == 3) ? 3 : 4;
		Slice.Ptr = &String->Ptr[String->Len - Slice.Len];

		if (memcmp(Slice.Ptr, &Tmp[4 - Slice.Len], Slice.Len) == 0) {
			return 0;
		}
	}

	return -1;
}

//+=============================================================================================================+
//| NUL terminates String->Ptr, saves the path prefix length as required and returns RetVal.                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the BifrostSlice structure containing the memory to free.                                         |
//| * Prefix__ is the length of prefix of the filepath stored in String.                                        |
//| * Prefix is the pointer to the integer to store the path prefix length into. This parameter should be       |
//|   NULL if the prefix information is not needed.                                                             |
//| * String is the BifrostString structure containing the normalized filepath.                                 |
//| * RetVal is the value to return from this function.                                                         |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * String, String->Ptr must be non-NULL pointers.                                                            |
//| * Path.Ptr must either be NULL or a valid pointer to allocated memory.                                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for RetVal.                                           |
//+=============================================================================================================+
static int BifrostExitNormPath__(struct BifrostSlice Path, size_t Prefix__, size_t *Prefix, struct BifrostString *String, int RetVal) {
	if (String->Len == 0) {
		String->Ptr[0] = '.';
		String->Len += 1;
	}

	(void)Path;
	String->Ptr[String->Len] = '\0';

	#if defined(_WIN32)
		BifrostFree((void *)Path.Ptr, Path.Len + 1, sizeof(*Path.Ptr), BIFROST_MEM_ERASE);
	#endif

	if (Prefix != NULL) {
		*Prefix = Prefix__;
	}

	return RetVal;
}

//+=============================================================================================================+
//| Detects and handles filepath prefixes and their conventions.                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the BifrostSlice structure containing the filepath to check.                                      |
//| * Prefix__ is the pointer to store the length of filepath prefix into.                                      |
//| * String is the BifrostString structure to store the filepath prefix into.                                  |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * String, Prefix__ must be non-NULL pointers.                                                               |
//| * Path->Ptr must be a non-empty, (optionally) NUL terminated string, and Path->Len must be the exact        |
//|   length of that string, excluding the terminating NUL byte.                                                |
//| * String->Cap must be >= Path->Len + 1.                                                                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostProcessPathPrefix__(struct BifrostSlice *Path, size_t *Prefix__, struct BifrostString *String) {
	#if defined(_WIN32)
		int RetVal = BifrostReplacePathSep__(Path);

		if (RetVal < 0) {
			return RetVal;
		}
		else if (BifrostPrefixIsLocalDevice__(Path->Ptr, Path->Len) == 0) {
			(void)memcpy(String->Ptr, Path->Ptr, (String->Len = (Path->Len == 3) ? 3 : 4));
		}
		else if (BifrostPrefixIsDriveLetter__(Path->Ptr, Path->Len) == 0) {
			(void)memcpy(String->Ptr, Path->Ptr, (String->Len = (Path->Len == 2) ? 2 : 3));
		}
		else if (BifrostPrefixIsUncAbsolute__(Path->Ptr, Path->Len) == 0) {
			BifrostProcessUncPrefix__(Path, String);
		}
		else if (BifrostPrefixIsFsystemRoot__(Path->Ptr, Path->Len) == 0) {
			String->Ptr[0] = BIFROST_PATHSEP;
			String->Len = 1;
		}
		else {
			// No filepath prefix.
			String->Len = 0;
		}
	#else
		if (Path->Len == 0 || Path->Ptr[0] != BIFROST_PATHSEP) {
			String->Len = 0;
		}
		else if (Path->Ptr[0] == Path->Ptr[1] && (Path->Len == 2 || Path->Ptr[0] != Path->Ptr[2])) {
			String->Ptr[0] = (String->Ptr[1] = BIFROST_PATHSEP);
			String->Len = 2;
		}
		else {
			String->Ptr[0] = BIFROST_PATHSEP;
			String->Len = 1;
		}
	#endif

	*Prefix__ = String->Len;
	return 0;
}

//+=============================================================================================================+
//| Normalizes a filepath, eliminating parent directory components (..), current directory components (.),      |
//| and multiple path seperators, while being aware of filepath prefixes and their conventions.                 |
//| Note that String->Len is set to 0 before storing data in String->Ptr, and that String->Ptr is NUL           |
//| terminated by this function.                                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the BifrostSlice structure containing the filepath to normalize.                                  |
//| * Prefix is the pointer to the integer to store the path prefix length into. This parameter should be       |
//|   NULL if the prefix information is not needed.                                                             |
//| * String is the BifrostString structure to store the normalized filepath into.                              |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * String must be a non-NULL pointer.                                                                        |
//| * Path.Ptr must be a non-empty, (optionally) NUL terminated string, and Path.Len must be the exact length   |
//|   of that string, excluding the terminating NUL byte.                                                       |
//| * Per the requirements of BifrostRealloc(), (Path.Len + 1) must be < (PTRDIFF_MAX - 1).                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostNormPath(struct BifrostSlice Path, size_t *Prefix, struct BifrostString *String) {
	if (Path.Len + 1 > String->Cap) {
		int RetVal = BifrostRealloc((void **)&String->Ptr, &String->Cap, sizeof(*String->Ptr), Path.Len + 1, 0);

		if (RetVal < 0) {
			return RetVal;
		}
	}

	// The filepath prefix is '\\?' or '\??'. Do not normalize the filepath.
	#if defined(_WIN32)
		if (BifrostPrefixIsRootLocal__(Path.Ptr, Path.Len) == 0) {
			(void)memcpy(String->Ptr, Path.Ptr, (String->Len = Path.Len));
			Path.Ptr = NULL;
			return BifrostExitNormPath__(Path, (Path.Len == 3) ? 3 : 4, Prefix, String, 0);
		}
	#endif

	size_t Prefix__ = 0;
	{
		int RetVal = BifrostProcessPathPrefix__(&Path, &Prefix__, String);

		if (RetVal < 0 || Path.Len == Prefix__) {
			return BifrostExitNormPath__(Path, Prefix__, Prefix, String, RetVal);
		}
	};

	struct BifrostSlice Token = { 0 };

	for (size_t Cursor = Prefix__; Cursor < Path.Len + 1; Cursor += 1) {
		if (Path.Ptr[Cursor] != BIFROST_PATHSEP && Cursor != Path.Len) {
			Token.Len += 1;
			continue;
		}

		Token.Ptr = &Path.Ptr[Cursor - Token.Len];

		if (Token.Len == 0 || (Token.Len == 1 && Token.Ptr[0] == '.')) {
			goto ResumeParsing;
		}

		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (Prefix__ != 0 && String->Len == Prefix__) {
				goto ResumeParsing;
			}

			if (String->Len == 0 || BifrostLastCompIsParentDir__(String) == 0) {
				goto AddComponent;
			}

			// Remove the last filepath component stored in String->Ptr.
			for (size_t Index = String->Len - 2; Index > Prefix__; Index -= 1) {
				if (String->Ptr[Index] == BIFROST_PATHSEP) {
					String->Len = Index + 1;
					goto ResumeParsing;
				}
			}

			// String->Ptr does not contain a path seperator _before_ its last component.
			String->Len = Prefix__;
			goto ResumeParsing;
		}

		AddComponent:
			(void)memcpy(&String->Ptr[String->Len], Token.Ptr, Token.Len);
			String->Len += Token.Len;

			if (Cursor != Path.Len) {
				String->Ptr[String->Len] = BIFROST_PATHSEP;
				String->Len += 1;
			}

		ResumeParsing:
			Token.Len = 0;
	}

	return BifrostExitNormPath__(Path, Prefix__, Prefix, String, 0);
}
