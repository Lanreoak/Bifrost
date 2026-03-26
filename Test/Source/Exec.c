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

//+=============================================================================================================+
//| Include Exec directly, so BifrostParseCommand__ can be tested here.                                         |
//+=============================================================================================================+
#include "../../Source/Exec.c"

#include <Bifrost.h>
#include <stdlib.h>

#if !defined(_WIN32)

static void BifrostTestParseCommand__(struct BifrostArray *Array, struct BifrostString *String, const char *Command, char *Argv[], size_t Argc, int ExpRet) {
	int RetVal = BifrostParseCommand__(Array, String, Command);

	if (ExpRet != RetVal) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: '%s'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			Command, -ExpRet, strerror(-ExpRet), -RetVal, strerror(-RetVal)
		);
		abort();
	}

	if (Array->Len != Argc) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: '%s'\n"
			"+===============================================================================================================+\n"
			"| Expected Argc.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Actual Argc.                                                                                                  |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu'\n\n", Command, Argc, Array->Len
		);
		abort();
	}

	for (size_t Index = 0; Index < Array->Len; Index += 1) {
		if (strcmp(Array->Ptr[Index], Argv[Index]) != 0) {
			(void)fprintf(
				stderr,
				"\n[-] TEST FAILED: '%s'\n"
				"+===============================================================================================================+\n"
				"| Expected Arg.                                                                                                 |\n"
				"+===============================================================================================================+\n"
				"StrLen: '%zu', StrPtr: '%s'\n"
				"+===============================================================================================================+\n"
				"| Actual Arg.                                                                                                   |\n"
				"+===============================================================================================================+\n"
				"StrLen: '%zu', StrPtr: '%s'\n\n",
				Command, strlen(Argv[Index]), Argv[Index], strlen(Array->Ptr[Index]), Array->Ptr[Index]
			);
			abort();
		}
	}

	(void)fprintf(stderr, "[+] TEST PASSED: Parsed '%s'\n", Command);
}

//+=============================================================================================================+
//| _WIN32.                                                                                                     |
//+=============================================================================================================+
#endif

int main(void) {
	#if !defined(_WIN32)
		(void)fprintf(
			stderr,
			"\n"
			"+===============================================================================================================+\n"
			"| Running BifrostParseCommand__() tests.                                                                        |\n"
			"+===============================================================================================================+\n"
		);

		struct TestArgs { const char *Command; char **Argv; size_t Argc; int ExpRet; } Args[] = {
			{
				.Command = "ls -l",
				.Argv = (char *[]) { "ls", "-l" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "       ls -l",
				.Argv = (char *[]) { "ls", "-l" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l        ",
				.Argv = (char *[]) { "ls", "-l" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "       ls -l        ",
				.Argv = (char *[]) { "ls", "-l" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "ls  -l",
				.Argv = (char *[]) { "ls", "-l" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l ''",
				.Argv = (char *[]) { "ls", "-l", "" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l \"\"",
				.Argv = (char *[]) { "ls", "-l", "" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l ' '",
				.Argv = (char *[]) { "ls", "-l", " " },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l \" \"",
				.Argv = (char *[]) { "ls", "-l", " " },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l '\"\"'",
				.Argv = (char *[]) { "ls", "-l", "\"\"" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l \"\"\"\"",
				.Argv = (char *[]) { "ls", "-l", "\"\"" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l '- '",
				.Argv = (char *[]) { "ls", "-l", "- " },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l -' '",
				.Argv = (char *[]) { "ls", "-l", "- " },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l \"a file\"",
				.Argv = (char *[]) { "ls", "-l", "a file" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "a 'b c' d 'e f g'",
				.Argv = (char *[]) { "a", "b c", "d", "e f g" },
				.Argc = 4,
				.ExpRet = 0,
			},
			{
				.Command = "1 2 '3 4'",
				.Argv = (char *[]) { "1", "2", "3 4" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l '        '",
				.Argv = (char *[]) { "ls", "-l", "        " },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l \"",
				.Argv = (char *[]) { "ls", "-l", "\"" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l '",
				.Argv = (char *[]) { "ls", "-l", "'" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l \" ",
				.Argv = (char *[]) { "ls", "-l", "\"" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l ' ",
				.Argv = (char *[]) { "ls", "-l", "'" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l s ",
				.Argv = (char *[]) { "ls", "-l", "s" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l s ' \"",
				.Argv = (char *[]) { "ls", "-l", "s", "'", "\"" },
				.Argc = 5,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l s '\"",
				.Argv = (char *[]) { "ls", "-l", "s", "'\"" },
				.Argc = 4,
				.ExpRet = 0,
			},
			{
				.Command = "ls -$'\xFF'",
				.Argv = (char *[]) { "ls", "-$\xFF" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "   git    commit   -m   \"msg\"  ",
				.Argv = (char *[]) { "git", "commit", "-m", "msg" },
				.Argc = 4,
				.ExpRet = 0,
			},
			{
				.Command = "printf '%s\\n' \"line1\"",
				.Argv = (char *[]) { "printf", "%s\\n", "line1" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "bash -c \"echo 'inner'\"",
				.Argv = (char *[]) { "bash", "-c", "echo 'inner'" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "",
				.Argv = (char *[]) { NULL },
				.Argc = 0,
				.ExpRet = -ENOENT,
			},
			{
				.Command = " ",
				.Argv = (char *[]) { NULL },
				.Argc = 0,
				.ExpRet = -ENOENT,
			},
			{
				.Command = "          ",
				.Argv = (char *[]) { NULL },
				.Argc = 0,
				.ExpRet = -ENOENT,
			},
			{
				.Command = "\"          \"",
				.Argv = (char *[]) { "          " },
				.Argc = 1,
				.ExpRet = 0,
			},
			{
				.Command = "` echo `date +%Y-%m-%d` `",
				.Argv = (char *[]) { "`", "echo", "`date", "+%Y-%m-%d`", "`" },
				.Argc = 5,
				.ExpRet = 0,
			},
			{
				.Command = "grep foo | wc -l",
				.Argv = (char *[]) { "grep", "foo", "|", "wc", "-l" },
				.Argc = 5,
				.ExpRet = 0,
			},
			{
				.Command = "cat < input.txt > output.txt",
				.Argv = (char *[]) { "cat", "<", "input.txt", ">", "output.txt" },
				.Argc = 5,
				.ExpRet = 0,
			},
			{
				.Command = "cat < input.txt > output.txt\"",
				.Argv = (char *[]) { "cat", "<", "input.txt", ">", "output.txt\"" },
				.Argc = 5,
				.ExpRet = 0,
			},
			{
				.Command = "cat \"< input.txt\" >\" output.txt",
				.Argv = (char *[]) { "cat", "< input.txt", ">\"", "output.txt" },
				.Argc = 4,
				.ExpRet = 0,
			},
			{
				.Command = "printf \"✓\\n\"",
				.Argv = (char *[]) { "printf", "✓\\n" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "ls -l # list files",
				.Argv = (char *[]) { "ls", "-l", "#", "list", "files" },
				.Argc = 5,
				.ExpRet = 0,
			},
			{
				.Command = "cmd  arg1  arg2",
				.Argv = (char *[]) { "cmd", "arg1", "arg2" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "mkcp --preserve=\" all\"",
				.Argv = (char *[]) { "mkcp", "--preserve= all" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "mkcp --preserve=\" all \"",
				.Argv = (char *[]) { "mkcp", "--preserve= all " },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "echo \"Hello World\"",
				.Argv = (char *[]) { "echo", "Hello World" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "echo \"HelloWorld\"",
				.Argv = (char *[]) { "echo", "HelloWorld" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "echo \" Hello World\"",
				.Argv = (char *[]) { "echo", " Hello World" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "echo \" Hello World \"",
				.Argv = (char *[]) { "echo", " Hello World " },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "git commit --message=\"Fix bug\"",
				.Argv = (char *[]) { "git", "commit", "--message=Fix bug" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "cmd \"a \"b 'c\" d\"",
				.Argv = (char *[]) { "cmd", "a \"b 'c\" d" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "cmd 'a 'b \"c' d'",
				.Argv = (char *[]) { "cmd", "a 'b \"c' d" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "cmd \"escaped \\\"inner\\\" quote\"",
				.Argv = (char *[]) { "cmd", "escaped \\\"inner\\\" quote" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "cmd \"escaped \\\"inner\\\" \"quote\"",
				.Argv = (char *[]) { "cmd", "escaped \\\"inner\\\" \"quote" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "cmd 'escaped \\'inner\\' quote'",
				.Argv = (char *[]) { "cmd", "escaped \\'inner\\' quote" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "printf 'line1\\rline2'",
				.Argv = (char *[]) { "printf", "line1\\rline2" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "printf \"line1\\nline2\"",
				.Argv = (char *[]) { "printf", "line1\\nline2" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "printf \"line1\nline2\"",
				.Argv = (char *[]) { "printf", "line1\nline2" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "cmd 'empty '' inside'",
				.Argv = (char *[]) { "cmd", "empty '' inside" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "cmd \"empty \"\" inside\"",
				.Argv = (char *[]) { "cmd", "empty \"\" inside" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "cmd \"outer 'inner' text\"",
				.Argv = (char *[]) { "cmd", "outer 'inner' text" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "cmd 'outer \"inner\" text'",
				.Argv = (char *[]) { "cmd", "outer \"inner\" text" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "cmd \"mix \"double\" and 'single' quotes\"",
				.Argv = (char *[]) { "cmd", "mix \"double\" and 'single' quotes" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "cmd 'mix 'single' and \"double\" quotes'",
				.Argv = (char *[]) { "cmd", "mix 'single' and \"double\" quotes" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "ssh user@host \"bash -c 'echo \"done\"'\"",
				.Argv = (char *[]) { "ssh", "user@host" ,"bash -c 'echo \"done\"'" },
				.Argc = 3,
				.ExpRet = 0,
			},
			{
				.Command = "exec \"a \"b 'c \"d\" e' f\"",
				.Argv = (char *[]) { "exec", "a \"b 'c \"d\" e' f" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "run \"first \"second 'third\\\"fourth' fifth\" sixth\"",
				.Argv = (char *[]) { "run", "first \"second 'third\\\"fourth' fifth\" sixth" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "run \"nested \"double 'single \"inner\"' end\"\"",
				.Argv = (char *[]) { "run", "nested \"double 'single \"inner\"' end\"" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "run 'nested 'single \"double 'inner'\" end''",
				.Argv = (char *[]) { "run", "nested 'single \"double 'inner'\" end'" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "run 'trailing\\'",
				.Argv = (char *[]) { "run", "trailing\\" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "run \"trailing\\\\\"",
				.Argv = (char *[]) { "run", "trailing\\\\" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "#!/bin/sh 'a\\nb\\rc\\td\\ue'",
				.Argv = (char *[]) { "#!/bin/sh", "a\\nb\\rc\\td\\ue" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "run \"a\\nb\\rc\\td\\ue\"",
				.Argv = (char *[]) { "run", "a\\nb\\rc\\td\\ue" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "run 'a\\nb\\rc\\td\\ue'",
				.Argv = (char *[]) { "run", "a\\nb\\rc\\td\\ue" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "run \"multiple\" quotes 'inside' \\mixed\\",
				.Argv = (char *[]) { "run", "multiple", "quotes", "inside", "\\mixed\\" },
				.Argc = 5,
				.ExpRet = 0,
			},
			{
				.Command = "run \"multiple \"quotes\" 'inside' \\\"mixed\\\"\"",
				.Argv = (char *[]) { "run", "multiple \"quotes\" 'inside' \\\"mixed\\\"" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "run 'multiple 'quotes' \"inside\" \\'mixed\\''",
				.Argv = (char *[]) { "run", "multiple 'quotes' \"inside\" \\'mixed\\'" },
				.Argc = 2,
				.ExpRet = 0,
			},
			{
				.Command = "run 'trai\tling\\'",
				.Argv = (char *[]) { "run", "trai\tling\\" },
				.Argc = 2,
				.ExpRet = 0,
			},
		};

		struct BifrostArray Array = { 0 };
		struct BifrostString String = { 0 };

		for (size_t Index = 0; Index < BIFROST_ARRLEN(Args); Index += 1) {
			Array.Len = 0;
			BifrostTestParseCommand__(&Array, &String, Args[Index].Command, Args[Index].Argv, Args[Index].Argc, Args[Index].ExpRet);

			if (Array.Len > 0) {
				BifrostFree(String.Ptr, String.Cap, sizeof(*String.Ptr), BIFROST_MEM_ERASE);
				BifrostFree(Array.Ptr, Array.Cap, sizeof(*Array.Ptr), 0);
			}
		}
	#endif

	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostExec() tests.                                                                                  |\n"
		"+===============================================================================================================+\n"
	);

	struct BifrostProcess Process = { 0 };

	//+=====================================================================================================+
	//| ls.                                                                                                 |
	//+=====================================================================================================+
	{
		int Error = BifrostExec(&Process, "ls", 0);

		if (Error != -ENOENT) {
			(void)fprintf(stderr, "Fatal error in File '%s', Line '%d'. Expected: '%d', Got: '%d'\n", __FILE__, __LINE__, ENOENT, -Error);
			abort();
		}

		(void)fprintf(stderr, "[+] TEST PASSED: 'ls'\n");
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
		{
			Process.StdErr.Len = 0;
			Process.StdOut.Len = 0;

			int Error = BifrostExec(&Process, "/bin/rm -i /bin/rm", BIFROST_EXEC_NOSTDINP | BIFROST_EXEC_NOSTDERR | BIFROST_EXEC_NOSTDOUT);

			if (Error != 0) {
				(void)fprintf(stderr, "Fatal error in File '%s', Line '%d'\n", __FILE__, __LINE__);
				abort();
			}

			if (Process.RetVal != 0) {
				(void)fprintf(stderr, "Fatal error in File '%s', Line '%d'\n", __FILE__, __LINE__);
				abort();
			}

			if (Process.StdErr.Len != 0 || Process.StdOut.Len != 0) {
				(void)fprintf(stderr, "Fatal error in File '%s', Line '%d'\n", __FILE__, __LINE__);
				abort();
			}

			(void)fprintf(stderr, "[+] TEST PASSED: '/bin/rm -i /bin/rm'\n");
		};

		//+=============================================================================================+
		//| rm -i /bin/rm.                                                                              |
		//+=============================================================================================+
		{
			Process.StdErr.Len = 0;
			Process.StdOut.Len = 0;

			int Error = BifrostExec(&Process, "/bin/rm -i /bin/rm", BIFROST_EXEC_NOSTDINP | BIFROST_EXEC_NOSTDOUT);

			if (Error != 0) {
				(void)fprintf(stderr, "Fatal error in File '%s', Line '%d'\n", __FILE__, __LINE__);
				abort();
			}

			if (Process.RetVal != 0) {
				(void)fprintf(stderr, "Fatal error in File '%s', Line '%d'\n", __FILE__, __LINE__);
				abort();
			}

			if (strcmp(Process.StdErr.Ptr, "/bin/rm: remove write-protected regular file '/bin/rm'? ") != 0) {
				(void)fprintf(stderr, "Fatal error in File '%s', Line '%d'\n", __FILE__, __LINE__);
				abort();
			}

			if (Process.StdOut.Len != 0) {
				(void)fprintf(stderr, "Fatal error in File '%s', Line '%d'\n", __FILE__, __LINE__);
				abort();
			}

			(void)fprintf(stderr, "[+] TEST PASSED: '/bin/rm -i /bin/rm'\n");
		};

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
		//| rm -i /bin/rm.                                                                              |
		//+=============================================================================================+
		(void)BifrostExecTest(
			&Process,
			"/bin/rm -i /bin/rm",
			NULL,
			"",
			"/bin/rm: remove write-protected regular file '/bin/rm'? ",
			0
		);

		//+=============================================================================================+
		//| rm -i /bin/rm.                                                                              |
		//+=============================================================================================+
		(void)BifrostExecTest(
			&Process,
			"/bin/rm -i /bin/rm",
			"y",
			"",
			"/bin/rm: remove write-protected regular file '/bin/rm'? /bin/rm: cannot remove '/bin/rm': Permission denied\n",
			1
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
		//| /bin/rm -i\xFF.                                                                             |
		//+=============================================================================================+
		(void)BifrostExecTest(
			&Process,
			"/bin/rm -i\xFF",
			"n",
			"",
			"/bin/rm: invalid option -- '\xFF'\n" "Try '/bin/rm --help' for more information.\n",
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

	BifrostFree(Process.StdErr.Ptr, Process.StdErr.Cap, sizeof(*Process.StdErr.Ptr), BIFROST_MEM_ERASE);
	BifrostFree(Process.StdOut.Ptr, Process.StdOut.Cap, sizeof(*Process.StdOut.Ptr), BIFROST_MEM_ERASE);

	return EXIT_SUCCESS;
}
