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

#if defined(_WIN32)
	#if !defined(WIN32_LEAN_AND_MEAN)
		#define WIN32_LEAN_AND_MEAN (1)
	#endif
	#include <windows.h>
#endif

#if defined(_WIN32)

//+=============================================================================================================+
//| Maps the specified Windows error code to the equivalent errno value.                                        |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Error:                                                                                                    |
//|   The Windows error code to translate.                                                                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the translated errno value. Calling this function on a non-Windows operating      |
//| system will always yield ENOSYS.                                                                            |
//+=============================================================================================================+
int BifrostMapError(unsigned int Error) {
	switch (Error) {
		case 0:
			return 0;

		case ERROR_BAD_ENVIRONMENT:
			return E2BIG;

		case ERROR_ACCESS_DENIED:
		case ERROR_CURRENT_DIRECTORY:
		case ERROR_ELEVATION_REQUIRED:
		case ERROR_INVALID_ACCESS:
		case ERROR_LOCK_FAILED:
		case ERROR_LOCK_VIOLATION:
		case ERROR_NETWORK_ACCESS_DENIED:
		case ERROR_NOT_LOCKED:
		case ERROR_SHARING_VIOLATION:
			return EACCES;

		case ERROR_BUSY_DRIVE:
		case ERROR_DRIVE_LOCKED:
		case ERROR_IO_PENDING:
		case ERROR_NO_PROC_SLOTS:
		case ERROR_PIPE_BUSY:
		case ERROR_REDIR_PAUSED:
		case ERROR_SHARING_PAUSED:
		case ERROR_TOO_MANY_CMDS:
			return EAGAIN;

		case ERROR_DIRECT_ACCESS_HANDLE:
		case ERROR_INVALID_HANDLE:
		case ERROR_INVALID_TARGET_HANDLE:
			return EBADF;

		case ERROR_NETWORK_BUSY:
		case ERROR_NOT_READY:
		case ERROR_OUT_OF_PAPER:
		case ERROR_PRINTQ_FULL:
		case ERROR_REM_NOT_LIST:
			return EBUSY;

		case ERROR_CHILD_NOT_COMPLETE:
		case ERROR_WAIT_NO_CHILDREN:
			return ECHILD;

		case ERROR_ALREADY_ASSIGNED:
		case ERROR_ALREADY_EXISTS:
		case ERROR_DUP_NAME:
		case ERROR_FILE_EXISTS:
			return EEXIST;

		case ERROR_DIR_NOT_EMPTY:
			return ENOTEMPTY;

		case ERROR_ADAP_HDW_ERR:
		case ERROR_BAD_COMMAND:
		case ERROR_BAD_LENGTH:
		case ERROR_BAD_NET_RESP:
		case ERROR_CRC:
		case ERROR_FAIL_I24:
		case ERROR_GEN_FAILURE:
		case ERROR_NET_WRITE_FAULT:
		case ERROR_NOT_DOS_DISK:
		case ERROR_READ_FAULT:
		case ERROR_TOO_MANY_SESS:
		case ERROR_UNEXP_NET_ERR:
		case ERROR_WRITE_FAULT:
			return EIO;

		case ERROR_NO_MORE_SEARCH_HANDLES:
		case ERROR_TOO_MANY_OPEN_FILES:
			return EMFILE;

		case ERROR_BUFFER_OVERFLOW:
		case ERROR_FILENAME_EXCED_RANGE:
			return ENAMETOOLONG;

		case ERROR_SHARING_BUFFER_EXCEEDED:
		case ERROR_TOO_MANY_NAMES:
			return ENFILE;

		case ERROR_BAD_DEV_TYPE:
		case ERROR_DEV_NOT_EXIST:
			return ENODEV;

		case ERROR_NOT_SUPPORTED:
			return EOPNOTSUPP;

		case ERROR_BAD_NETPATH:
		case ERROR_BAD_NET_NAME:
		case ERROR_BAD_PATHNAME:
		case ERROR_FILE_NOT_FOUND:
		case ERROR_INVALID_DRIVE:
		case ERROR_INVALID_NAME:
		case ERROR_NETNAME_DELETED:
		case ERROR_NO_MORE_FILES:
		case ERROR_OPEN_FAILED:
		case ERROR_PATH_NOT_FOUND:
		case ERROR_PRINT_CANCELLED:
			return ENOENT;

		case ERROR_BAD_FORMAT:
			return ENOEXEC;

		case ERROR_ARENA_TRASHED:
		case ERROR_INSUFFICIENT_BUFFER:
		case ERROR_INVALID_BLOCK:
		case ERROR_NOT_ENOUGH_MEMORY:
		case ERROR_OUT_OF_STRUCTURES:
			return ENOMEM;

		case ERROR_CANNOT_MAKE:
		case ERROR_DISK_FULL:
		case ERROR_HANDLE_DISK_FULL:
		case ERROR_NO_SPOOL_SPACE:
			return ENOSPC;

		case ERROR_DIRECTORY:
			return ENOTDIR;

		case ERROR_BAD_UNIT:
		case ERROR_SECTOR_NOT_FOUND:
		case ERROR_WRONG_DISK:
			return ENXIO;

		case ERROR_INVALID_PASSWORD:
			return EPERM;

		case ERROR_BAD_PIPE:
		case ERROR_BROKEN_PIPE:
		case ERROR_PIPE_NOT_CONNECTED:
			return EPIPE;

		case ERROR_WRITE_PROTECT:
			return EROFS;

		case ERROR_SEEK:
		case ERROR_SEEK_ON_DEVICE:
			return ESPIPE;

		case ERROR_PROC_NOT_FOUND:
			return ESRCH;

		case ERROR_DISK_CHANGE:
		case ERROR_NOT_SAME_DEVICE:
			return EXDEV;

		case ERROR_CANT_RESOLVE_FILENAME:
			return ELOOP;

		default:
			return EINVAL;
	}
}

//+=============================================================================================================+
//| #if !defined(_WIN32).                                                                                       |
//+=============================================================================================================+
#else

//+=============================================================================================================+
//| Maps the specified Windows error code to the equivalent errno value.                                        |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Error:                                                                                                    |
//|   The Windows error code to translate.                                                                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the translated errno value. Calling this function on a non-Windows operating      |
//| system will always yield ENOSYS.                                                                            |
//+=============================================================================================================+
int BifrostMapError(unsigned int Error) {
	return (void)Error, ENOSYS;
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif
