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

//+=============================================================================================================+
//| Checks if the last filepath component in Heap->Ptr is the parent directory (..) component.                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure containing the filepath to check.                                       |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Heap->Ptr must be passed in as non-NULL pointers.                                                   |
//| * Heap->Ptr must be a non-empty, (optionally) NUL terminated string, and Heap->Len must be the exact        |
//|   length of the string, excluding the terminating NUL byte.                                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the last component is the parent directory component and -1 if not.          |
//+=============================================================================================================+
static int BifrostIsLastCompParentDir__(struct BifrostHeap *Heap) {
	if (Heap->Len < 3) {
		return -1;
	}

	struct BifrostSlice Slice = {
		.Ptr = (char [5]) { BIFROST_PATHSEP, '.', '.', BIFROST_PATHSEP, '\0' },
		.Len = (Heap->Len == 3) ? 3 : 4
	};

	return (memcmp(&Heap->Ptr[Heap->Len - Slice.Len], &Slice.Ptr[4 - Slice.Len], Slice.Len) == 0) ? 0 : -1;
}

#if defined(_WIN32)

//+=============================================================================================================+
//| Processes the UNC absolute filepath in OldHeap->Ptr.                                                        |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the BifrostSlice structure containing the filepath to process.                                    |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Path, Path->Ptr must be passed in as non-NULL pointers.                                                   |
//| * Path->Ptr must be a non-empty NUL terminated string, and Path->Len must be the exact length of the        |
//|   string, excluding the terminating NUL byte.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix.                                                |
//+=============================================================================================================+
static ssize_t BifrostProcessUncPrefix__(struct BifrostSlice *Path) {
	ssize_t Prefix = 2;

	for (size_t Cursor = (size_t)Prefix, TokLen = 0, TokBeg = 0, Seen = 0; Cursor < Path->Len + 1; Cursor += 1) {
		if (Cursor != Path->Len && Path->Ptr[Cursor] != BIFROST_PATHSEP) {
			TokLen += 1;
			continue;
		}

		if (TokLen == 0) {
			continue;
		}

		if (Path->Ptr[TokBeg = Cursor - TokLen] == '.' && (TokLen == 1 || (TokLen == 2 && Path->Ptr[TokBeg + 1] == '.'))) {
			break;
		}

		(void)memmove(&Path->Ptr[(size_t)Prefix], &Path->Ptr[TokBeg], Path->Len - TokBeg);
		Path->Len -= (TokBeg - (size_t)Prefix);
		Cursor -= (TokBeg - (size_t)Prefix);
		Prefix = Cursor + ((Cursor == Path->Len) ? 0 : 1);

		if (Cursor == Path->Len || (Seen += 1) == 2) {
			break;
		}

		TokLen = 0;
	}

	return (Path->Ptr[Path->Len] = '\0', Prefix);
}

//+=============================================================================================================+
//| Detects and handles filepath prefixes and their conventions.                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the BifrostSlice structure containing the filepath to process.                                    |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Path, Path->Ptr must be passed in as non-NULL pointers.                                                   |
//| * Path->Ptr must be a non-empty NUL terminated string, and Path->Len must be the exact length of the        |
//|   string, excluding the terminating NUL byte.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix.                                                |
//+=============================================================================================================+
static ssize_t BifrostProcessPrefix__(struct BifrostSlice *Path) {
	// The filepath prefix is '\\.' or '\\.\'.
	if (Path->Len >= 3 && Path->Ptr[0] == BIFROST_PATHSEP && Path->Ptr[0] == Path->Ptr[1] && Path->Ptr[2] == '.') {
		if (Path->Len == 3 || Path->Ptr[0] == Path->Ptr[3]) {
			return (Path->Len == 3) ? 3 : 4;
		}
	}

	// The filepath prefix is 'X:' or 'X:\' (where X is an ASCII letter).
	if (Path->Len >= 2 && ((Path->Ptr[0] >= 65 && Path->Ptr[0] <= 90) || (Path->Ptr[0] >= 97 && Path->Ptr[0] <= 122)) && Path->Ptr[1] == ':') {
		if (Path->Len == 2 || Path->Ptr[2] == BIFROST_PATHSEP) {
			return (Path->Len == 2) ? 2 : 3;
		}
	}

	// The filepath prefix is '\\'.
	if (Path->Len >= 2 && Path->Ptr[0] == BIFROST_PATHSEP && Path->Ptr[0] == Path->Ptr[1]) {
		if (Path->Len == 2 || Path->Ptr[0] != Path->Ptr[2]) {
			return BifrostProcessUncPrefix__(Path);
		}
	}

	return (Path->Len >= 1 && Path->Ptr[0] == BIFROST_PATHSEP) ? 1 : 0;
}

