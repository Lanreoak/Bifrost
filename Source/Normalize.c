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
#include <string.h>

//+=============================================================================================================+
//| Checks if the last filepath component in Heap->Ptr is the parent directory (..) component.                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to containing the filepath to check. Heap, Heap->Ptr must be passed in as non-NULL pointers    |
//|   Heap->Len must be the exact length of the filepath in Heap->Ptr, excluding the terminating NUL byte.      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the last component is the parent directory component, and will return -1     |
//| if not.                                                                                                     |
//+=============================================================================================================+
static int BifrostIsLastCompParentDir__(struct BifrostHeap *Heap) {
	if (Heap->Len < 3) {
		return -1;
	}

	struct BifrostSlice Slice = {
		.Ptr = (char [5]) { BIFROST_PATHSEP[0], '.', '.', BIFROST_PATHSEP[0], '\0' },
		.Len = (Heap->Len == 3) ? 3 : 4
	};

	return (memcmp(&Heap->Ptr[Heap->Len - Slice.Len], &Slice.Ptr[4 - Slice.Len], Slice.Len) == 0) ? 0 : -1;
}

#if defined(_WIN32)

//+=============================================================================================================+
//| Detects and computes the length of the UNC filepath prefix.                                                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path:                                                                                                     |
//|   The string slice containing the filepath to process. Path, Path->Ptr must be passed in as non-NULL        |
//|   pointers and Path->Len must be exact length of the filepath in Path->Ptr, excluding the terminating NUL   |
//|   byte.                                                                                                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix.                                                |
//+=============================================================================================================+
static size_t BifrostProcessUncPrefix__(struct BifrostSlice *Path) {
	size_t Prefix = 2;

	for (size_t Cursor = Prefix, TokLen = 0, TokBeg = 0, Seen = 0; Cursor < Path->Len + 1; Cursor += 1) {
		if (Cursor != Path->Len && Path->Ptr[Cursor] != BIFROST_PATHSEP[0]) {
			TokLen += 1;
			continue;
		}

		if (TokLen == 0) {
			continue;
		}

		if (Path->Ptr[TokBeg = Cursor - TokLen] == '.' && (TokLen == 1 || (TokLen == 2 && Path->Ptr[TokBeg + 1] == '.'))) {
			break;
		}

		(void)memmove(&Path->Ptr[Prefix], &Path->Ptr[TokBeg], Path->Len - TokBeg);
		Path->Len -= (TokBeg - Prefix), Cursor -= (TokBeg - Prefix), Prefix = Cursor + ((Cursor == Path->Len) ? 0 : 1);

		if (Cursor == Path->Len || (Seen += 1) == 2) {
			break;
		}

		TokLen = 0;
	}

	return Path->Ptr[Path->Len] = '\0', Prefix;
}

//+=============================================================================================================+
//| Detects and computes the length of the filepath prefix.                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path:                                                                                                     |
//|   The string slice containing the filepath to process. Path, Path->Ptr must be passed in as non-NULL        |
//|   pointers and Path->Len must be exact length of the filepath in Path->Ptr, excluding the terminating NUL   |
//|   byte.                                                                                                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix.                                                |
//+=============================================================================================================+
static size_t BifrostProcessPrefix__(struct BifrostSlice *Path) {
	// The filepath prefix is '\\.' or '\\.\'.
	if (Path->Len >= 3 && Path->Ptr[0] == BIFROST_PATHSEP[0] && Path->Ptr[0] == Path->Ptr[1] && Path->Ptr[2] == '.') {
		if (Path->Len == 3 || Path->Ptr[0] == Path->Ptr[3]) {
			return (Path->Len == 3) ? 3 : 4;
		}
	}

	// The filepath prefix is 'X:' or 'X:\' (where X is an ASCII letter).
	if (Path->Len >= 2 && BifrostIsAlpha(Path->Ptr[0]) == 0 && Path->Ptr[1] == ':') {
		if (Path->Len == 2 || Path->Ptr[2] == BIFROST_PATHSEP[0]) {
			return (Path->Len == 2) ? 2 : 3;
		}
	}

	// The filepath prefix is '\\'.
	if (Path->Len >= 2 && Path->Ptr[0] == BIFROST_PATHSEP[0] && Path->Ptr[0] == Path->Ptr[1]) {
		if (Path->Len == 2 || Path->Ptr[0] != Path->Ptr[2]) {
			return BifrostProcessUncPrefix__(Path);
		}
	}

	return (Path->Len >= 1 && Path->Ptr[0] == BIFROST_PATHSEP[0]) ? 1 : 0;
}

//+=============================================================================================================+
//| Normalizes a filepath, eliminating parent directory components (..), current directory components (.),      |
//| and multiple path seperators, while being aware of filepath prefixes and their conventions.                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to store the normalized filepath into. Heap must be passed in as non-NULL pointer and          |
//|   Heap->Cap must be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and       |
//|   must be freed by the caller. Heap is NUL terminated on success.                                           |
//|                                                                                                             |
//| * Path:                                                                                                     |
//|   The filepath to normalize. Path must be passed in as a non-NULL pointer to a non-empty, NUL terminated    |
//|   string.                                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error, i.e., -errno.                              |
//+=============================================================================================================+
long long int BifrostNormalize(struct BifrostHeap *Heap, const char *Path) {
	if (Heap == NULL || Heap->Cap >= PTRDIFF_MAX || (Heap->Cap != 0 && Heap->Ptr == NULL) || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	size_t PathLen = strlen(Path);

	// The filepath prefix is '\\?', '\\?\', '\??' or '\??\'. Do not normalize the filepath.
	if (PathLen >= 3 && Path[0] == '\\' && (Path[0] == Path[1] || Path[1] == '?') && Path[2] == '?' && (PathLen == 3 || Path[0] == Path[3])) {
		size_t Prefix = PathLen + 1;

		if (Prefix > Heap->Cap) {
			int Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > Prefix) ? BIFROST_BUFSIZE : Prefix, BIFROST_MEM_RALLOC);

			if (Error < 0) {
				return Error;
			}
		}

		return (void)memcpy(Heap->Ptr, Path, (Heap->Len = PathLen) + 1), (long long int)((PathLen == 3) ? 3 : 4);
	}

	size_t Prefix = (PathLen + 1) * 2;

	if (Prefix > Heap->Cap) {
		int Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > Prefix) ? BIFROST_BUFSIZE : Prefix, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			return Error;
		}
	}

	struct BifrostSlice Slice = { .Ptr = memcpy(&Heap->Ptr[PathLen + 1], Path, PathLen + 1), .Len = PathLen };

	for (size_t Cursor = 0; Cursor < Slice.Len; Cursor += 1) {
		if (Slice.Ptr[Cursor] == '/') {
			Slice.Ptr[Cursor] = BIFROST_PATHSEP[0];
		}
	}

	Heap->Len = 0;
	Prefix = BifrostProcessPrefix__(&Slice);

	if (Prefix != 0) {
		(void)memcpy(Heap->Ptr, Slice.Ptr, Heap->Len = Prefix);

		if (Slice.Len == Heap->Len) {
			goto ExitFunction;
		}
	}

	Slice.Ptr += Prefix, Slice.Len -= Prefix;

	for (struct BifrostToken Token = { 0 }, Inner = { 0 }; BifrostSplit(&Token, Slice.Ptr, Slice.Len, BIFROST_PATHSEP) == 0; /* ( x _ x) */) {
		if (Token.Len == 0 || (Token.Len == 1 && Token.Ptr[0] == '.')) {
			continue;
		}

		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (Prefix != 0 && Heap->Len == Prefix) {
				continue;
			}

			if (Heap->Len == 0 || BifrostIsLastCompParentDir__(Heap) == 0) {
				goto AddComponent;
			}

			for (Inner.Ind = 0; BifrostSplitReversed(&Inner, Heap->Ptr, Heap->Len -= 1, BIFROST_PATHSEP) == 0; /* ( x _ x) */) {
				Heap->Len -= Inner.Len;
				break;
			}

			continue;
		}

	AddComponent:
		(void)memcpy(&Heap->Ptr[Heap->Len], Token.Ptr, Token.Len += ((Token.Ind <= Slice.Len) ? 1 : 0));
		Heap->Len += Token.Len;
	}

