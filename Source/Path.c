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
#include <stdlib.h>
#include <string.h>

//+=============================================================================================================+
//| Checks if the last filepath component in OutPath->Ptr is the parent directory (..) component.               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * OutPath is the pointer to the BifrostPath structure containing the filepath to check.                     |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * OutPath, OutPath->Ptr must be non-NULL pointers.                                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the last component is the parent directory component and -1 if not.          |
//+=============================================================================================================+
static int BifrostLastCompIsParentDir__(struct BifrostPath *OutPath) {
	if (OutPath->Len >= 3) {
		char Tmp[5] = { BIFROST_PATHSEP, '.', '.', BIFROST_PATHSEP, '\0' };

		struct BifrostSlice Slice = {
			.Len = (OutPath->Len == 3) ? 3 : 4,
			.Ptr = &OutPath->Ptr[OutPath->Len - ((OutPath->Len == 3) ? 3 : 4)],
		};

		if (memcmp(Slice.Ptr, &Tmp[4 - Slice.Len], Slice.Len) == 0) {
			return 0;
		}
	}

	return -1;
}

#if defined(_WIN32)

//+=============================================================================================================+
//| Replaces all UNIX style path seperators in InpPath.Ptr with the Windows equivalent and store the            |
//| resulting string in NewPath->Ptr.                                                                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPath is the BifrostSlice structure containing the filepath to process.                                 |
//| * NewPath is the pointer to the BifrostPath structure to store the processed filepath into.                 |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * NewPath must be a non-NULL pointer and NewPath->Ptr must be a NULL pointer.                               |
//| * InpPath.Ptr must be a non-empty, (optionally) NUL terminated string, and InpPath.Len must be the exact    |
//|   length of that string, excluding the terminating NUL byte.                                                |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostReplacePathSep__(struct BifrostSlice InpPath, struct BifrostPath *NewPath) {
	int RetVal = BifrostMalloc((void **)&NewPath->Ptr, &NewPath->Cap, sizeof(*NewPath->Ptr), InpPath.Len + 1, 0);

	if (RetVal < 0) {
		return RetVal;
	}

	(void)memcpy(NewPath->Ptr, InpPath.Ptr, NewPath->Len = InpPath.Len);

	for (size_t Cursor = 0; Cursor < NewPath->Len; Cursor += 1) {
		if (NewPath->Ptr[Cursor] == '/') {
			NewPath->Ptr[Cursor] = BIFROST_PATHSEP;
		}
	}

	return RetVal;
}

//+=============================================================================================================+
//| Checks if the provided filepath begins with the prefix '\\.', and stores the length of the prefix in        |
//| NewPath->Prefix.                                                                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * NewPath is the pointer to the BifrostPath structure containing the filepath to check.                     |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * NewPath, NewPath->Ptr must be non-NULL pointers.                                                          |
//| * NewPath->Ptr must be a non-empty, (optionally) NUL terminated string, and NewPath->Len must be the        |
//|   exact length of that string, excluding the terminating NUL byte.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path begins with the matched prefix and -1 if not.                       |
//+=============================================================================================================+
static int BifrostPrefixIsLocalDevice__(struct BifrostPath *NewPath) {
	if (NewPath->Len >= 3 && NewPath->Ptr[0] == BIFROST_PATHSEP && NewPath->Ptr[0] == NewPath->Ptr[1] && NewPath->Ptr[2] == '.') {
		if (NewPath->Len == 3 || NewPath->Ptr[0] == NewPath->Ptr[3]) {
			NewPath->Prefix = (NewPath->Len == 3) ? 3 : 4;
			return 0;
		}
	}

	return -1;
}

//+=============================================================================================================+
//| Checks if the provided filepath begins with the prefix 'X:' or 'X:\' (where X is an ASCII letter), and      |
//| and stores the length of the prefix in NewPath->Prefix.                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * NewPath is the pointer to the BifrostPath structure containing the filepath to check.                     |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * NewPath, NewPath->Ptr must be non-NULL pointers.                                                          |
//| * NewPath->Ptr must be a non-empty, (optionally) NUL terminated string, and NewPath->Len must be the        |
//|   exact length of that string, excluding the terminating NUL byte.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path begins with the matched prefix and -1 if not.                       |
//+=============================================================================================================+
static int BifrostPrefixIsDriveLetter__(struct BifrostPath *NewPath) {
	if (NewPath->Len >= 2 && (islower((unsigned char)NewPath->Ptr[0]) != 0 || isupper((unsigned char)NewPath->Ptr[0]) != 0)) {
		if (NewPath->Ptr[1] == ':' && (NewPath->Len == 2 || NewPath->Ptr[2] == BIFROST_PATHSEP)) {
			NewPath->Prefix = (NewPath->Len == 2) ? 2 : 3;
			return 0;
		}
	}

	return -1;
}

//+=============================================================================================================+
//| Checks if the provided filepath begins with the prefix '\\server\share' (where server is the name of a      |
//| remote server and share is name of the shared folder on that server), and stores the length of the prefix   |
//| in NewPath->Prefix.                                                                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * NewPath is the pointer to the BifrostPath structure containing the filepath to check.                     |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * NewPath, NewPath->Ptr must be non-NULL pointers.                                                          |
//| * NewPath->Ptr must be a non-empty, (optionally) NUL terminated string, and NewPath->Len must be the        |
//|   exact length of that string, excluding the terminating NUL byte.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path begins with the matched prefix and -1 if not.                       |
//+=============================================================================================================+
static int BifrostPrefixIsUncAbsolute__(struct BifrostPath *NewPath) {
	if (NewPath->Len < 2 || NewPath->Ptr[0] != BIFROST_PATHSEP || NewPath->Ptr[0] != NewPath->Ptr[1]) {
		return -1;
	}

	struct BifrostString String = { 0 };
	{
		int Error = BifrostMalloc((void **)&String.Ptr, &String.Cap, sizeof(*String.Ptr), NewPath->Len + 1, 0);

		if (Error < 0) {
			return Error;
		}

		String.Ptr[0] = String.Ptr[1] = BIFROST_PATHSEP;
		String.Len = NewPath->Prefix = 2;
	}

	struct BifrostSlice Token = { 0 };

	for (size_t Cursor = NewPath->Prefix, Seen = 0; Cursor < NewPath->Len + 1; Cursor += 1) {
		if (NewPath->Ptr[Cursor] != BIFROST_PATHSEP && Cursor != NewPath->Len) {
			Token.Len += 1;
			continue;
		}

		if (Token.Len == 0) {
			continue;
		}

		Token.Ptr = &NewPath->Ptr[Cursor - Token.Len];

		if (Token.Ptr[0] == '.' && (Token.Len == 1 || (Token.Ptr[1] == '.' && Token.Len == 2))) {
			goto CopyFilePath;
		}

		(void)memcpy(&String.Ptr[String.Len], Token.Ptr, Token.Len += ((Cursor != NewPath->Len) ? 1 : 0));
		NewPath->Prefix = (String.Len += Token.Len);

		if ((Seen += 1) == 2 || Cursor == NewPath->Len) {
			CopyFilePath:
				(void)memcpy(&String.Ptr[String.Len], &NewPath->Ptr[Cursor], NewPath->Len - Cursor);
				String.Len += (NewPath->Len - Cursor);
				break;
		}

		Token.Len = 0;
	}

	BifrostFree(NewPath->Ptr, NewPath->Cap, sizeof(*NewPath->Ptr), BIFROST_MEM_ERASE);
	NewPath->Ptr = String.Ptr;
	NewPath->Len = String.Len;
	NewPath->Cap = String.Cap;
	return 0;
}

//+=============================================================================================================+
//| Checks if the provided filepath begins with the prefix '\', and stores the length of the prefix in          |
//| NewPath->Prefix.                                                                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * NewPath is the pointer to the BifrostPath structure containing the filepath to check.                     |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * NewPath, NewPath->Ptr must be non-NULL pointers.                                                          |
//| * NewPath->Ptr must be a non-empty, (optionally) NUL terminated string, and NewPath->Len must be the        |
//|   exact length of that string, excluding the terminating NUL byte.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path begins with the matched prefix and -1 if not.                       |
//+=============================================================================================================+
static int BifrostPrefixIsFsystemRoot__(struct BifrostPath *NewPath) {
	if (NewPath->Len >= 1 && NewPath->Ptr[0] == BIFROST_PATHSEP && (NewPath->Len == 1 || NewPath->Ptr[0] != NewPath->Ptr[1])) {
		NewPath->Prefix = 1;
		return 0;
	}

	return -1;
}

//+=============================================================================================================+
//| Detects and handles filepath prefixes and their conventions.                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * NewPath is the pointer to the BifrostPath structure containing the filepath to process.                   |
//| * OutPath is the pointer to the BifrostPath structure to store the filepath prefix into.                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * NewPath, NewPath->Ptr, OutPath, OutPath->Ptr must be non-NULL pointers.                                   |
//| * NewPath->Ptr must be a non-empty, (optionally) NUL terminated string, and NewPath->Len must be the        |
//|   exact length of that string, excluding the terminating NUL byte.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value. OutPath is modified directly.                                            |
//+=============================================================================================================+
static void BifrostProcessPathPrefix__(struct BifrostPath *NewPath, struct BifrostPath *OutPath) {
	if (BifrostPrefixIsLocalDevice__(NewPath) == 0) {
		(void)memcpy(OutPath->Ptr, NewPath->Ptr, OutPath->Len = OutPath->Prefix = NewPath->Prefix);
		return;
	}

	if (BifrostPrefixIsDriveLetter__(NewPath) == 0) {
		(void)memcpy(OutPath->Ptr, NewPath->Ptr, OutPath->Len = OutPath->Prefix = NewPath->Prefix);
		return;
	}

	if (BifrostPrefixIsUncAbsolute__(NewPath) == 0) {
		(void)memcpy(OutPath->Ptr, NewPath->Ptr, OutPath->Len = OutPath->Prefix = NewPath->Prefix);
		return;
	}

	if (BifrostPrefixIsFsystemRoot__(NewPath) == 0) {
		OutPath->Ptr[0] = BIFROST_PATHSEP;
		OutPath->Len = OutPath->Prefix = NewPath->Prefix;
		return;
	}

	OutPath->Len = OutPath->Prefix = NewPath->Prefix = 0;
}

//+=============================================================================================================+
//| Checks if the provided filepath begins with the prefix '\\?' or '\??', and stores the length of the         |
//| prefix in NewPath->Prefix.                                                                                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * NewPath is the pointer to the BifrostPath structure containing the filepath to check.                     |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * NewPath, NewPath->Ptr must be non-NULL pointers.                                                          |
//| * NewPath->Ptr must be a non-empty, (optionally) NUL terminated string, and NewPath->Len must be the        |
//|   exact length of that string, excluding the terminating NUL byte.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path begins with the matched prefix and -1 if not.                       |
//+=============================================================================================================+
static int BifrostPrefixIsRootLocal__(struct BifrostSlice InpPath) {
	if (InpPath.Len >= 3 && InpPath.Ptr[0] == BIFROST_PATHSEP && (InpPath.Ptr[0] == InpPath.Ptr[1] || InpPath.Ptr[1] == '?')) {
		if (InpPath.Ptr[2] == '?' && (InpPath.Len == 3 || InpPath.Ptr[0] == InpPath.Ptr[3])) {
			return 0;
		}
	}

	return -1;
}

//+=============================================================================================================+
//| Deallocates NewPath.Ptr, NUL terminates OutPath->Ptr and returns RetVal.                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * NewPath is the BifrostPath structure containing the user provided filepath.                               |
//| * OutPath is the pointer to the BifrostPath structure containing the normalized filepath.                   |
//| * RetVal is the value to return from this function.                                                         |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * OutPath, OutPath->Ptr must be non-NULL pointers.                                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for RetVal.                                           |
//+=============================================================================================================+
static int BifrostExitNormPath__(struct BifrostPath NewPath, struct BifrostPath *OutPath, int RetVal) {
	BifrostFree(NewPath.Ptr, NewPath.Cap, sizeof(*NewPath.Ptr), BIFROST_MEM_ERASE);

	if (NewPath.Len != 0 && OutPath->Len == 0) {
		OutPath->Ptr[0] = '.';
		OutPath->Len += 1;
	}

	OutPath->Ptr[OutPath->Len] = '\0';
	return RetVal;
}

//+=============================================================================================================+
//| Normalizes a filepath, eliminating parent directory components (..), current directory components (.),      |
//| and multiple path seperators, while being aware of filepath prefixes and their conventions.                 |
//| Note that OutPath->Len is set to 0 before storing data in OutPath->Ptr, and that OutPath->Ptr is NUL        |
//| terminated by this function.                                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPath is the BifrostSlice structure containing the filepath to normalize.                               |
//| * OutPath is the pointer to the BifrostPath structure to store the normalized filepath into. OutPath->Ptr   |
//|   will be (re)allocated by this function if OutPath->Ptr is NULL or OutPath->Cap is < InpPath.Len + 1.      |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * OutPath must be a non-NULL pointer.                                                                       |
//| * InpPath.Ptr must be a non-empty, (optionally) NUL terminated string, and InpPath.Len must be the exact    |
//|   length of that string, excluding the terminating NUL byte.                                                |
//| * Per the requirements of BifrostRealloc(), (InpPath.Len + 1) must be < (PTRDIFF_MAX - 1).                  |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostNormPath(struct BifrostSlice InpPath, struct BifrostPath *OutPath) {
	if (InpPath.Len + 1 > OutPath->Cap) {
		int RetVal = BifrostRealloc((void **)&OutPath->Ptr, &OutPath->Cap, sizeof(*OutPath->Ptr), InpPath.Len + 1, 0);

		if (RetVal < 0) {
			return RetVal;
		}
	}

	// The filepath prefix is '\\?' or '\??'. Do not normalize the filepath.
	if (BifrostPrefixIsRootLocal__(InpPath) == 0) {
		(void)memcpy(OutPath->Ptr, InpPath.Ptr, OutPath->Len = InpPath.Len);
		OutPath->Prefix = (InpPath.Len == 3) ? 3 : 4;
		return (OutPath->Ptr[OutPath->Len] = '\0');
	}

	struct BifrostPath NewPath = { 0 };
	{
		int RetVal = BifrostReplacePathSep__(InpPath, &NewPath);

		if (RetVal < 0) {
			return BifrostExitNormPath__(NewPath, OutPath, RetVal);
		}

		BifrostProcessPathPrefix__(&NewPath, OutPath);

		if (NewPath.Len == OutPath->Prefix) {
			return BifrostExitNormPath__(NewPath, OutPath, 0);
		}
	}

	struct BifrostSlice Token = { 0 };

	for (size_t Cursor = OutPath->Prefix; Cursor < NewPath.Len + 1; Cursor += 1) {
		if (NewPath.Ptr[Cursor] != BIFROST_PATHSEP && Cursor != NewPath.Len) {
			Token.Len += 1;
			continue;
		}

		Token.Ptr = &NewPath.Ptr[Cursor - Token.Len];

		if (Token.Len == 0 || (Token.Len == 1 && Token.Ptr[0] == '.')) {
			goto ResumeParsing;
		}

		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (OutPath->Prefix != 0 && OutPath->Len == OutPath->Prefix) {
				goto ResumeParsing;
			}

			if (OutPath->Len == 0 || BifrostLastCompIsParentDir__(OutPath) == 0) {
				goto AddComponent;
			}

			OutPath->Len -= 1;

			while (OutPath->Len > OutPath->Prefix) {
				if (OutPath->Ptr[OutPath->Len -= 1] == BIFROST_PATHSEP) {
					OutPath->Len += 1;
					goto ResumeParsing;
				}
			}

			OutPath->Len = OutPath->Prefix;
			goto ResumeParsing;
		}

		AddComponent:
			(void)memcpy(&OutPath->Ptr[OutPath->Len], Token.Ptr, Token.Len += ((Cursor != NewPath.Len) ? 1 : 0));
			OutPath->Len += Token.Len;

		ResumeParsing:
			Token.Len = 0;
	}

	return BifrostExitNormPath__(NewPath, OutPath, 0);
}

//+=============================================================================================================+
//| #if !defined(_WIN32).                                                                                       |
//+=============================================================================================================+
#else

//+=============================================================================================================+
//| Detects and returns the length of the filepath prefix.                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPath is the BifrostSlice structure containing the user provided filepath.                              |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * InpPath.Ptr must be a non-empty, (optionally) NUL terminated string, and InpPath.Len must be the exact    |
//|   length of that string, excluding the terminating NUL byte.                                                |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return an integer containing the length of the filepath prefix.                          |
//+=============================================================================================================+
static inline size_t BifrostGetPrefixLen__(struct BifrostSlice InpPath) {
	if (InpPath.Len != 0 && InpPath.Ptr[0] == BIFROST_PATHSEP) {
		return (InpPath.Ptr[0] == InpPath.Ptr[1] && (InpPath.Len == 2 || InpPath.Ptr[0] != InpPath.Ptr[2])) ? 2 : 1;
	}

	return 0;
}

//+=============================================================================================================+
//| NUL terminates OutPath->Ptr and returns RetVal.                                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPath is the BifrostSlice structure containing the user provided filepath.                              |
//| * OutPath is the pointer to the BifrostPath structure containing the normalized filepath.                   |
//| * RetVal is the value to return from this function.                                                         |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * OutPath, OutPath->Ptr must be non-NULL pointers.                                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for RetVal.                                           |
//+=============================================================================================================+
static int BifrostExitNormPath__(struct BifrostSlice InpPath, struct BifrostPath *OutPath, int RetVal) {
	if (InpPath.Len != 0 && OutPath->Len == 0) {
		OutPath->Ptr[0] = '.';
		OutPath->Len += 1;
	}

	OutPath->Ptr[OutPath->Len] = '\0';
	return RetVal;
}

//+=============================================================================================================+
//| Normalizes a filepath, eliminating parent directory components (..), current directory components (.),      |
//| and multiple path seperators, while being aware of filepath prefixes and their conventions.                 |
//| Note that OutPath->Len is set to 0 before storing data in OutPath->Ptr, and that OutPath->Ptr is NUL        |
//| terminated by this function.                                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPath is the BifrostSlice structure containing the filepath to normalize.                               |
//| * OutPath is the pointer to the BifrostPath structure to store the normalized filepath into. OutPath->Ptr   |
//|   will be (re)allocated by this function if OutPath->Ptr is NULL or OutPath->Cap is < InpPath.Len + 1.      |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * OutPath must be a non-NULL pointer.                                                                       |
//| * InpPath.Ptr must be a non-empty, (optionally) NUL terminated string, and InpPath.Len must be the exact    |
//|   length of that string, excluding the terminating NUL byte.                                                |
//| * Per the requirements of BifrostRealloc(), (InpPath.Len + 1) must be < (PTRDIFF_MAX - 1).                  |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostNormPath(struct BifrostSlice InpPath, struct BifrostPath *OutPath) {
	if (InpPath.Len + 1 > OutPath->Cap) {
		int RetVal = BifrostRealloc((void **)&OutPath->Ptr, &OutPath->Cap, sizeof(*OutPath->Ptr), InpPath.Len + 1, 0);

		if (RetVal < 0) {
			return RetVal;
		}
	}
	
	(void)memcpy(OutPath->Ptr, InpPath.Ptr, OutPath->Prefix = OutPath->Len = BifrostGetPrefixLen__(InpPath));

	if (InpPath.Len == OutPath->Prefix) {
		return BifrostExitNormPath__(InpPath, OutPath, 0);
	}

	struct BifrostSlice Token = { 0 };

	for (size_t Cursor = OutPath->Prefix; Cursor < InpPath.Len + 1; Cursor += 1) {
		if (InpPath.Ptr[Cursor] != BIFROST_PATHSEP && Cursor != InpPath.Len) {
			Token.Len += 1;
			continue;
		}

		Token.Ptr = &InpPath.Ptr[Cursor - Token.Len];

		if (Token.Len == 0 || (Token.Len == 1 && Token.Ptr[0] == '.')) {
			goto ResumeParsing;
		}

		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (OutPath->Prefix != 0 && OutPath->Len == OutPath->Prefix) {
				goto ResumeParsing;
			}

			if (OutPath->Len == 0 || BifrostLastCompIsParentDir__(OutPath) == 0) {
				goto AddComponent;
			}

			OutPath->Len -= 1;

			while (OutPath->Len > OutPath->Prefix) {
				if (OutPath->Ptr[OutPath->Len -= 1] == BIFROST_PATHSEP) {
					OutPath->Len += 1;
					goto ResumeParsing;
				}
			}

			OutPath->Len = OutPath->Prefix;
			goto ResumeParsing;
		}

		AddComponent:
			(void)memcpy(&OutPath->Ptr[OutPath->Len], Token.Ptr, Token.Len += ((Cursor != InpPath.Len) ? 1 : 0));
			OutPath->Len += Token.Len;

		ResumeParsing:
			Token.Len = 0;
	}

	return BifrostExitNormPath__(InpPath, OutPath, 0);
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif
