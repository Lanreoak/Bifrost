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
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
	#define TAIL "\r\n"
#else
	#define TAIL "\n"
#endif

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BifrostProc() tests.                                                                                  |\n"
		"+===============================================================================================================+\n"
	);

#if defined(_WIN32)
	//+=====================================================================================================+
	//| where.exe Does\Not\Exist.                                                                           |
	//+=====================================================================================================+
	{
		char *Argv[] = { "where.exe", "Does\\Not\\Exist", NULL };

		long long int Pid = 0;
		int Error = BifrostProcInit(Argv, NULL, NULL, NULL, NULL, NULL, &Pid);

		if (Error != -ENOENT) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected Result.                                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\tErrNum: '%03d', Description: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual Result.                                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tErrNum: '%03d', Description: '%s'\n", Argv[0], ENOENT, strerror(ENOENT), -Error, strerror(-Error)
			);
			abort();
		}

		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: '%s'\n", Argv[0]);
	}

	//+=====================================================================================================+
	//| where.exe Does\Not\Exist.                                                                           |
	//+=====================================================================================================+
	{
		char *Argv[] = { "C:\\windows\\system32\\where.exe", "Does\\Not\\Exist", NULL };

		long long int Pid = 0;

		int StdInp = -1;
		int StdErr = -1;
		int StdOut = -1;

		int Error = BifrostProcInit(Argv, NULL, NULL, &StdInp, &StdErr, &StdOut, &Pid);

		if (Error < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Child process failed to spawn.                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: '%d', Description: '%s'\n", Argv[0], -Error, strerror(-Error)
			);
			abort();
		}

		Error = BifrostProcWait(Pid);

		if (Error < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to wait for child process.                                                                     |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: '%d', Description: '%s'\n", Argv[0], -Error, strerror(-Error)
			);
			abort();
		}

		(void)close(StdInp);
		(void)close(StdErr);
		(void)close(StdOut);

		if (Error != 1) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected exit code.                                                                                   |\n"
				"\t+=======================================================================================================+\n"
				"\t%d\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual exit code.                                                                                     |\n"
				"\t+=======================================================================================================+\n"
				"\t%d\n", Argv[0], 1, Error
			);
			abort();
		}

		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: '%s'\n", Argv[0]);
	}

	//+=====================================================================================================+
	//| where.exe cmd.exe.                                                                                  |
	//+=====================================================================================================+
	BifrostTestBin(
		Heap,
		(char *[]) { "C:\\windows\\system32\\where.exe", "cmd.exe", NULL },
		NULL,
		NULL,
		"",
		"",
		"C:\\windows\\system32\\cmd.exe" TAIL,
		0
	);

	//+=====================================================================================================+
	//| where.exe Does\Not\Exist.                                                                           |
	//+=====================================================================================================+
	BifrostTestBin(
		Heap,
		(char *[]) { "C:\\windows\\system32\\where.exe", "Does\\Not\\Exist", NULL },
		NULL,
		NULL,
		"",
		"File not found" TAIL,
		"",
		1
	);

	//+=====================================================================================================+
	//| where.exe .                                                                                         |
	//+=====================================================================================================+
	BifrostTestBin(
		Heap,
		(char *[]) { "C:\\windows\\system32\\where.exe", "", NULL },
		NULL,
		NULL,
		"",
		"File not found" TAIL,
		"",
		1
	);

	//+=====================================================================================================+
	//| where.exe cmd.exe.                                                                                  |
	//+=====================================================================================================+
	BifrostTestBin(
		Heap,
		(char *[]) { "C:\\windows\\system32\\where.exe", "cmd.exe", NULL },
		(char *[]) { "PATH=C:\\windows\\system32", "HOME=C:\\user", NULL },
		NULL,
		"",
		"",
		"C:\\windows\\system32\\cmd.exe" TAIL,
		0
	);

	//+=====================================================================================================+
	//| where.exe cmd.exe.                                                                                  |
	//+=====================================================================================================+
	BifrostTestBin(
		Heap,
		(char *[]) { "C:\\windows\\system32\\where.exe", "cmd.exe", NULL },
		(char *[]) { "PATH=", NULL },
		NULL,
		"",
		"File not found" TAIL,
		"",
		1
	);

	//+=====================================================================================================+
	//| where.exe cmd.exe.                                                                                  |
	//+=====================================================================================================+
	BifrostTestBin(
		Heap,
		(char *[]) { "C:\\windows\\system32\\where.exe", "cmd.exe", NULL },
		(char *[]) { "PATH=", NULL },
		"C:\\windows\\system32",
		"",
		"",
		"C:\\windows\\system32\\cmd.exe" TAIL,
		0
	);

//+=============================================================================================================+
//| #if !defined(_WIN32).                                                                                       |
//+=============================================================================================================+
#else

	//+=====================================================================================================+
	//| rm -i /bin/rm.                                                                                      |
	//+=====================================================================================================+
	{
		char *Argv[] = { "/bin/rm", "-i", "/bin/rm", NULL };

		long long int Pid = 0;

		int StdInp = -1;
		int StdErr = -1;
		int StdOut = -1;

		int Error = BifrostProcInit(Argv, NULL, NULL, &StdInp, &StdErr, &StdOut, &Pid);

		if (Error < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Child process failed to spawn.                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: '%d', Description: '%s'\n", Argv[0], -Error, strerror(-Error)
			);
			abort();
		}

		Error = BifrostProcWait(Pid);

		if (Error < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Failed to wait for child process.                                                                     |\n"
				"\t+=======================================================================================================+\n"
				"\tError code: '%d', Description: '%s'\n", Argv[0], -Error, strerror(-Error)
			);
			abort();
		}

		(void)close(StdInp);
		(void)close(StdErr);
		(void)close(StdOut);

		if (Error != 1) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
				"[-] TEST FAILED: '%s'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected exit code.                                                                                   |\n"
				"\t+=======================================================================================================+\n"
				"\t%d\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual exit code.                                                                                     |\n"
				"\t+=======================================================================================================+\n"
				"\t%d\n", Argv[0], 1, Error
			);
			abort();
		}

		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: '%s'\n", Argv[0]);
	}

	//+=====================================================================================================+
	//| ls /bin/cat.                                                                                        |
	//+=====================================================================================================+
	BifrostTestBin(
		Heap,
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
		Heap,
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
		Heap,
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
		Heap,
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
		Heap,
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
		Heap,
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
		Heap,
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
		Heap,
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
		Heap,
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
		Heap,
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
		Heap,
		(char *[]) { "/bin/ls", "rm", NULL },
		(char *[]) { NULL },
		"/bin",
		"",
		"",
		"rm" TAIL,
		0
	);

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return RunTest__(&Heap), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}