//+=============================================================================================================+
//| Normalizes a filepath, eliminating parent directory components (..), current directory components (.),      |
//| and multiple path seperators, while being aware of filepath prefixes and their conventions.                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure to store the normalized filepath into.                                  |
//| * Path is the filepath to normalize.                                                                        |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Path must be passed in as non-NULL pointers.                                                        |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * On success, this function adds a terminating NUL byte to Heap->Ptr[Heap->Len].                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error.                                            |
//+=============================================================================================================+
ssize_t BifrostNormalize(struct BifrostHeap *Heap, const char *Path) {
	if (Heap == NULL || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	struct BifrostSlice Slice = { .Ptr = (char *)Path, .Len = strlen(Path) };
	ssize_t Prefix = 0;

	if ((Slice.Len + 1) * 2 > Heap->Cap) {
		size_t New = (Slice.Len + 1) * 2;

		if ((Prefix = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > New) ? BIFROST_BUFSIZE : New, BIFROST_MEM_RALLOC)) < 0) {
			return Prefix;
		}
	}

	// The filepath prefix is '\\?', '\\?\', '\??' or '\??\'. Do not normalize the filepath.
	if (Slice.Len >= 3 && Slice.Ptr[0] == BIFROST_PATHSEP && (Slice.Ptr[0] == Slice.Ptr[1] || Slice.Ptr[1] == '?') && Slice.Ptr[2] == '?') {
		if (Slice.Len == 3 || Slice.Ptr[0] == Slice.Ptr[3]) {
			return (memcpy(Heap->Ptr, Slice.Ptr, (Heap->Len = Slice.Len) + 1), (Slice.Len == 3) ? 3 : 4);
		}
	}

	struct BifrostSlice OldPath = { .Ptr = memcpy(&Heap->Ptr[Slice.Len + 1], Slice.Ptr, Slice.Len + 1), .Len = Slice.Len };
	{
		for (size_t Cursor = 0; Cursor < OldPath.Len; Cursor += 1) {
			if (OldPath.Ptr[Cursor] == '/') {
				OldPath.Ptr[Cursor] = BIFROST_PATHSEP;
			}
		}

		(void)memcpy(Heap->Ptr, OldPath.Ptr, Heap->Len = (size_t)(Prefix = BifrostProcessPrefix__(&OldPath)));
	}

	if (OldPath.Len == Heap->Len) {
		goto ExitFunction;
	}

	struct BifrostSlice Token = { 0 };

	for (size_t Cursor = (size_t)Prefix; Cursor < OldPath.Len + 1; Cursor += 1) {
		if (Cursor != OldPath.Len && OldPath.Ptr[Cursor] != BIFROST_PATHSEP) {
			Token.Len += 1;
			continue;
		}

		Token.Ptr = &OldPath.Ptr[Cursor - Token.Len];

		if (Token.Len == 0 || (Token.Len == 1 && Token.Ptr[0] == '.')) {
			goto ResumeParsing;
		}

		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (Prefix != 0 && Heap->Len == (size_t)Prefix) {
				goto ResumeParsing;
			}

			if (Heap->Len == 0 || BifrostIsLastCompParentDir__(Heap) == 0) {
				goto AddComponent;
			}

			Heap->Len -= 1;

			while (Heap->Len > (size_t)Prefix) {
				if (Heap->Ptr[Heap->Len -= 1] == BIFROST_PATHSEP) {
					Heap->Len += 1;
					goto ResumeParsing;
				}
			}

			Heap->Len = (size_t)Prefix;
			goto ResumeParsing;
		}

		AddComponent:
			(void)memcpy(&Heap->Ptr[Heap->Len], Token.Ptr, Token.Len += ((Cursor != OldPath.Len) ? 1 : 0));
			Heap->Len += Token.Len;

		ResumeParsing:
			Token.Len = 0;
	}

	ExitFunction:
		if (Heap->Len == 0) {
			Heap->Ptr[0] = '.';
			Heap->Len += 1;
		}

		return (Heap->Ptr[Heap->Len] = '\0', Prefix);
}

//+=============================================================================================================+
//| #if !defined(_WIN32).                                                                                       |
//+=============================================================================================================+
#else

//+=============================================================================================================+
//| Normalizes a filepath, eliminating parent directory components (..), current directory components (.),      |
//| and multiple path seperators, while being aware of filepath prefixes and their conventions.                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure to store the normalized filepath into.                                  |
//| * Path is the filepath to normalize.                                                                        |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Path must be passed in as non-NULL pointers.                                                        |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * On success, this function adds a terminating NUL byte to Heap->Ptr[Heap->Len].                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error.                                            |
//+=============================================================================================================+
ssize_t BifrostNormalize(struct BifrostHeap *Heap, const char *Path) {
	if (Heap == NULL || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	struct BifrostSlice Slice = { .Ptr = (char *)Path, .Len = strlen(Path) };
	ssize_t Prefix = 0;

	if (Slice.Len + 1 > Heap->Cap) {
		size_t New = Slice.Len + 1;

		if ((Prefix = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > New) ? BIFROST_BUFSIZE : New, BIFROST_MEM_RALLOC)) < 0) {
			return Prefix;
		}
	}

	if (Slice.Ptr[0] == BIFROST_PATHSEP) {
		Prefix = (Slice.Len >= 2 && Slice.Ptr[0] == Slice.Ptr[1] && (Slice.Len == 2 || Slice.Ptr[0] != Slice.Ptr[2])) ? 2 : 1;
	}

	(void)memcpy(Heap->Ptr, Slice.Ptr, Heap->Len = (size_t)Prefix);

	if (Slice.Len == Heap->Len) {
		goto ExitFunction;
	}

	struct BifrostSlice Token = { 0 };

	for (size_t Cursor = (size_t)Prefix; Cursor < Slice.Len + 1; Cursor += 1) {
		if (Cursor != Slice.Len && Slice.Ptr[Cursor] != BIFROST_PATHSEP) {
			Token.Len += 1;
			continue;
		}

		Token.Ptr = &Slice.Ptr[Cursor - Token.Len];

		if (Token.Len == 0 || (Token.Len == 1 && Token.Ptr[0] == '.')) {
			goto ResumeParsing;
		}

		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (Prefix != 0 && Heap->Len == (size_t)Prefix) {
				goto ResumeParsing;
			}

			if (Heap->Len == 0 || BifrostIsLastCompParentDir__(Heap) == 0) {
				goto AddComponent;
			}

			Heap->Len -= 1;

			while (Heap->Len > (size_t)Prefix) {
				if (Heap->Ptr[Heap->Len -= 1] == BIFROST_PATHSEP) {
					Heap->Len += 1;
					goto ResumeParsing;
				}
			}

			Heap->Len = (size_t)Prefix;
			goto ResumeParsing;
		}

		AddComponent:
			(void)memcpy(&Heap->Ptr[Heap->Len], Token.Ptr, Token.Len += ((Cursor != Slice.Len) ? 1 : 0));
			Heap->Len += Token.Len;

		ResumeParsing:
			Token.Len = 0;
	}

	ExitFunction:
		if (Heap->Len == 0) {
			Heap->Ptr[0] = '.';
			Heap->Len += 1;
		}

		return (Heap->Ptr[Heap->Len] = '\0', Prefix);
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif
