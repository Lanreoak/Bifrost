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

#ifndef BIFROST_H
#define BIFROST_H 1

//+-------------------------------------------------------------------------------------------------------------+
//| libbifrost version information.                                                                             |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_VERSION "1.0.0"
#define BIFROST_VERSION_MAJOR 1
#define BIFROST_VERSION_MINOR 0
#define BIFROST_VERSION_PATCH 0

//+-------------------------------------------------------------------------------------------------------------+
//| Initial buffer size to default to if file size estimation fails.                                            |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_IO_DEFAULT_SIZE 4096

//+-------------------------------------------------------------------------------------------------------------+
//| bifrost_(f)readall() flag to estimate file size before performing initial memory allocation.                |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_IO_SIZEHINT 0x100

//+-------------------------------------------------------------------------------------------------------------+
//| bifrost_freadall() / bifrost_fwriteall() flag to disable stream buffering before reading / writing.         |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_IO_NOBUFFER 0x200

//+-------------------------------------------------------------------------------------------------------------+
//| (Re)allocates more memory for the specified buffer, using the specified capacity, newcap_.                  |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * buffer_ is a pointer to the user provided buffer to (re)allocate / expand.                                |
//| * bufcap_ is the total amount of memory currently allocated to the specified buffer_.                       |
//| * newcap_ is the amount of memory to expand the specified buffer_ to.                                       |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * buffer_ must be a valid pointer.                                                                          |
//| * bufcap_ must be < newcap_.                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| On detected errors, errno is set to indicate the detected error and should be checked accordingly.          |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_EXPAND_BUFFER(buffer_, bufcap_, newcap_) do {							\
	if (newcap_ <= bufcap_) {										\
		errno = EINVAL;											\
	}													\
	else if ((newcap_ * sizeof(*buffer_)) <= bufcap_) {							\
		errno = EOVERFLOW;										\
	}													\
	else {													\
		void *tmpbuf_ = realloc(buffer_, newcap_ * sizeof(*buffer_));					\
														\
		if (tmpbuf_ != NULL) {										\
			buffer_ = tmpbuf_;									\
			bufcap_ = newcap_;									\
		}												\
	}													\
} while (0)

//+-------------------------------------------------------------------------------------------------------------+
//| Structure for creating and managing writable, growable C strings.                                           |
//+-------------------------------------------------------------------------------------------------------------+
struct bifrost_string {
	//+-----------------------------------------------------------------------------------------------------+
	//| The string pointer.                                                                                 |
	//+-----------------------------------------------------------------------------------------------------+
	char *strbuf;

	//+-----------------------------------------------------------------------------------------------------+
	//| The total number of bytes stored in the string.                                                     |
	//+-----------------------------------------------------------------------------------------------------+
	size_t strlen;

	//+-----------------------------------------------------------------------------------------------------+
	//| The total amount of memory allocated for the string.                                                |
	//+-----------------------------------------------------------------------------------------------------+
	size_t strcap;
};

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided command as a child process, waits for it to finish and collects the results of its    |
//| standard output stream, standard error stream and exitcode.                                                 |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION:                                                                                              |
//| Refer to src/runcommand.c for complete documentation.                                                       |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_runcommand(struct bifrost_string *outstr, struct bifrost_string *errstr, int *exitcode, const char *command, const char *input);

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided command as a child process, waits for it to finish then captures and compares the     |
//| contents of its standard streams and exit code with the provided values.                                    |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION:                                                                                              |
//| Refer to src/runtest.c for complete documentation.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_runtest(struct bifrost_string *outstr, struct bifrost_string *errstr, int *exitcode, const char *command, const char *input, const char *output, const char *error, int retval);

//+-------------------------------------------------------------------------------------------------------------+
//| Reads the contents of an open file descriptor into the provided buffer until an EOF is detected or until    |
//| an error that is not EINTR is detected, updating the number of bytes read, and allocating more memory       |
//| for the buffer as needed.                                                                                   |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION:                                                                                              |
//| Refer to src/readall.c for complete documentation.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_readall(char **buffer, size_t *buflen, size_t *bufcap, int fileno, int flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected.                                                                              |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION:                                                                                              |
//| Refer to src/writeall.c for complete documentation.                                                         |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_writeall(const char *buffer, size_t buflen, int fileno);

//+-------------------------------------------------------------------------------------------------------------+
//| Reads the contents of an open file / stream into the provided buffer until an EOF is detected or until      |
//| an error that is not EINTR is detected, updating the number of bytes read, and allocating more memory       |
//| for the buffer as needed.                                                                                   |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION:                                                                                              |
//| Refer to src/freadall.c for complete documentation.                                                         |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_freadall(char **buffer, size_t *buflen, size_t *bufcap, FILE *fileptr, int flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected.                                                                              |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION:                                                                                              |
//| Refer to src/fwriteall.c for complete documentation.                                                        |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_fwriteall(const char *buffer, size_t buflen, FILE *fileptr, int flag);

//+-------------------------------------------------------------------------------------------------------------+
//| BIFROST_H.                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
#endif
