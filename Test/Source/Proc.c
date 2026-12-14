//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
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
//| `https://www.gnu.org/licenses'.                                                                             |
//+=============================================================================================================+

#if !defined (_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))
#define TAIL "\n"

struct BifrostHeap TestHeap[] = {
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
};

static void RunTest__(struct BifrostHeap Heap[static TEST_HEAP_MAX]) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running BifrostProc() tests.                                                                                  |\n"
		"+===============================================================================================================+\n"
	);

	//+=====================================================================================================+
	//| rm -i /bin/rm.                                                                                      |
	//+=====================================================================================================+
	{
		char *Argv[] = { "/bin/rm", "-i", "/bin/rm", NULL };

		struct BifrostStdio Stdinp = { .Flag = BIFROST_STDIO_ASPIPE };
		struct BifrostStdio Stderr = { .Flag = BIFROST_STDIO_ASPIPE };
		struct BifrostStdio Stdout = { .Flag = BIFROST_STDIO_ASPIPE };

		int Pid = BifrostProcInit(Argv, NULL, NULL, &Stdinp, &Stderr, &Stdout);

		if (Pid < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Child process failed to spawn.                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: `%d', Description: `%s'\n", Argv[0], -Pid, strerror(-Pid)
			);
			_exit(1);
		}

		int Error = BifrostWrite("n\n", 2, Stdinp.File, 0);

		if (Error < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: Failed to write into stdinp file\n"
				"\t+=======================================================================================================+\n"
				"\t| Result.                                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: `%d', Description: `%s'\n", -Error, strerror(-Error)
			);
			_exit(1);
		}

		{
			Heap[1].Len = 0;
			Error = BifrostRead(&Heap[1], 0, Stderr.File, BIFROST_IO_SIZEHINT);

			if (Error < 0) {
				(void)BifrostHeapWrite(
					&Heap[0],
					STDERR_FILENO,
					0,
					"[-] TEST FAILED: Failed to read from stderr file\n"
					"\t+=======================================================================================================+\n"
					"\t| Result.                                                                                               |\n"
					"\t+=======================================================================================================+\n"
					"\tError code: `%d', Description: `%s'\n", -Error, strerror(-Error)
				);
				_exit(1);
			}

			const char *ErrStr = "/bin/rm: remove write-protected regular file '/bin/rm'? ";

			if (strcmp(Heap[1].Ptr, ErrStr) != 0) {
				(void)BifrostHeapWrite(
					&Heap[0],
					STDERR_FILENO,
					0,
					"[-] TEST FAILED: `Stderr file content mismatch'\n"
					"\t+=======================================================================================================+\n"
					"\t| Expected result.                                                                                      |\n"
					"\t+=======================================================================================================+\n"
					"\t%s\n"
					"\t+=======================================================================================================+\n"
					"\t| Actual result.                                                                                        |\n"
					"\t+=======================================================================================================+\n"
					"\t%s\n", ErrStr, Heap[1].Ptr
				);
				_exit(1);
			}
		}

		Error = BifrostClose(BifrostProcWait(Pid), 3, Stdinp.File, Stderr.File, Stdout.File);

		if (Error < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to wait for child process.                                                                     |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: `%d', Description: `%s'\n", Argv[0], -Error, strerror(-Error)
			);
			_exit(1);
		}

		if (Error != 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected exit code.                                                                                   |\n"
				"\t+=======================================================================================================+\n"
				"\t0\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual exit code.                                                                                     |\n"
				"\t+=======================================================================================================+\n"
				"\t%d\n", Argv[0], Error
			);
			_exit(1);
		}

		(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: `%s'\n", Argv[0]);
	}

	//+=====================================================================================================+
	//| ls /bin/ls /root.                                                                                   |
	//+=====================================================================================================+
	{
		int DirFd = BifrostOpenat(&Heap[0], AT_FDCWD, "Test/Utils", O_RDONLY | O_DIRECTORY | O_NONBLOCK, 0);

		if (DirFd < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: Failed to open test directory\n"
				"\t+=======================================================================================================+\n"
				"\t| Result.                                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: `%d', Description: `%s'\n", -DirFd, strerror(-DirFd)
			);
			_exit(1);
		}

		const char *ErrPath = "Proc.stderr";
		const char *OutPath = "Proc.stdout";

		int ErrFd = BifrostOpenat(&Heap[0], DirFd, ErrPath, O_RDWR | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);

		if (ErrFd < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: Failed to open test file `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Result.                                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: `%d', Description: `%s'\n", ErrPath, -ErrFd, strerror(-ErrFd)
			);
			_exit(1);
		}

		int OutFd = BifrostOpenat(&Heap[0], DirFd, OutPath, O_RDWR | O_CREAT | O_TRUNC | O_NONBLOCK, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);

		if (OutFd < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: Failed to open test file `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Result.                                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: `%d', Description: `%s'\n", OutPath, -OutFd, strerror(-OutFd)
			);
			_exit(1);
		}

		char *Argv[] = { "/bin/ls", "/bin/ls", "/root", NULL };

		struct BifrostStdio Stdinp = { .File = -1,    .Flag = BIFROST_STDIO_PARENT };
		struct BifrostStdio Stderr = { .File = ErrFd, .Flag = BIFROST_STDIO_USERFD };
		struct BifrostStdio Stdout = { .File = OutFd, .Flag = BIFROST_STDIO_USERFD };

		int Error = BifrostProcInit(Argv, NULL, NULL, &Stdinp, &Stderr, &Stdout);

		if (Error < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `Child process failed to spawn'\n"
				"\t+=======================================================================================================+\n"
				"\t| Result.                                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: `%d', Description: `%s'\n", -Error, strerror(-Error)
			);
			_exit(1);
		}

		Error = BifrostProcWait(Error);

		if (Error != 2) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected exit code.                                                                                   |\n"
				"\t+=======================================================================================================+\n"
				"\t2\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual exit code.                                                                                     |\n"
				"\t+=======================================================================================================+\n"
				"\t%d\n", Argv[0], Error
			);
			_exit(1);
		}

		{
			if (lseek(Stderr.File, 0, SEEK_SET) < 0) {
				Error = -errno;
			}
			else {
				Heap[1].Len = 0;
				Error = BifrostRead(&Heap[1], 0, Stderr.File, BIFROST_IO_SIZEHINT);
			}

			if (Error < 0) {
				(void)BifrostHeapWrite(
					&Heap[0],
					STDERR_FILENO,
					0,
					"[-] TEST FAILED: Failed to read from stderr file\n"
					"\t+=======================================================================================================+\n"
					"\t| Result.                                                                                               |\n"
					"\t+=======================================================================================================+\n"
					"\tError code: `%d', Description: `%s'\n", -Error, strerror(-Error)
				);
				_exit(1);
			}

			const char *ErrStr = "/bin/ls: cannot open directory '/root': Permission denied\n";

			if (strcmp(Heap[1].Ptr, ErrStr) != 0) {
				(void)BifrostHeapWrite(
					&Heap[0],
					STDERR_FILENO,
					0,
					"[-] TEST FAILED: `Stderr file content mismatch'\n"
					"\t+=======================================================================================================+\n"
					"\t| Expected result.                                                                                      |\n"
					"\t+=======================================================================================================+\n"
					"\t%s\n"
					"\t+=======================================================================================================+\n"
					"\t| Actual result.                                                                                        |\n"
					"\t+=======================================================================================================+\n"
					"\t%s\n", ErrStr, Heap[1].Ptr
				);
				_exit(1);
			}
		}

		{
			if (lseek(Stdout.File, 0, SEEK_SET) < 0) {
				Error = -errno;
			}
			else {
				Heap[1].Len = 0;
				Error = BifrostRead(&Heap[1], 0, Stdout.File, BIFROST_IO_SIZEHINT);
			}

			if (Error < 0) {
				(void)BifrostHeapWrite(
					&Heap[0],
					STDERR_FILENO,
					0,
					"[-] TEST FAILED: Failed to read from stdout file\n"
					"\t+=======================================================================================================+\n"
					"\t| Result.                                                                                               |\n"
					"\t+=======================================================================================================+\n"
					"\tError code: `%d', Description: `%s'\n", -Error, strerror(-Error)
				);
				_exit(1);
			}

			const char *OutStr = "/bin/ls\n\n";

			if (strcmp(Heap[1].Ptr, OutStr) != 0) {
				(void)BifrostHeapWrite(
					&Heap[0],
					STDERR_FILENO,
					0,
					"[-] TEST FAILED: `Stdout file content mismatch'\n"
					"\t+=======================================================================================================+\n"
					"\t| Expected result.                                                                                      |\n"
					"\t+=======================================================================================================+\n"
					"\t%s\n"
					"\t+=======================================================================================================+\n"
					"\t| Actual result.                                                                                        |\n"
					"\t+=======================================================================================================+\n"
					"\t%s\n", OutStr, Heap[1].Ptr
				);
				_exit(1);
			}
		}

		(void)BifrostClose(0, 2, ErrFd, OutFd);

		if (unlinkat(DirFd, ErrPath, 0) < 0 || unlinkat(DirFd, OutPath, 0) < 0) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: Failed to delete test file\n"
				"\t+=======================================================================================================+\n"
				"\t| Result.                                                                                               |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: `%d', Description: `%s'\n", errno, strerror(errno)
			);
			_exit(1);
		}

		(void)BifrostClose(BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: `%s'\n", Argv[0]), 1, DirFd);
	}

	//+=====================================================================================================+
	//| ls /bin/cat.                                                                                        |
	//+=====================================================================================================+
	BifrostTestBin(
		&Heap[0],
		(char *[]) { "/bin/ls", "/bin/cat", NULL },
		(char *[]) { NULL },
		NULL,
		"",
		"",
		"/bin/cat\n",
		0
	);

	//+=====================================================================================================+
	//| rm -i /bin/rm.                                                                                      |
	//+=====================================================================================================+
	BifrostTestBin(
		&Heap[0],
		(char *[]) { "/bin/rm", "-i", "/bin/rm", NULL },
		NULL,
		NULL,
		"n" TAIL,
		"/bin/rm: remove write-protected regular file '/bin/rm'? ",
		"",
		0
	);

	//+=====================================================================================================+
	//| rm -i /bin/rm.                                                                                      |
	//+=====================================================================================================+
	BifrostTestBin(
		&Heap[0],
		(char *[]) { "/bin/rm", "-i", "/bin/rm", NULL },
		NULL,
		NULL,
		"" TAIL,
		"/bin/rm: remove write-protected regular file '/bin/rm'? ",
		"",
		0
	);

	//+=====================================================================================================+
	//| rm -i /bin/rm.                                                                                      |
	//+=====================================================================================================+
	BifrostTestBin(
		&Heap[0],
		(char *[]) { "/bin/rm", "-i", "/bin/rm", NULL },
		NULL,
		NULL,
		"y" TAIL,
		"/bin/rm: remove write-protected regular file '/bin/rm'? /bin/rm: cannot remove '/bin/rm': Permission denied\n",
		"",
		1
	);

	//+=====================================================================================================+
	//| rm /does/not/exist.                                                                                 |
	//+=====================================================================================================+
	BifrostTestBin(
		&Heap[0],
		(char *[]) { "/bin/rm", "/does/not/exist", NULL },
		NULL,
		NULL,
		"",
		"/bin/rm: cannot remove '/does/not/exist': No such file or directory\n",
		"",
		1
	);

	//+=====================================================================================================+
	//| /bin/rm -i\xFF.                                                                                     |
	//+=====================================================================================================+
	BifrostTestBin(
		&Heap[0],
		(char *[]) { "/bin/rm", "-i\xFF", NULL },
		(char *[]) { NULL },
		NULL,
		"n" TAIL,
		"/bin/rm: invalid option -- '\xFF'\n" "Try '/bin/rm --help' for more information.\n",
		"",
		1
	);

	//+=====================================================================================================+
	//| cat /root/.bashrc.                                                                                  |
	//+=====================================================================================================+
	BifrostTestBin(
		&Heap[0],
		(char *[]) { "/bin/cat", "/root/.bashrc", NULL },
		NULL,
		NULL,
		"",
		"/bin/cat: /root/.bashrc: Permission denied\n",
		"",
		1
	);

	//+=====================================================================================================+
	//| env.                                                                                                |
	//+=====================================================================================================+
	BifrostTestBin(
		&Heap[0],
		(char *[]) { "/bin/env", NULL },
		(char *[]) { NULL },
		NULL,
		"",
		"",
		"",
		0
	);

	//+=====================================================================================================+
	//| env.                                                                                                |
	//+=====================================================================================================+
	BifrostTestBin(
		&Heap[0],
		(char *[]) { "/bin/env", NULL },
		(char *[]) { "HOME=/home/user", "PATH=/bin:/usr/bin:/sbin", NULL },
		NULL,
		"",
		"",
		"HOME=/home/user" TAIL
		"PATH=/bin:/usr/bin:/sbin" TAIL,
		0
	);

	//+=====================================================================================================+
	//| ls Proc.c.                                                                                          |
	//+=====================================================================================================+
	BifrostTestBin(
		&Heap[0],
		(char *[]) { "/bin/ls", "Proc.c", NULL },
		(char *[]) { NULL },
		"Source",
		"",
		"",
		"Proc.c" TAIL,
		0
	);

	//+=====================================================================================================+
	//| ls Proc.c.                                                                                          |
	//+=====================================================================================================+
	BifrostTestBin(
		&Heap[0],
		(char *[]) { "/bin/ls", "rm", NULL },
		(char *[]) { NULL },
		"/bin",
		"",
		"",
		"rm" TAIL,
		0
	);
}

int main(void) {
	RunTest__(TestHeap);

	for (size_t Index = 0; Index < TEST_HEAP_MAX; Index += 1) {
		BifrostFree(TestHeap[Index].Ptr, TestHeap[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
