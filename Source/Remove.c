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
#include <dirent.h>
#include <errno.h>

//+=============================================================================================================+
//| Deletes the specified directory.                                                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the filepath of the directory to delete.                                                          |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Path must be passed in as a non-NULL pointer.                                                             |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static inline int BifrostRemoveDir__(const char *Path) {
	return (rmdir(Path) < 0) ? -errno : 0;
}

//+=============================================================================================================+
//| Deletes the specified file.                                                                                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the filepath of the file to delete.                                                               |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Path must be passed in as a non-NULL pointer.                                                             |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static inline int BifrostRemoveFile__(const char *Path) {
	return (unlink(Path) < 0) ? -errno : 0;
}

//+=============================================================================================================+
//| Recursively deletes the contents of the specified directory.                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure containing the normalized filepath.                                     |
//| * Prefix is the length of the filepath prefix.                                                              |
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
static int BifrostRemoveChildren__(struct BifrostHeap *Heap, size_t Prefix) {
	DIR *Dir = opendir(Heap->Ptr);

	if (Dir == NULL) {
		return -errno;
	}

	size_t OldLen = Heap->Len;
	int Error = 0;

	struct dirent *Dirent = NULL;

	while ((Dirent = readdir(Dir)) != NULL) {
		if (Dirent->d_name[0] == '\0') {
			continue;
		}

		if (Dirent->d_name[0] == '.' && (Dirent->d_name[1] == '\0' || (Dirent->d_name[1] == '.' && Dirent->d_name[2] == '\0'))) {
			continue;
		}

		if ((Error = BifrostHeapAppend(Heap, "%s%s", (Heap->Len == Prefix) ? "" : (char[]) { BIFROST_PATHSEP, '\0' }, Dirent->d_name)) < 0) {
			return Error;
		}

		if ((Error = BifrostRemoveFile__(Heap->Ptr)) < 0) {
			if (Error != -EISDIR && Error != -EPERM && Error != -EACCES) {
				return Error;
			}

			if ((Error = BifrostRemoveDir__(Heap->Ptr)) < 0) {
				if (Error != -ENOTEMPTY || (Error = BifrostRemoveChildren__(Heap, Prefix)) < 0 || (Error = BifrostRemoveDir__(Heap->Ptr)) < 0) {
					return Error;
				}
			}
		}

		Heap->Ptr[Heap->Len = OldLen] = '\0';
	}

	(void)closedir(Dir);
	return 0;
}

//+=============================================================================================================+
//| Deletes the file / directory in the specified path.                                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the filepath of the file / directory to delete.                                                   |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_REMOVEALL                                                                                    |
//|   If Path is a directory, recursively delete all its contents.                                              |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Path must be passed in as non-NULL pointers.                                                        |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
int BifrostRemove(struct BifrostHeap *Heap, const char *Path, int Flags) {
	if (Heap == NULL || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	ssize_t Prefix = BifrostNormalize(Heap, Path);

	if (Prefix < 0) {
		return Prefix;
	}

	int Error = 0;

	if (Heap->Len > (size_t)Prefix && Heap->Ptr[Heap->Len - 1] == BIFROST_PATHSEP) {
		Heap->Ptr[Heap->Len -= 1] = '\0';
		goto RemoveDir;
	}

	if ((Error = BifrostRemoveFile__(Heap->Ptr)) == 0 || (Error != -EISDIR && Error != -EPERM && Error != -EACCES)) {
		return Error;
	}

	RemoveDir:
		return ((Flags & BIFROST_PATH_REMOVEALL) == BIFROST_PATH_REMOVEALL && (Error = BifrostRemoveChildren__(Heap, (size_t)Prefix)) < 0) ? Error : BifrostRemoveDir__(Heap->Ptr);
}
