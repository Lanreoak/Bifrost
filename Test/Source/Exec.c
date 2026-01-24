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

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostExec() tests.                                                                                  |\n"
		"+===============================================================================================================+\n"
	);

	struct BifrostProcess Process = {
		.StdOut = &(struct BifrostString) { 0 },
		.StdErr = &(struct BifrostString) { 0 },
		.RetVal = -1,
	};

	#if defined(_WIN32)
		//+=============================================================================================+
		//| where cmd.exe.                                                                              |
		//+=============================================================================================+
		(void)BifrostExecTest(&Process, "where cmd.exe", NULL, "C:\\windows\\system32\\cmd.exe\r\n", "", 0);

		//+=============================================================================================+
		//| where does\not\exist.                                                                       |
		//+=============================================================================================+
		(void)BifrostExecTest(&Process, "where does\\not\\exist", NULL, "", "File not found\r\n", 1);

	#else
		//+=============================================================================================+
		//| ls Test/Source/Exec.c.                                                                      |
		//+=============================================================================================+
		(void)BifrostExecTest(&Process, "/bin/ls Test/Source/Exec.c", NULL, "Test/Source/Exec.c\n", "", 0);

		//+=============================================================================================+
		//| rm -i /bin/rm.                                                                              |
		//+=============================================================================================+
		(void)BifrostExecTest(
			&Process,
			"/bin/rm -i /bin/rm",
			"n",
			"",
			"/bin/rm: remove write-protected regular file '/bin/rm'? ",
			0
		);

		//+=============================================================================================+
		//| rm /does/not/exist.                                                                         |
		//+=============================================================================================+
		(void)BifrostExecTest(
			&Process,
			"/bin/rm /does/not/exist",
			NULL,
			"",
			"/bin/rm: cannot remove '/does/not/exist': No such file or directory\n",
			1
		);

		//+=============================================================================================+
		//| rm -i\xFF.                                                                                  |
		//+=============================================================================================+
		(void)BifrostExecTest(
			&Process,
			"rm -i\xFF",
			"n",
			"",
			"rm: invalid option -- '\xFF'\n" "Try 'rm --help' for more information.\n",
			1
		);

		//+=============================================================================================+
		//| cat /root/.bashrc.                                                                          |
		//+=============================================================================================+
		(void)BifrostExecTest(
			&Process,
			"/bin/cat /root/.bashrc",
			NULL,
			"",
			"/bin/cat: /root/.bashrc: Permission denied\n",
			1
		);
	#endif

	BifrostFree((void **)&Process.StdErr->StrPtr, Process.StdErr->StrCap, sizeof(char), BIFROST_MEM_ZERO_RANGE | BIFROST_MEM_NULL_AFTER);
	BifrostFree((void **)&Process.StdOut->StrPtr, Process.StdOut->StrCap, sizeof(char), BIFROST_MEM_ZERO_RANGE | BIFROST_MEM_NULL_AFTER);

	return EXIT_SUCCESS;
}
