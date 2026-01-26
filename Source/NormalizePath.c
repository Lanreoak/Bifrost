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
//| The various types of file path prefixes that exist on Windows.                                              |
//+=============================================================================================================+
#if !defined(BIFROST_PATH_PREFIX_NONE)
	//+=====================================================================================================+
	//| No prefix. e.g., this\path, this/path.                                                              |
	//+=====================================================================================================+
	#define BIFROST_PATH_PREFIX_NONE (0)

	//+=====================================================================================================+
	//| A single path component seperator. e.g., /this/path, \this\path.                                    |
	//+=====================================================================================================+
	#define BIFROST_PATH_PREFIX_ROOT (1)

	//+=====================================================================================================+
	//| //server/share. e.g., //local/user/this/path, \\local\user\this\path.                               |
	//+=====================================================================================================+
	#define BIFROST_PATH_PREFIX_UNC_ABSOLUTE (2)

	//+=====================================================================================================+
	//| Drive letter and a path component seperator. e.g., C:\this\path, C:/this/path.                      |
	//+=====================================================================================================+
	#define BIFROST_PATH_PREFIX_DRIVE_ABSOLUTE (3)

	//+=====================================================================================================+
	//| Drive letter only. e.g., C:this\path, C:this/path.                                                  |
	//+=====================================================================================================+
	#define BIFROST_PATH_PREFIX_DRIVE_RELATIVE (4)

	//+=====================================================================================================+
	//| \\.\. e.g., \\.\X:\this\path, \\.\X:/this\path.                                                     |
	//+=====================================================================================================+
	#define BIFROST_PATH_PREFIX_LOCAL_DEVICE (5)

	//+=====================================================================================================+
	//| \\?\ or \??\. e.g., \\?\x:\this\path, \\?\X:/this/path.                                             |
	//+=====================================================================================================+
	// #define BIFROST_PATH_PREFIX_ROOT_LOCAL (6)
#endif

//+=============================================================================================================+
//| Checks if the provided file path begins with the prefix type BIFROST_PATH_PREFIX_ROOT_LOCAL.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * PathBuf is the string containing the file path to check.                                                  |
//| * PathLen is the number of characters stored in PathBuf.                                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * PathBuf must be a non-NULL, non-empty string and PathLen must be the exact length of that string,         |
//|   excluding the terminating NUL byte. Additionally, PathLen must be >= 3.                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path prefix is BIFROST_PATH_PREFIX_ROOT_LOCAL and -1 if not.             |
//+=============================================================================================================+
static int BifrostPrefixIsRootLocal__(const char *PathBuf, size_t PathLen) {
	if (PathBuf[0] == BIFROST_PATH_SEPERATOR && (PathBuf[1] == BIFROST_PATH_SEPERATOR || PathBuf[1] == '?') && PathBuf[2] == '?') {
		if (PathLen == 3 || PathBuf[3] == BIFROST_PATH_SEPERATOR) {
			return 0;
		}
	}

	return -1;
}

//+=============================================================================================================+
//| Checks if the provided file path begins with the prefix type BIFROST_PATH_PREFIX_LOCAL_DEVICE.              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * PathBuf is the string containing the file path to check.                                                  |
//| * PathLen is the number of characters stored in PathBuf.                                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * PathBuf must be a non-NULL, non-empty string and PathLen must be the exact length of that string,         |
//|   excluding the terminating NUL byte. Additionally, PathLen must be >= 3.                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path prefix is BIFROST_PATH_PREFIX_LOCAL_DEVICE and -1 if not.           |
//+=============================================================================================================+
static int BifrostPrefixIsLocalDevice__(const char *PathBuf, size_t PathLen) {
	if (PathBuf[0] == BIFROST_PATH_SEPERATOR && PathBuf[1] == BIFROST_PATH_SEPERATOR && PathBuf[2] == '.') {
		if (PathLen == 3 || PathBuf[3] == BIFROST_PATH_SEPERATOR) {
			return 0;
		}
	}

	return -1;
}

//+=============================================================================================================+
//| Checks if the provided file path begins with the prefix type BIFROST_PATH_PREFIX_DRIVE_RELATIVE or          |
//| BIFROST_PATH_PREFIX_DRIVE_ABSOLUTE.                                                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * PathBuf is the string containing the file path to check.                                                  |
//| * PathLen is the number of characters stored in PathBuf.                                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * PathBuf must be a non-NULL, non-empty string and PathLen must be the exact length of that string,         |
//|   excluding the terminating NUL byte. Additionally, PathLen must be >= 2.                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path prefix matches the tested type and -1 if not.                       |
//+=============================================================================================================+
static int BifrostPrefixIsDriveLetter__(const char *PathBuf, size_t PathLen) {
	if ((islower((unsigned char)PathBuf[0]) != 0 || isupper((unsigned char)PathBuf[0]) != 0) && PathBuf[1] == ':') {
		if (PathLen == 2 || PathBuf[2] == BIFROST_PATH_SEPERATOR) {
			return 0;
		}
	}

	return -1;
}

//+=============================================================================================================+
//| Checks if the provided file path begins with the prefix type BIFROST_PATH_PREFIX_ROOT.                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * PathBuf is the string containing the file path to check.                                                  |
//| * PathLen is the number of characters stored in PathBuf.                                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * PathBuf must be a non-NULL, non-empty string and PathLen must be the exact length of that string,         |
//|   excluding the terminating NUL byte. Additionally, PathLen must be >= 1.                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the path prefix is BIFROST_PATH_PREFIX_ROOT and -1 if not.                   |
//+=============================================================================================================+
static int BifrostPrefixIsRoot__(const char *PathBuf, size_t PathLen) {
	if (PathBuf[0] == BIFROST_PATH_SEPERATOR && (PathLen == 1 || PathBuf[1] != BIFROST_PATH_SEPERATOR)) {
		return 0;
	}

	return -1;
}

//+=============================================================================================================+
//| Checks if the provided file path begins with the prefix type BIFROST_PATH_PREFIX_UNC_ABSOLUTE.              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * PathBuf is the string containing the file to check.                                                       |
//| * PathLen is the number of characters stored in PathBuf.                                                    |
//| * StrPtr is the pointer to the string that contains the normalized file path.                               |
//| * StrLen is the total number of bytes / characters stored in StrPtr.                                        |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * PathBuf must be a non-NULL, non-empty string and PathLen must be the exact length of that string,         |
//|   excluding the terminating NUL byte.                                                                       |
//| * The prefix of the specified path must be of type BIFROST_PATH_PREFIX_UNC_ABSOLUTE.                        |
//+=============================================================================================================+
static void BifrostProcessUncPrefix__(const char **PathBuf, size_t *PathLen, char **StrPtr, size_t *StrLen) {
	size_t Cursor = 0;

	for (size_t CompFound = 0, CompLen = 0; Cursor < *PathLen + 1; Cursor += 1) {
		if ((*PathBuf)[Cursor] != BIFROST_PATH_SEPERATOR && Cursor != *PathLen) {
			CompLen += 1;
			continue;
		}

		if (CompLen == 0) {
			continue;
		}

		if (CompLen <= 2 && (*PathBuf)[Cursor - 1] == '.' && (CompLen == 1 || (*PathBuf)[Cursor - 2] == '.')) {
			break;
		}

		(void)memcpy(*StrPtr + *StrLen, &((*PathBuf)[Cursor - CompLen]), (Cursor != *PathLen) ? CompLen + 1 : CompLen);
		*StrLen += ((Cursor != *PathLen) ? CompLen + 1 : CompLen);

		if ((CompFound += 1) == 2) {
			break;
		}

		CompLen = 0;
	}

	*PathBuf += Cursor;
	*PathLen -= Cursor;
}

//+=============================================================================================================+
//| Frees all memory allocated by BifrostNormalizePath(), NUL terminates StrPtr, saves the path prefix          |
//| length as required and returns the provided error code.                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Source is the BifrostString structure containing the file path to normalize.                              |
//| * StrPtr is the pointer to the string that contains the normalized file path.                               |
//| * StrLen is the total number of bytes / characters stored in StrPtr.                                        |
//| * Prefix is the pointer to the integer to store the length of the path prefix. This parameter should be     |
//|   NULL if the prefix information is not needed.                                                             |
//| * PrefixLen The length of the prefix detected in the normalized file path. This parameter is ignored if     |
//|   Prefix is NULL.                                                                                           |
//| * RetVal is the value to return from this function.                                                         |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * StrPtr, StrLen must be non-NULL pointers.                                                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for RetVal.                                           |
//+=============================================================================================================+
static int BifrostExitNormalizePath__(struct BifrostString *Source, char **StrPtr, size_t *StrLen, size_t *Prefix, size_t PrefixLen, int RetVal) {
	if (Source != NULL) {
		BifrostFree((void **)&Source->StrPtr, Source->StrCap, sizeof(*Source->StrPtr), BIFROST_MEM_ZERO_RANGE);
	}

	if (*StrLen == 0) {
		(*StrPtr)[0] = '.';
		*StrLen = 1;
	}

	(*StrPtr)[*StrLen] = '\0';

	if (Prefix != NULL) {
		*Prefix = PrefixLen;
	}

	return RetVal;
}

//+=============================================================================================================+
//| Normalizes a file path, eliminating parent directory components (..), current directory components (.),     |
//| and multiple path seperators. Note that this function will (re)allocate StrPtr, if it is NULL or is too     |
//| small to contain PathBuf, StrLen is set to 0 before writing into StrPtr, and that StrPtr is NUL terminated  |
//| by this function.                                                                                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * PathBuf is the string containing the file path to normalize.                                              |
//| * PathLen is the number of characters stored in PathBuf.                                                    |
//| * Prefix is the pointer to the integer to store the length of the path prefix. This parameter should be     |
//|   NULL if the prefix information is not needed.                                                             |
//| * StrPtr is the pointer to the pointer of the string to store the normalized file path into.                |
//| * StrLen is the total number of bytes / characters stored in StrPtr.                                        |
//| * StrCap is the total amount of memory allocated to StrPtr.                                                 |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * PathBuf, StrPtr, StrLen, StrCap must be non-NULL pointers. Additionally, PathBuf must be a non-empty      |
//|   string, and PathLen must be the exact length of that string, excluding the terminating NUL byte.          |
//| * Per the requirements of BifrostRealloc(), (PathLen + 1) must be < (PTRDIFF_MAX - 1).                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostNormalizePath(const char *PathBuf, size_t PathLen, size_t *Prefix, char **StrPtr, size_t *StrLen, size_t *StrCap) {
	int RetVal = 0;

	if ((PathLen + 1) > *StrCap && (RetVal = BifrostRealloc((void **)StrPtr, StrCap, sizeof(**StrPtr), PathLen + 1, 0)) < 0) {
		return RetVal;
	}

	if (PathLen >= 3 && BifrostPrefixIsRootLocal__(PathBuf, PathLen) == 0) {
		(void)memcpy(*StrPtr, PathBuf, PathLen);
		*StrLen = PathLen;
		return BifrostExitNormalizePath__(NULL, StrPtr, StrLen, Prefix, (PathLen == 3) ? 3 : 4, RetVal);
	}

	struct BifrostString Source = { .StrPtr = NULL, .StrLen = PathLen, .StrCap = 0 };
	{
		if ((RetVal = BifrostMalloc((void **)&Source.StrPtr, &Source.StrCap, sizeof(*Source.StrPtr), PathLen + 1, 0)) < 0) {
			return RetVal;
		}

		(void)memcpy(Source.StrPtr, PathBuf, PathLen);
		Source.StrPtr[Source.StrLen] = '\0';

		for (size_t Cursor = 0; Cursor < Source.StrLen; Cursor += 1) {
			if (Source.StrPtr[Cursor] == '/') {
				Source.StrPtr[Cursor] = BIFROST_PATH_SEPERATOR;
			}
		}

		PathBuf = Source.StrPtr;
	};

	struct PrefixInfo { size_t Size; size_t Type; } PrefixInfo = { .Size = 0, .Type = BIFROST_PATH_PREFIX_NONE };
	{
		if (PathLen >= 3 && BifrostPrefixIsLocalDevice__(PathBuf, PathLen) == 0) {
			PrefixInfo.Type = BIFROST_PATH_PREFIX_LOCAL_DEVICE;
			PrefixInfo.Size = (PathLen == 3) ? 3 : 4;
		}
		else if (PathLen >= 2 && BifrostPrefixIsDriveLetter__(PathBuf, PathLen) == 0) {
			PrefixInfo.Type = (PathLen == 2) ? BIFROST_PATH_PREFIX_DRIVE_RELATIVE : BIFROST_PATH_PREFIX_DRIVE_ABSOLUTE;
			PrefixInfo.Size = (PathLen == 2) ? 2 : 3;
		}
		else if (PathLen >= 2 && PathBuf[0] == PathBuf[1] && PathBuf[0] == BIFROST_PATH_SEPERATOR) {
			PrefixInfo.Type = BIFROST_PATH_PREFIX_UNC_ABSOLUTE;
			PrefixInfo.Size = 2;
		}
		else if (PathLen >= 1 && BifrostPrefixIsRoot__(PathBuf, PathLen) == 0) {
			PrefixInfo.Type = BIFROST_PATH_PREFIX_ROOT;
			PrefixInfo.Size = 1;
		}
	};

	if (PrefixInfo.Size != 0) {
		(void)memcpy(*StrPtr, PathBuf, PrefixInfo.Size);
	}

	if ((*StrLen = PrefixInfo.Size) == PathLen) {
		return BifrostExitNormalizePath__(&Source, StrPtr, StrLen, Prefix, PrefixInfo.Size, RetVal);
	}

	PathBuf += PrefixInfo.Size;
	PathLen -= PrefixInfo.Size;

	if (PrefixInfo.Type == BIFROST_PATH_PREFIX_UNC_ABSOLUTE) {
		BifrostProcessUncPrefix__(&PathBuf, &PathLen, StrPtr, StrLen);
		PrefixInfo.Size = *StrLen;
	}

	for (size_t Cursor = 0, CompLen = 0; Cursor < PathLen + 1; Cursor += 1) {
		if (PathBuf[Cursor] != BIFROST_PATH_SEPERATOR && Cursor != PathLen) {
			CompLen += 1;
			continue;
		}

		if (CompLen == 0 || (CompLen == 1 && PathBuf[Cursor - 1] == '.')) {
			goto RESUME_PARSING;
		}

		if (CompLen == 2 && PathBuf[Cursor - 1] == '.' && PathBuf[Cursor - 2] == '.') {
			if (PrefixInfo.Size != 0 && *StrLen == PrefixInfo.Size) {
				goto RESUME_PARSING;
			}

			if (*StrLen == 0) {
				ADD_PARENT_DIRECTORY:
				{
					(*StrPtr)[*StrLen + 0] = (*StrPtr)[*StrLen + 1] = '.';
					(*StrPtr)[*StrLen + 2] = BIFROST_PATH_SEPERATOR;
					*StrLen += ((Cursor != PathLen) ? 3 : 2);
					goto RESUME_PARSING;
				};
			}

			if (*StrLen >= 3) {
				char C4 = (*StrPtr)[*StrLen - 1];
				char C3 = (*StrPtr)[*StrLen - 2];
				char C2 = (*StrPtr)[*StrLen - 3];
				char C1 = (*StrLen == 3) ? BIFROST_PATH_SEPERATOR : (*StrPtr)[*StrLen - 4];

				if (C4 == C1 && C4 == BIFROST_PATH_SEPERATOR && C3 == C2 && C3 == '.') {
					goto ADD_PARENT_DIRECTORY;
				}
			}

			if (*StrLen >= 2) {
				for (size_t Index = *StrLen - 2; Index > 0; Index -= 1) {
					if ((*StrPtr)[Index] == BIFROST_PATH_SEPERATOR) {
						*StrLen = Index + 1;
						goto RESUME_PARSING;
					}
				}
			}

			*StrLen = PrefixInfo.Size;
			goto RESUME_PARSING;
		}

		(void)memcpy(*StrPtr + *StrLen, &PathBuf[Cursor - CompLen], (Cursor != PathLen) ? CompLen + 1 : CompLen);
		*StrLen += ((Cursor != PathLen) ? CompLen + 1 : CompLen);

		RESUME_PARSING:
		{
			CompLen = 0;
			continue;
		};
	}

	return BifrostExitNormalizePath__(&Source, StrPtr, StrLen, Prefix, PrefixInfo.Size, RetVal);
}

//+=============================================================================================================+
//| #if !defined(_WIN32).                                                                                       |
//+=============================================================================================================+
#else

//+=============================================================================================================+
//| NUL terminates StrPtr, saves the path prefix length as required and returns the provided error code.        |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * StrPtr is the pointer to the string that contains the normalized file path.                               |
//| * StrLen is the total number of bytes / characters stored in StrPtr.                                        |
//| * Prefix is the pointer to the integer to store the length of the path prefix. This parameter should be     |
//|   NULL if the prefix information is not needed.                                                             |
//| * PrefixLen The length of the prefix detected in the normalized file path. This parameter is ignored if     |
//|   Prefix is NULL.                                                                                           |
//| * RetVal is the value to return from this function.                                                         |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * StrPtr, StrLen must be non-NULL pointers.                                                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for RetVal.                                           |
//+=============================================================================================================+
static int BifrostExitNormalizePath__(char **StrPtr, size_t *StrLen, size_t *Prefix, size_t PrefixLen, int RetVal) {
	if (*StrLen == 0) {
		(*StrPtr)[0] = '.';
		*StrLen = 1;
	}

	(*StrPtr)[*StrLen] = '\0';

	if (Prefix != NULL) {
		*Prefix = PrefixLen;
	}

	return RetVal;
}

//+=============================================================================================================+
//| Normalizes a file path, eliminating parent directory components (..), current directory components (.),     |
//| and multiple path seperators. Note that this function will (re)allocate StrPtr, if it is NULL or is too     |
//| small to contain PathBuf, StrLen is set to 0 before writing into StrPtr, and that StrPtr is NUL terminated  |
//| by this function.                                                                                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * PathBuf is the string containing the file path to normalize.                                              |
//| * PathLen is the number of characters stored in PathBuf.                                                    |
//| * Prefix is the pointer to the integer to store the length of the path prefix. This parameter should be     |
//|   NULL if the prefix information is not needed.                                                             |
//| * StrPtr is the pointer to the string to store the normalized file path into.                               |
//| * StrLen is the total number of bytes / characters stored in StrPtr.                                        |
//| * StrCap is the total amount of memory allocated to StrPtr.                                                 |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * PathBuf, StrPtr, StrLen, StrCap must be non-NULL pointers. Additionally, PathBuf must be a non-empty      |
//|   string, and PathLen must be the exact length of that string, excluding the terminating NUL byte.          |
//| * Per the requirements of BifrostRealloc(), (PathLen + 1) must be < (PTRDIFF_MAX - 1).                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostNormalizePath(const char *PathBuf, size_t PathLen, size_t *Prefix, char **StrPtr, size_t *StrLen, size_t *StrCap) {
	int RetVal = 0;

	if ((PathLen + 1) > *StrCap && (RetVal = BifrostRealloc((void **)StrPtr, StrCap, sizeof(**StrPtr), PathLen + 1, 0)) < 0) {
		return RetVal;
	}

	size_t PrefixLen = (PathLen != 0 && PathBuf[0] == BIFROST_PATH_SEPERATOR) ? 1 : 0;

	if (PrefixLen == 1) {
		(*StrPtr)[0] = BIFROST_PATH_SEPERATOR;

		if (PathLen >= 2 && PathBuf[0] == PathBuf[1] && (PathLen == 2 || PathBuf[2] != PathBuf[0])) {
			(*StrPtr)[1] = BIFROST_PATH_SEPERATOR;
			PrefixLen = 2;
		}
	}

	if ((*StrLen = PrefixLen) == PathLen) {
		return BifrostExitNormalizePath__(StrPtr, StrLen, Prefix, PrefixLen, RetVal);
	}

	PathBuf += PrefixLen;
	PathLen -= PrefixLen;

	for (size_t Cursor = 0, CompLen = 0; Cursor < PathLen + 1; Cursor += 1) {
		if (PathBuf[Cursor] != BIFROST_PATH_SEPERATOR && Cursor != PathLen) {
			CompLen += 1;
			continue;
		}

		if (CompLen == 0 || (CompLen == 1 && PathBuf[Cursor - 1] == '.')) {
			goto RESUME_PARSING;
		}

		if (CompLen == 2 && PathBuf[Cursor - 1] == '.' && PathBuf[Cursor - 2] == '.') {
			if (PrefixLen != 0 && *StrLen == PrefixLen) {
				goto RESUME_PARSING;
			}

			if (*StrLen == 0) {
				ADD_PARENT_DIRECTORY:
				{
					(*StrPtr)[*StrLen + 0] = (*StrPtr)[*StrLen + 1] = '.';
					(*StrPtr)[*StrLen + 2] = BIFROST_PATH_SEPERATOR;
					*StrLen += ((Cursor != PathLen) ? 3 : 2);
					goto RESUME_PARSING;
				};
			}

			if (*StrLen >= 3) {
				char C4 = (*StrPtr)[*StrLen - 1];
				char C3 = (*StrPtr)[*StrLen - 2];
				char C2 = (*StrPtr)[*StrLen - 3];
				char C1 = (*StrLen == 3) ? BIFROST_PATH_SEPERATOR : (*StrPtr)[*StrLen - 4];

				if (C4 == C1 && C4 == BIFROST_PATH_SEPERATOR && C3 == C2 && C3 == '.') {
					goto ADD_PARENT_DIRECTORY;
				}
			}

			if (*StrLen >= 2) {
				for (size_t Index = *StrLen - 2; Index > 0; Index -= 1) {
					if ((*StrPtr)[Index] == BIFROST_PATH_SEPERATOR) {
						*StrLen = Index + 1;
						goto RESUME_PARSING;
					}
				}
			}

			*StrLen = PrefixLen;
			goto RESUME_PARSING;
		}

		(void)memcpy(*StrPtr + *StrLen, &PathBuf[Cursor - CompLen], (Cursor != PathLen) ? CompLen + 1 : CompLen);
		*StrLen += ((Cursor != PathLen) ? CompLen + 1 : CompLen);

		RESUME_PARSING:
		{
			CompLen = 0;
			continue;
		};
	}

	return BifrostExitNormalizePath__(StrPtr, StrLen, Prefix, PrefixLen, RetVal);
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif
