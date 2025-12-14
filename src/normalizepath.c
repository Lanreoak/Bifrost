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

#include <bifrost.h>
#include <errno.h>
#include <string.h>

//+-------------------------------------------------------------------------------------------------------------+
//| Normalize a file path, eliminating parent directory components (..), current directory components (.),      |
//| multiple path seperators...                                                                                 |
//| This function will allocate the return buffer, if it is not already allocated or is too small to contain    |
//| PathBuf. Also note that the return buffer is NUL terminated by this function.                               |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * PathBuf is the string containing the file path to normalize.                                              |
//| * PathLen is the number of characters stored in PathBuf, excluding the terminating NUL byte.                |
//| * RetBuf is a pointer to the string to store the normalize path in.                                         |
//| * RetLen is a pointer to the integer to store the number of character in RetBuf into.                       |
//| * RetCap is a pointer to the integer containing the amount of memory allocated to RetBuf.                   |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * PathBuf must be a non-NULL, non-empty string.                                                             |
//| * PathLen must be the exact number of characters stored in PathBuf excluding the terminating NUL byte.      |
//| * RetBuf, RetLen, RetCap must be non-NULL pointers.                                                         |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This function on success will return 0 or a positive integer containing the length of the path prefix.      |
//| If an error is detected, errno is set accordingly and -1 is returned instead.                               |
//+-------------------------------------------------------------------------------------------------------------+
#ifdef _WIN32

#include <ctype.h>
#include <stdlib.h>

int BifrostNormalizePath(const char *PathBuf, size_t PathLen, char **RetBuf, size_t *RetLen, size_t *RetCap) {
	if (PathLen >= *RetCap && BifrostRealloc((void **)RetBuf, RetCap, sizeof(RetBuf[0][0]), PathLen + 1, BIFROST_ALLOC_ZERO_RANGE) == -1) {
		return -1;
	}

	*RetLen = 0;

	if (PathLen >= 3 && PathBuf[0] == BIFROST_PATH_SEPERATOR && (PathBuf[1] == BIFROST_PATH_SEPERATOR || PathBuf[1] == '?') && PathBuf[2] == '?' && (PathLen == 3 || PathBuf[3] == BIFROST_PATH_SEPERATOR)) {
		(void)memcpy(*RetBuf, PathBuf, PathLen);
		*RetLen = PathLen;
		(*RetBuf)[*RetLen] = '\0';
		return (PathLen == 3) ? 3 : 4;
	}

	struct BifrostString TmpStr = { 0 };
	{
		if (BifrostRealloc((void **)&TmpStr.StrBuf, &TmpStr.StrCap, sizeof(TmpStr.StrBuf[0]), PathLen + 1, BIFROST_ALLOC_ZERO_RANGE) == -1) {
			return -1;
		}

		(void)memcpy(TmpStr.StrBuf, PathBuf, PathLen);
		TmpStr.StrLen = PathLen;

		for (size_t Cursor = 0; Cursor < TmpStr.StrLen; Cursor += 1) {
			if (TmpStr.StrBuf[Cursor] == '/') {
				TmpStr.StrBuf[Cursor] = BIFROST_PATH_SEPERATOR;
			}
		}

		PathBuf = TmpStr.StrBuf;
	};

	size_t PrefixSize = 0;
	int PrefixType = BIFROST_PATH_PREFIX_NONE;

	if (PathLen >= 3 && PathBuf[0] == BIFROST_PATH_SEPERATOR && PathBuf[1] == BIFROST_PATH_SEPERATOR && PathBuf[2] == '.' && (PathLen == 3 || PathBuf[3] == BIFROST_PATH_SEPERATOR)) {
		PrefixType = BIFROST_PATH_PREFIX_LOCAL_DEVICE;
		PrefixSize = *RetLen = ((PathLen > 3) ? 4 : 3);

		for (size_t Cursor = 0; Cursor < PrefixSize; Cursor += 1) {
			(*RetBuf)[Cursor] = PathBuf[Cursor];
		}

		if (PathLen == 3 || PathLen == 4) {
			goto ExitFunction;
		}
	}
	else if (PathLen >= 2 && (islower((unsigned char)PathBuf[0]) != 0 || isupper((unsigned char)PathBuf[0]) != 0) && PathBuf[1] == ':' && (PathLen == 2 || PathBuf[2] == BIFROST_PATH_SEPERATOR)) {
		PrefixType = (PathLen > 2) ? BIFROST_PATH_PREFIX_DRIVE_ABSOLUTE : BIFROST_PATH_PREFIX_DRIVE_RELATIVE;
		PrefixSize = *RetLen = ((PathLen > 2) ? 3 : 2);

		for (size_t Cursor = 0; Cursor < PrefixSize; Cursor += 1) {
			(*RetBuf)[Cursor] = PathBuf[Cursor];
		}

		if (PathLen == 2 || PathLen == 3) {
			goto ExitFunction;
		}
	}
	else if (PathLen >= 2 && PathBuf[0] == BIFROST_PATH_SEPERATOR && PathBuf[1] == BIFROST_PATH_SEPERATOR) {
		PrefixType = BIFROST_PATH_PREFIX_UNC_ABSOLUTE;
		PrefixSize = *RetLen = 2;

		(*RetBuf)[0] = PathBuf[0];
		(*RetBuf)[1] = PathBuf[1];

		if (PathLen == 2) {
			goto ExitFunction;
		}

		for (size_t CompFound = 0, CompLen = 0; PrefixSize < PathLen + 1; PrefixSize += 1) {
			if (PathBuf[PrefixSize] != BIFROST_PATH_SEPERATOR && PrefixSize != PathLen) {
				CompLen += 1;
				continue;
			}

			if (CompLen == 0) {
				continue;
			}

			if ((CompLen == 1 || CompLen == 2) && PathBuf[PrefixSize - 1] == '.' && (CompLen == 1 || PathBuf[PrefixSize - 2] == '.')) {
				break;
			}

			(void)memcpy(*RetBuf + *RetLen, &PathBuf[PrefixSize - CompLen], (PrefixSize != PathLen) ? CompLen + 1 : CompLen);
			*RetLen += (PrefixSize != PathLen) ? CompLen + 1 : CompLen;

			if ((CompFound += 1) == 2) {
				break;
			}

			CompLen = 0;
		}
	}
	else if (PathLen >= 1 && PathBuf[0] == BIFROST_PATH_SEPERATOR && (PathLen == 1 || PathBuf[1] != BIFROST_PATH_SEPERATOR)) {
		PrefixType = BIFROST_PATH_PREFIX_ROOT;
		PrefixSize = *RetLen = 1;

		(*RetBuf)[0] = PathBuf[0];

		if (PathLen == 1) {
			goto ExitFunction;
		}
	}

	PathBuf += PrefixSize;
	PathLen -= PrefixSize;

	if (PrefixType == BIFROST_PATH_PREFIX_UNC_ABSOLUTE) {
		PrefixSize = *RetLen;
	}

	for (size_t Cursor = 0, CompLen = 0; Cursor < PathLen + 1; Cursor += 1) {
		if (PathBuf[Cursor] != BIFROST_PATH_SEPERATOR && Cursor != PathLen) {
			CompLen += 1;
			continue;
		}

		if (CompLen == 0 || (CompLen == 1 && PathBuf[Cursor - 1] == '.')) {
			goto ResumeParsing;
		}

		if (CompLen == 2 && PathBuf[Cursor - 1] == '.' && PathBuf[Cursor - 2] == '.') {
			if (*RetLen == PrefixSize && PrefixType != BIFROST_PATH_PREFIX_NONE) {
				goto ResumeParsing;
			}

			if (*RetLen == 0) {
				AddParentDir: {
					(*RetBuf)[*RetLen + 0] = '.';
					(*RetBuf)[*RetLen + 1] = '.';
					(*RetBuf)[*RetLen + 2] = BIFROST_PATH_SEPERATOR;
					*RetLen += (Cursor != PathLen) ? 3 : 2;
					goto ResumeParsing;
				};
			}

			if (*RetLen >= 3 && (*RetBuf)[*RetLen - 1] == BIFROST_PATH_SEPERATOR && (*RetBuf)[*RetLen - 2] == '.' && (*RetBuf)[*RetLen - 3] == '.') {
				if (*RetLen == 3 || (*RetBuf)[*RetLen - 4] == BIFROST_PATH_SEPERATOR) {
					goto AddParentDir;
				}
			}

			if (*RetLen >= 2) {
				for (size_t Index = *RetLen - 2; Index > 0; Index -= 1) {
					if ((*RetBuf)[Index] == BIFROST_PATH_SEPERATOR) {
						*RetLen = Index + 1;
						goto ResumeParsing;
					}
				}
			}

			*RetLen = PrefixSize;
			goto ResumeParsing;
		}

		(void)memcpy(*RetBuf + *RetLen, &PathBuf[Cursor - CompLen], (Cursor != PathLen) ? CompLen + 1 : CompLen);
		*RetLen += (Cursor != PathLen) ? CompLen + 1 : CompLen;

		ResumeParsing: {
			CompLen = 0;
			continue;
		};
	}

	if (*RetLen == 0) {
		(*RetBuf)[*RetLen] = '.';
		*RetLen += 1;
	}

	ExitFunction: {
		free(TmpStr.StrBuf);
		(*RetBuf)[*RetLen] = '\0';
		return (int)PrefixSize;
	};
}

//+-------------------------------------------------------------------------------------------------------------+
//| #ifndef _WIN32.                                                                                             |
//+-------------------------------------------------------------------------------------------------------------+
#else

int BifrostNormalizePath(const char *PathBuf, size_t PathLen, char **RetBuf, size_t *RetLen, size_t *RetCap) {
	if (PathLen >= *RetCap && BifrostRealloc((void **)RetBuf, RetCap, sizeof(RetBuf[0][0]), PathLen + 1, BIFROST_ALLOC_ZERO_RANGE) == -1) {
		return -1;
	}

	*RetLen = 0;

	if (PathLen >= 2 && PathBuf[0] == BIFROST_PATH_SEPERATOR && PathBuf[1] == BIFROST_PATH_SEPERATOR && (PathLen == 2 || PathBuf[2] != BIFROST_PATH_SEPERATOR)) {
		(*RetBuf)[0] = BIFROST_PATH_SEPERATOR;
		(*RetBuf)[1] = BIFROST_PATH_SEPERATOR;

		*RetLen += 2;
		PathBuf += 2;
		PathLen -= 2;
	}

	for (size_t Cursor = 0, CompLen = 0; Cursor < PathLen + 1; Cursor += 1) {
		if (PathBuf[Cursor] != BIFROST_PATH_SEPERATOR && Cursor != PathLen) {
			CompLen += 1;
			continue;
		}

		if (CompLen == 0 && Cursor == 0 && *RetLen == 0) {
			(*RetBuf)[0] = BIFROST_PATH_SEPERATOR;
			*RetLen = 1;
			continue;
		}

		if (CompLen == 0 || (CompLen == 1 && PathBuf[Cursor - 1] == '.')) {
			goto ResumeParsing;
		}

		if (CompLen == 2 && PathBuf[Cursor - 1] == '.' && PathBuf[Cursor - 2] == '.') {
			if ((*RetLen == 1 || *RetLen == 2) && (*RetBuf)[0] == BIFROST_PATH_SEPERATOR && (*RetLen == 1 || (*RetBuf)[1] == BIFROST_PATH_SEPERATOR)) {
				goto ResumeParsing;
			}

			if (*RetLen == 0) {
				AddParentDir: {
					(*RetBuf)[*RetLen + 0] = '.';
					(*RetBuf)[*RetLen + 1] = '.';
					(*RetBuf)[*RetLen + 2] = BIFROST_PATH_SEPERATOR;
					*RetLen += (Cursor != PathLen) ? 3 : 2;
					goto ResumeParsing;
				};
			}

			if (*RetLen >= 3 && (*RetBuf)[*RetLen - 1] == BIFROST_PATH_SEPERATOR && (*RetBuf)[*RetLen - 2] == '.' && (*RetBuf)[*RetLen - 3] == '.') {
				if (*RetLen == 3 || (*RetBuf)[*RetLen - 4] == BIFROST_PATH_SEPERATOR) {
					goto AddParentDir;
				}
			}

			if (*RetLen >= 2) {
				for (size_t Index = *RetLen - 2; Index > 0; Index -= 1) {
					if ((*RetBuf)[Index] == BIFROST_PATH_SEPERATOR) {
						*RetLen = Index + 1;
						goto ResumeParsing;
					}
				}
			}

			*RetLen = ((*RetBuf)[0] == BIFROST_PATH_SEPERATOR) ? 1 : 0;
			goto ResumeParsing;
		}

		(void)memcpy(*RetBuf + *RetLen, &PathBuf[Cursor - CompLen], (Cursor != PathLen) ? CompLen + 1 : CompLen);
		*RetLen += (Cursor != PathLen) ? CompLen + 1 : CompLen;

		ResumeParsing: {
			CompLen = 0;
			continue;
		};
	}

	if (*RetLen == 0) {
		(*RetBuf)[*RetLen] = '.';
		*RetLen += 1;
	}

	(*RetBuf)[*RetLen] = '\0';
	return (*RetLen > 0 && (*RetBuf)[0] == BIFROST_PATH_SEPERATOR) ? 1 : 0;
}

//+-------------------------------------------------------------------------------------------------------------+
//| _WIN32.                                                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
#endif
