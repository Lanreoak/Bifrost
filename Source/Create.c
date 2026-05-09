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

#if !defined(__ANDROID__) && !defined(_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#include <Bifrost.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>

#if defined(_WIN32)
	#define WIN32_LEAN_AND_MEAN (1)
	#include <windows.h>
#endif

//+=============================================================================================================+
//| Creates a new directory with the specified permissions.                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the string containing the directory to create.                                                    |
//| * Mode is the file permission bit to set when creating the directory.                                       |
//| * FollowSymlink specifies if encountered symbolic links are considered errors or not.                       |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Path must be passed in as a non-NULL pointer.                                                             |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//| * Mode is silently masked with the umask of the calling process.                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostCreateDir__(const char *Path, unsigned Mode, int FollowSymlink) {
	#if defined(_WIN32)
		int Error = 0;

		if (mkdir(Path) == 0 || (Error = -errno) != -EEXIST) {
			return Error;
		}

		if ((Mode = GetFileAttributes(Path)) == INVALID_FILE_ATTRIBUTES) {
			return -BifrostMapError(GetLastError());
		}

		if ((Mode & FILE_ATTRIBUTE_DIRECTORY) != FILE_ATTRIBUTE_DIRECTORY) {
			return -ENOTDIR;
		}

		return (FollowSymlink == 1) ? Error : (((Mode & FILE_ATTRIBUTE_REPARSE_POINT) == FILE_ATTRIBUTE_REPARSE_POINT) ? -ENOTDIR : Error);
	#else
		int Error = 0;

		if (mkdir(Path, Mode) == 0 || (Error = -errno) != -EEXIST) {
			return Error;
		}

		struct stat Stat = { 0 };
		return (((FollowSymlink == 1) ? stat(Path, &Stat) : lstat(Path, &Stat)) < 0) ? -errno : (((Stat.st_mode & S_IFMT) != S_IFDIR) ? -ENOTDIR : Error);
	#endif
}

//+=============================================================================================================+
//| Creates all the missing parent directories in the specified filepath.                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure containing the normalized filepath.                                     |
//| * Prefix is the length of the filepath prefix.                                                              |
//| * Mode is the file permission bit to set when creating the missing directories.                             |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap must contain a filepath already normalized by BifrostNormalize().                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostCreateParents__(struct BifrostHeap *Heap, size_t Prefix, unsigned int Mode) {
	size_t ParentLen = 0;

	for (size_t Cursor = Heap->Len - 1; Cursor > Prefix; Cursor -= 1) {
		if (Cursor != Heap->Len - 1 && Heap->Ptr[Cursor] == BIFROST_PATHSEP) {
			ParentLen = Cursor;
			break;
		}
	}

	int Error = 0;

	if (ParentLen != 0) {
		for (size_t Cursor = Prefix; (Error == 0 || Error == -EEXIST) && Cursor < ParentLen + 1; Cursor += 1) {
			if (Cursor == ParentLen || Heap->Ptr[Cursor] == BIFROST_PATHSEP) {
				Heap->Ptr[Cursor] = '\0';
					Error = BifrostCreateDir__(Heap->Ptr, Mode, 1);
				Heap->Ptr[Cursor] = BIFROST_PATHSEP;
			}
		}
	}

	return Error;
}

//+=============================================================================================================+
//| Creates a new directory in the specified path.                                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the filepath of the directory to create.                                                          |
//| * Mode is the file permission bit to set when creating the directory.                                       |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_CREATEALL                                                                                    |
//|   Create all the missing parent directories before creating the specified directory.                        |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Path must be passed in as non-NULL pointers.                                                        |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * If BIFROST_PATH_CREATEALL is set in Flag:                                                                 |
//|   - Mode is used as the file permission bit for all missing parent directories.                             |
//| * The specified permissions bits in Mode are masked with the umask of the calling process by mkdir(2).      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
int BifrostCreateDir(struct BifrostHeap *Heap, const char *Path, unsigned int Mode, int Flag) {
	if (Heap == NULL || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	ssize_t Prefix = BifrostNormalize(Heap, Path);

	if ((Flag & BIFROST_PATH_CREATEALL) == BIFROST_PATH_CREATEALL) {
		if (Prefix >= 0) {
			Prefix = BifrostCreateParents__(Heap, (size_t)Prefix, Mode);
		}
	}

	return (Prefix < 0 && Prefix != -EEXIST) ? Prefix : BifrostCreateDir__(Heap->Ptr, Mode, 0);
}

//+=============================================================================================================+
//| Creates all the missing parent directories in the specified path.                                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the input filepath.                                                                               |
//| * Mode is the file permission bit to set when creating the missing directories.                             |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Path must be passed in as non-NULL pointers.                                                        |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * The basename of the filepath is not created by this function.                                             |
//| * The specified permissions bits in Mode are masked with the umask of the calling process by mkdir(2).      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
int BifrostCreateDirName(struct BifrostHeap *Heap, const char *Path, unsigned int Mode) {
	if (Heap == NULL || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	ssize_t Prefix = 0;
	return ((Prefix = BifrostNormalize(Heap, Path)) < 0) ? Prefix : BifrostCreateParents__(Heap, (size_t)Prefix, Mode);
}
