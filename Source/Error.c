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
	#define WIN32_LEAN_AND_MEAN (1)
	#include <windows.h>
#endif

//+=============================================================================================================+
//| Maps the provided Windows error code to the equivalent errno value.                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * ErrNum is the error code to translate.                                                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return an errno value.                                                                   |
//+=============================================================================================================+
#if !defined(_WIN32)

int BifrostMapError(unsigned int ErrNum) {
	(void)ErrNum;
	return EINVAL;
}

//+=============================================================================================================+
//| #if defined(_WIN32).                                                                                        |
//+=============================================================================================================+
#else

int BifrostMapError(unsigned int ErrNum) {
	switch (ErrNum) {
		case 0:
		{
			return 0;
		};

		case ERROR_BAD_ENVIRONMENT:
		{
			return E2BIG;
		};

		case ERROR_ACCESS_DENIED:
		case ERROR_CURRENT_DIRECTORY:
		case ERROR_INVALID_ACCESS:
		case ERROR_LOCK_FAILED:
		case ERROR_LOCK_VIOLATION:
		case ERROR_NETWORK_ACCESS_DENIED:
		case ERROR_NOT_LOCKED:
		case ERROR_SHARING_VIOLATION:
		{
			return EACCES;
		};

		case ERROR_BUSY_DRIVE:
		case ERROR_DRIVE_LOCKED:
		case ERROR_NO_PROC_SLOTS:
		case ERROR_PIPE_BUSY:
		case ERROR_REDIR_PAUSED:
		case ERROR_SHARING_PAUSED:
		case ERROR_TOO_MANY_CMDS:
		{
			return EAGAIN;
		};

		case ERROR_DIRECT_ACCESS_HANDLE:
		case ERROR_INVALID_HANDLE:
		case ERROR_INVALID_TARGET_HANDLE:
		{
			return EBADF;
		};

		case ERROR_NETWORK_BUSY:
		case ERROR_NOT_READY:
		case ERROR_OUT_OF_PAPER:
		case ERROR_PRINTQ_FULL:
		case ERROR_REM_NOT_LIST:
		{
			return EBUSY;
		};

		case ERROR_CHILD_NOT_COMPLETE:
		case ERROR_WAIT_NO_CHILDREN:
		{
			return ECHILD;
		};

		case ERROR_ALREADY_ASSIGNED:
		case ERROR_ALREADY_EXISTS:
		case ERROR_DUP_NAME:
		case ERROR_FILE_EXISTS:
		{
			return EEXIST;
		};

		case ERROR_DIR_NOT_EMPTY:
		{
			return ENOTEMPTY;
		};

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
		{
			return EIO;
		};

		case ERROR_NO_MORE_SEARCH_HANDLES:
		case ERROR_TOO_MANY_OPEN_FILES:
		{
			return EMFILE;
		};

		case ERROR_BUFFER_OVERFLOW:
		case ERROR_FILENAME_EXCED_RANGE:
		{
			return ENAMETOOLONG;
		};

		case ERROR_SHARING_BUFFER_EXCEEDED:
		case ERROR_TOO_MANY_NAMES:
		{
			return ENFILE;
		};

		case ERROR_BAD_DEV_TYPE:
		case ERROR_DEV_NOT_EXIST:
		{
			return ENODEV;
		};

		case ERROR_NOT_SUPPORTED:
		{
			return EOPNOTSUPP;
		};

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
		{
			return ENOENT;
		};

		case ERROR_BAD_FORMAT:
		{
			return ENOEXEC;
		};

		case ERROR_OUT_OF_STRUCTURES:
		case ERROR_ARENA_TRASHED:
		case ERROR_INVALID_BLOCK:
		case ERROR_NOT_ENOUGH_MEMORY:
		{
			return ENOMEM;
		};

		case ERROR_CANNOT_MAKE:
		case ERROR_DISK_FULL:
		case ERROR_HANDLE_DISK_FULL:
		case ERROR_NO_SPOOL_SPACE:
		{
			return ENOSPC;
		};

		case ERROR_DIRECTORY:
		{
			return ENOTDIR;
		};

		case ERROR_BAD_UNIT:
		case ERROR_SECTOR_NOT_FOUND:
		case ERROR_WRONG_DISK:
		{
			return ENXIO;
		};

		case ERROR_INVALID_PASSWORD:
		{
			return EPERM;
		};

		case ERROR_BAD_PIPE:
		case ERROR_BROKEN_PIPE:
		case ERROR_PIPE_NOT_CONNECTED:
		{
			return EPIPE;
		};

		case ERROR_WRITE_PROTECT:
		{
			return EROFS;
		};

		case ERROR_SEEK:
		case ERROR_SEEK_ON_DEVICE:
		{
			return ESPIPE;
		};

		case ERROR_PROC_NOT_FOUND:
		{
			return ESRCH;
		};

		case ERROR_DISK_CHANGE:
		case ERROR_NOT_SAME_DEVICE:
		{
			return EXDEV;
		};

		case ERROR_CANT_RESOLVE_FILENAME:
		{
			return ELOOP;
		};

		default:
		{
			return EINVAL;
		};
	}
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif

//+=============================================================================================================+
//| Look up table for error numbers.                                                                            |
//+=============================================================================================================+
static const char *BifrostErrorTable[] = {
	#if defined(EPERM)
		[EPERM] = "Operation not permitted",
	#endif

	#if defined(ENOENT)
		[ENOENT] = "No such file or directory",
	#endif

	#if defined(ESRCH)
		[ESRCH] = "No such process",
	#endif

	#if defined(EINTR)
		[EINTR] = "Interrupted system call",
	#endif

	#if defined(EIO)
		[EIO] = "I/O error",
	#endif

	#if defined(ENXIO)
		[ENXIO] = "No such device or address",
	#endif

	#if defined(E2BIG)
		[E2BIG] = "Argument list too long",
	#endif

	#if defined(ENOEXEC)
		[ENOEXEC] = "Exec format error",
	#endif

	#if defined(EBADF)
		[EBADF] = "Bad file number",
	#endif

	#if defined(ECHILD)
		[ECHILD] = "No child processes",
	#endif

	#if defined(EAGAIN)
		[EAGAIN] = "Try again",
	#endif

	#if defined(EWOULDBLOCK) && (!defined(EAGAIN) || EAGAIN != EWOULDBLOCK)
		[EWOULDBLOCK] = "Operation would block",
	#endif

	#if defined(ENOMEM)
		[ENOMEM] = "Out of memory",
	#endif

	#if defined(EACCES)
		[EACCES] = "Permission denied",
	#endif

	#if defined(EFAULT)
		[EFAULT] = "Bad address",
	#endif

	#if defined(ENOTBLK)
		[ENOTBLK] = "Block device required",
	#endif

	#if defined(EBUSY)
		[EBUSY] = "Device or resource busy",
	#endif

	#if defined(EEXIST)
		[EEXIST] = "File exists",
	#endif

	#if defined(EXDEV)
		[EXDEV] = "Cross-device link",
	#endif

	#if defined(ENODEV)
		[ENODEV] = "No such device",
	#endif

	#if defined(ENOTDIR)
		[ENOTDIR] = "Not a directory",
	#endif

	#if defined(EISDIR)
		[EISDIR] = "Is a directory",
	#endif

	#if defined(EINVAL)
		[EINVAL] = "Invalid argument",
	#endif

	#if defined(ENFILE)
		[ENFILE] = "File table overflow",
	#endif

	#if defined(EMFILE)
		[EMFILE] = "Too many open files",
	#endif

	#if defined(ENOTTY)
		[ENOTTY] = "Not a typewriter",
	#endif

	#if defined(ETXTBSY)
		[ETXTBSY] = "Text file busy",
	#endif

	#if defined(EFBIG)
		[EFBIG] = "File too large",
	#endif

	#if defined(ENOSPC)
		[ENOSPC] = "No space left on device",
	#endif

	#if defined(ESPIPE)
		[ESPIPE] = "Illegal seek",
	#endif

	#if defined(EROFS)
		[EROFS] = "Read-only file system",
	#endif

	#if defined(EMLINK)
		[EMLINK] = "Too many links",
	#endif

	#if defined(EPIPE)
		[EPIPE] = "Broken pipe",
	#endif

	#if defined(EDOM)
		[EDOM] = "Math argument out of domain of func",
	#endif

	#if defined(ERANGE)
		[ERANGE] = "Math result not representable",
	#endif

	#if defined(EDEADLK)
		[EDEADLK] = "Resource deadlock would occur",
	#endif

	#if defined(EDEADLOCK) && (!defined(EDEADLK) || EDEADLK != EDEADLOCK)
		[EDEADLOCK] = "Resource deadlock would occur",
	#endif

	#if defined(ENAMETOOLONG)
		[ENAMETOOLONG] = "File name too long",
	#endif

	#if defined(ENOLCK)
		[ENOLCK] = "No record locks available",
	#endif

	#if defined(ENOSYS)
		[ENOSYS] = "Invalid system call number",
	#endif

	#if defined(ENOTEMPTY)
		[ENOTEMPTY] = "Directory not empty",
	#endif

	#if defined(ELOOP)
		[ELOOP] = "Too many symbolic links encountered",
	#endif

	#if defined(ENOMSG)
		[ENOMSG] = "No message of desired type",
	#endif

	#if defined(EIDRM)
		[EIDRM] = "Identifier removed",
	#endif

	#if defined(ECHRNG)
		[ECHRNG] = "Channel number out of range",
	#endif

	#if defined(EL2NSYNC)
		[EL2NSYNC] = "Level 2 not synchronized",
	#endif

	#if defined(EL3HLT)
		[EL3HLT] = "Level 3 halted",
	#endif

	#if defined(EL3RST)
		[EL3RST] = "Level 3 reset",
	#endif

	#if defined(ELNRNG)
		[ELNRNG] = "Link number out of range",
	#endif

	#if defined(EUNATCH)
		[EUNATCH] = "Protocol driver not attached",
	#endif

	#if defined(ENOCSI)
		[ENOCSI] = "No CSI structure available",
	#endif

	#if defined(EL2HLT)
		[EL2HLT] = "Level 2 halted",
	#endif

	#if defined(EBADE)
		[EBADE] = "Invalid exchange",
	#endif

	#if defined(EBADR)
		[EBADR] = "Invalid request descriptor",
	#endif

	#if defined(EXFULL)
		[EXFULL] = "Exchange full",
	#endif

	#if defined(ENOANO)
		[ENOANO] = "No anode",
	#endif

	#if defined(EBADRQC)
		[EBADRQC] = "Invalid request code",
	#endif

	#if defined(EBADSLT)
		[EBADSLT] = "Invalid slot",
	#endif

	#if defined(EBFONT)
		[EBFONT] = "Bad font file format",
	#endif

	#if defined(ENOSTR)
		[ENOSTR] = "Device not a stream",
	#endif

	#if defined(ENODATA)
		[ENODATA] = "No data available",
	#endif

	#if defined(ETIME)
		[ETIME] = "Timer expired",
	#endif

	#if defined(ENOSR)
		[ENOSR] = "Out of streams resources",
	#endif

	#if defined(ENONET)
		[ENONET] = "Machine is not on the network",
	#endif

	#if defined(ENOPKG)
		[ENOPKG] = "Package not installed",
	#endif

	#if defined(EREMOTE)
		[EREMOTE] = "Object is remote",
	#endif

	#if defined(ENOLINK)
		[ENOLINK] = "Link has been severed",
	#endif

	#if defined(EADV)
		[EADV] = "Advertise error",
	#endif

	#if defined(ESRMNT)
		[ESRMNT] = "Srmount error",
	#endif

	#if defined(ECOMM)
		[ECOMM] = "Communication error on send",
	#endif

	#if defined(EPROTO)
		[EPROTO] = "Protocol error",
	#endif

	#if defined(EMULTIHOP)
		[EMULTIHOP] = "Multihop attempted",
	#endif

	#if defined(EDOTDOT)
		[EDOTDOT] = "RFS specific error",
	#endif

	#if defined(EBADMSG)
		[EBADMSG] = "Not a data message",
	#endif

	#if defined(EOVERFLOW)
		[EOVERFLOW] = "Value too large for defined data type",
	#endif

	#if defined(ENOTUNIQ)
		[ENOTUNIQ] = "Name not unique on network",
	#endif

	#if defined(EBADFD)
		[EBADFD] = "File descriptor in bad state",
	#endif

	#if defined(EREMCHG)
		[EREMCHG] = "Remote address changed",
	#endif

	#if defined(ELIBACC)
		[ELIBACC] = "Can not access a needed shared library",
	#endif

	#if defined(ELIBBAD)
		[ELIBBAD] = "Accessing a corrupted shared library",
	#endif

	#if defined(ELIBSCN)
		[ELIBSCN] = ".lib section in a.out corrupted",
	#endif

	#if defined(ELIBMAX)
		[ELIBMAX] = "Attempting to link in too many shared libraries",
	#endif

	#if defined(ELIBEXEC)
		[ELIBEXEC] = "Cannot exec a shared library directly",
	#endif

	#if defined(EILSEQ)
		[EILSEQ] = "Illegal byte sequence",
	#endif

	#if defined(ERESTART)
		[ERESTART] = "Interrupted system call should be restarted",
	#endif

	#if defined(ESTRPIPE)
		[ESTRPIPE] = "Streams pipe error",
	#endif

	#if defined(EUSERS)
		[EUSERS] = "Too many users",
	#endif

	#if defined(ENOTSOCK)
		[ENOTSOCK] = "Socket operation on non-socket",
	#endif

	#if defined(EDESTADDRREQ)
		[EDESTADDRREQ] = "Destination address required",
	#endif

	#if defined(EMSGSIZE)
		[EMSGSIZE] = "Message too long",
	#endif

	#if defined(EPROTOTYPE)
		[EPROTOTYPE] = "Protocol wrong type for socket",
	#endif

	#if defined(ENOPROTOOPT)
		[ENOPROTOOPT] = "Protocol not available",
	#endif

	#if defined(EPROTONOSUPPORT)
		[EPROTONOSUPPORT] = "Protocol not supported",
	#endif

	#if defined(ESOCKTNOSUPPORT)
		[ESOCKTNOSUPPORT] = "Socket type not supported",
	#endif

	#if defined(EOPNOTSUPP)
		[EOPNOTSUPP] = "Operation not supported on transport endpoint",
	#endif

	#if defined(EPFNOSUPPORT)
		[EPFNOSUPPORT] = "Protocol family not supported",
	#endif

	#if defined(EAFNOSUPPORT)
		[EAFNOSUPPORT] = "Address family not supported by protocol",
	#endif

	#if defined(EADDRINUSE)
		[EADDRINUSE] = "Address already in use",
	#endif

	#if defined(EADDRNOTAVAIL)
		[EADDRNOTAVAIL] = "Cannot assign requested address",
	#endif

	#if defined(ENETDOWN)
		[ENETDOWN] = "Network is down",
	#endif

	#if defined(ENETUNREACH)
		[ENETUNREACH] = "Network is unreachable",
	#endif

	#if defined(ENETRESET)
		[ENETRESET] = "Network dropped connection because of reset",
	#endif

	#if defined(ECONNABORTED)
		[ECONNABORTED] = "Software caused connection abort",
	#endif

	#if defined(ECONNRESET)
		[ECONNRESET] = "Connection reset by peer",
	#endif

	#if defined(ENOBUFS)
		[ENOBUFS] = "No buffer space available",
	#endif

	#if defined(EISCONN)
		[EISCONN] = "Transport endpoint is already connected",
	#endif

	#if defined(ENOTCONN)
		[ENOTCONN] = "Transport endpoint is not connected",
	#endif

	#if defined(ESHUTDOWN)
		[ESHUTDOWN] = "Cannot send after transport endpoint shutdown",
	#endif

	#if defined(ETOOMANYREFS)
		[ETOOMANYREFS] = "Too many references: cannot splice",
	#endif

	#if defined(ETIMEDOUT)
		[ETIMEDOUT] = "Connection timed out",
	#endif

	#if defined(ECONNREFUSED)
		[ECONNREFUSED] = "Connection refused",
	#endif

	#if defined(EHOSTDOWN)
		[EHOSTDOWN] = "Host is down",
	#endif

	#if defined(EHOSTUNREACH)
		[EHOSTUNREACH] = "No route to host",
	#endif

	#if defined(EALREADY)
		[EALREADY] = "Operation already in progress",
	#endif

	#if defined(EINPROGRESS)
		[EINPROGRESS] = "Operation now in progress",
	#endif

	#if defined(ESTALE)
		[ESTALE] = "Stale file handle",
	#endif

	#if defined(EUCLEAN)
		[EUCLEAN] = "Structure needs cleaning",
	#endif

	#if defined(ENOTNAM)
		[ENOTNAM] = "Not a XENIX named type file",
	#endif

	#if defined(ENAVAIL)
		[ENAVAIL] = "No XENIX semaphores available",
	#endif

	#if defined(EISNAM)
		[EISNAM] = "Is a named type file",
	#endif

	#if defined(EREMOTEIO)
		[EREMOTEIO] = "Remote I/O error",
	#endif

	#if defined(EDQUOT)
		[EDQUOT] = "Quota exceeded",
	#endif

	#if defined(ENOMEDIUM)
		[ENOMEDIUM] = "No medium found",
	#endif

	#if defined(EMEDIUMTYPE)
		[EMEDIUMTYPE] = "Wrong medium type",
	#endif

	#if defined(ECANCELED)
		[ECANCELED] = "Operation Canceled",
	#endif

	#if defined(ENOKEY)
		[ENOKEY] = "Required key not available",
	#endif

	#if defined(EKEYEXPIRED)
		[EKEYEXPIRED] = "Key has expired",
	#endif

	#if defined(EKEYREVOKED)
		[EKEYREVOKED] = "Key has been revoked",
	#endif

	#if defined(EKEYREJECTED)
		[EKEYREJECTED] = "Key was rejected by service",
	#endif

	#if defined(EOWNERDEAD)
		[EOWNERDEAD] = "Owner died",
	#endif

	#if defined(ENOTRECOVERABLE)
		[ENOTRECOVERABLE] = "State not recoverable",
	#endif

	#if defined(ERFKILL)
		[ERFKILL] = "Operation not possible due to RF-kill",
	#endif

	#if defined(EHWPOISON)
		[EHWPOISON] = "Memory page has hardware error",
	#endif
};

//+=============================================================================================================+
//| Returns the human readable string that corresponds to the specified error number.                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * ErrNum is the error code to translate.                                                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return a readonly, NUL terminated string.                                                |
//+=============================================================================================================+
const char *BifrostStrError(int ErrNum) {
	if (ErrNum == 0) {
		return "Success";
	}

	const char *ErrStr = NULL;

	if (ErrNum >= 0 && (size_t)ErrNum < BIFROST_ARRAY_SIZE(BifrostErrorTable)) {
		ErrStr = BifrostErrorTable[(size_t)ErrNum];
	}

	return (ErrStr == NULL) ? "Unknown error number" : ErrStr;
}