ExitFunction:
	return Heap->Ptr[(Heap->Len == 0) ? (Heap->Ptr[0] = '.', Heap->Len += 1) : Heap->Len] = '\0', (long long int)Prefix;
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
//| * Heap:                                                                                                     |
//|   The memory to store the normalized filepath into. Heap must be passed in as non-NULL pointer and          |
//|   Heap->Cap must be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and       |
//|   must be freed by the caller. Heap is NUL terminated on success.                                           |
//|                                                                                                             |
//| * Path:                                                                                                     |
//|   The filepath to normalize. Path must be passed in as a non-NULL pointer to a non-empty, NUL terminated    |
//|   string.                                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error, i.e., -errno.                              |
//+=============================================================================================================+
long long int BifrostNormalize(struct BifrostHeap *Heap, const char *Path) {
	if (Heap == NULL || Heap->Cap >= PTRDIFF_MAX || (Heap->Cap != 0 && Heap->Ptr == NULL) || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	struct BifrostHeap Slice = { .Ptr = (char *)Path, .Len = strlen(Path), .Cap = Slice.Len + 1 };

	if (Slice.Cap > Heap->Cap) {
		int Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > Slice.Cap) ? BIFROST_BUFSIZE : Slice.Cap, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			return Error;
		}
	}

	size_t Prefix = (Slice.Ptr[0] == BIFROST_PATHSEP[0]) ? 1 : 0;
	Heap->Len = 0;

	if (Prefix == 1) {
		if (Slice.Len >= 2 && Slice.Ptr[0] == Slice.Ptr[1] && (Slice.Len == 2 || Slice.Ptr[0] != Slice.Ptr[2])) {
			Prefix = 2;
		}

		(void)memcpy(Heap->Ptr, Slice.Ptr, Heap->Len = Prefix);

		if (Slice.Len == Heap->Len) {
			goto ExitFunction;
		}
	}

	Slice.Ptr += Prefix, Slice.Len -= Prefix;

	for (struct BifrostToken Token = { 0 }, Inner = { 0 }; BifrostSplit(&Token, Slice.Ptr, Slice.Len, BIFROST_PATHSEP) == 0; /* ( x _ x) */) {
		if (Token.Len == 0 || (Token.Len == 1 && Token.Ptr[0] == '.')) {
			continue;
		}

		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (Prefix != 0 && Heap->Len == Prefix) {
				continue;
			}

			if (Heap->Len == 0 || BifrostIsLastCompParentDir__(Heap) == 0) {
				goto AddComponent;
			}

			for (Inner.Ind = 0; BifrostSplitReversed(&Inner, Heap->Ptr, Heap->Len -= 1, BIFROST_PATHSEP) == 0; /* ( x _ x) */) {
				Heap->Len -= Inner.Len;
				break;
			}

			continue;
		}

	AddComponent:
		(void)memcpy(&Heap->Ptr[Heap->Len], Token.Ptr, Token.Len += ((Token.Ind <= Slice.Len) ? 1 : 0));
		Heap->Len += Token.Len;
	}

ExitFunction:
	return Heap->Ptr[(Heap->Len == 0) ? (Heap->Ptr[0] = '.', Heap->Len += 1) : Heap->Len] = '\0', (long long int)Prefix;
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif
