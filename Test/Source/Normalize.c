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
#include <stdlib.h>
#include <string.h>

struct TestArgs {
	const char *Inp;
	const char *Out;
	ssize_t Prefix;
};

static int TestNormalize__(struct BifrostHeap *Heap, struct TestArgs Args) {
	ssize_t Prefix = BifrostNormalize(Heap, Args.Inp);

	if (Prefix != Args.Prefix) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03zd', Description: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03zd', Description: '%s'\n", Args.Inp, -Args.Prefix, strerror(-Args.Prefix), -Prefix, strerror(-Prefix)
		);
		return -1;
	}

	if (Prefix >= 0 && (Heap->Len != strlen(Args.Out) || strcmp(Heap->Ptr, Args.Out) != 0)) {
		(void)fprintf(stderr,
			"[-] TEST FAILED: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: '%zu', Prefix: '%zd', Ptr: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: '%zu', Prefix: '%zd', Ptr: '%s'\n", Args.Inp, strlen(Args.Out), Args.Prefix, Args.Out, Heap->Len, Prefix, Heap->Ptr
		);
		return -1;
	}

	return BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: '%s'\n", Args.Inp);
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running BifrostNormalize() tests.                                                                             |\n"
		"+===============================================================================================================+\n"
	);

	#if defined(_WIN32)
		struct TestArgs TestArgs[] = {
			{
				.Inp = "",
				.Out = "",
				.Prefix = -EINVAL,
			},
			{
				.Inp = "    ",
				.Out = "    ",
				.Prefix = 0,
			},
			{
				.Inp = NULL,
				.Out = NULL,
				.Prefix = -EINVAL,
			},
			{
				.Inp = "\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
				.Out = "\\does\\not\\not\\...\\at\\all",
				.Prefix = 1,
			},
			{
				.Inp = "\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
				.Out = "\\does\\not\\not\\...\\at\\all",
				.Prefix = 1,
			},
			{
				.Inp = "\\sys\\class\\hwmon\\..\\hwmon\\..\\hwmon\\.\\..\\..\\class\\hwmon",
				.Out = "\\sys\\class\\hwmon",
				.Prefix = 1,
			},
			{
				.Inp = "\\tmp\\..\\..\\..\\..\\tmp\\common\\.\\\\..\\\\\\\\..\\tmp\\common\\.",
				.Out = "\\tmp\\common\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\tmp\\..\\..\\..\\..\\tmp\\common\\.\\\\..\\\\\\\\..\\tmp\\common\\.",
				.Out = "\\tmp\\common\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\tmp\\symlink\\..\\symlink\\..\\..\\\\usr\\..\\..\\\\home\\user\\data\\..\\..\\..\\\\example.txt",
				.Out = "\\example.txt",
				.Prefix = 1,
			},
			{
				.Inp = "\\usr\\\\local\\bin\\\\\\scripts\\..\\..\\..\\..\\..\\usr\\\\bin\\example\\..\\..\\..\\example.txt",
				.Out = "\\example.txt",
				.Prefix = 1,
			},
			{
				.Inp = "\\var\\run\\.\\.\\temp\\..\\cache\\..\\..\\log\\..\\instances\\\\\\.\\..\\.\\data\\..\\example.txt",
				.Out = "\\var\\example.txt",
				.Prefix = 1,
			},
			{
				.Inp = "does\\not\\\\\\\\\\\\\\\\\\\\exist\\\\\\\\at\\\\\\\\all",
				.Out = "does\\not\\exist\\at\\all",
				.Prefix = 0,
			},
			{
				.Inp = "does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
				.Out = "does\\not\\not\\...\\at\\all",
				.Prefix = 0,
			},
			{
				.Inp = "c:\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
				.Out = "c:\\does\\not\\not\\...\\at\\all",
				.Prefix = 3,
			},
			{
				.Inp = "C:\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
				.Out = "C:\\does\\not\\not\\...\\at\\all",
				.Prefix = 3,
			},
			{
				.Inp = ".",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "..",
				.Out = "..",
				.Prefix = 0,
			},
			{
				.Inp = "../../",
				.Out = "..\\..\\",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar",
				.Out = "..\\..\\foo\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar/",
				.Out = "..\\..\\foo\\bar\\",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar/..",
				.Out = "..\\..\\foo\\",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar/../..",
				.Out = "..\\..\\",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar/../../..",
				.Out = "..\\..\\..",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar/./././///",
				.Out = "..\\..\\foo\\bar\\",
				.Prefix = 0,
			},
			{
				.Inp = "..//",
				.Out = "..\\",
				.Prefix = 0,
			},
			{
				.Inp = "../foo",
				.Out = "..\\foo",
				.Prefix = 0,
			},
			{
				.Inp = "../foo/",
				.Out = "..\\foo\\",
				.Prefix = 0,
			},
			{
				.Inp = "../foo/..",
				.Out = "..\\",
				.Prefix = 0,
			},
			{
				.Inp = "../foo/../../bar",
				.Out = "..\\..\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "../foo/bar",
				.Out = "..\\foo\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "..\\..\\",
				.Out = "..\\..\\",
				.Prefix = 0,
			},
			{
				.Inp = "..\\..\\foo\\bar",
				.Out = "..\\..\\foo\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "..\\..\\foo\\bar\\",
				.Out = "..\\..\\foo\\bar\\",
				.Prefix = 0,
			},
			{
				.Inp = "..\\..\\foo\\bar\\..",
				.Out = "..\\..\\foo\\",
				.Prefix = 0,
			},
			{
				.Inp = "..\\..\\foo\\bar\\..\\..",
				.Out = "..\\..\\",
				.Prefix = 0,
			},
			{
				.Inp = "..\\..\\foo\\bar\\..\\..\\..",
				.Out = "..\\..\\..",
				.Prefix = 0,
			},
			{
				.Inp = "..\\..\\foo\\bar\\.\\.\\.\\\\\\\\",
				.Out = "..\\..\\foo\\bar\\",
				.Prefix = 0,
			},
			{
				.Inp = "..\\\\",
				.Out = "..\\",
				.Prefix = 0,
			},
			{
				.Inp = "..\\foo",
				.Out = "..\\foo",
				.Prefix = 0,
			},
			{
				.Inp = "..\\foo\\",
				.Out = "..\\foo\\",
				.Prefix = 0,
			},
			{
				.Inp = "..\\foo\\..",
				.Out = "..\\",
				.Prefix = 0,
			},
			{
				.Inp = "..\\foo\\..\\..\\bar",
				.Out = "..\\..\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "..\\foo\\bar",
				.Out = "..\\foo\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "./",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "././/./",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = ".//",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = ".////./.",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "./foo",
				.Out = "foo",
				.Prefix = 0,
			},
			{
				.Inp = "./foo/./bar",
				.Out = "foo\\bar",
				.Prefix = 0,
			},
			{
				.Inp = ".\\",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = ".\\.\\\\.\\",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = ".\\\\",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = ".\\\\\\\\.\\.",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = ".\\foo",
				.Out = "foo",
				.Prefix = 0,
			},
			{
				.Inp = ".\\foo\\.\\bar",
				.Out = "foo\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "/",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "/.",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "/..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "/...",
				.Out = "\\...",
				.Prefix = 1,
			},
			{
				.Inp = "/../..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "/../../",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "/..//",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "/../test",
				.Out = "\\test",
				.Prefix = 1,
			},
			{
				.Inp = "/./",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "/.//./",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "//",
				.Out = "\\\\",
				.Prefix = 2,
			},
			{
				.Inp = "//..",
				.Out = "\\\\",
				.Prefix = 2,
			},
			{
				.Inp = "///",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "///////",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "//////?/C:/../../../",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "//?/",
				.Out = "\\\\?\\",
				.Prefix = 4,
			},
			{
				.Inp = "//?/C:",
				.Out = "\\\\?\\C:",
				.Prefix = 6,
			},
			{
				.Inp = "//?/C:/",
				.Out = "\\\\?\\C:\\",
				.Prefix = 7,
			},
			{
				.Inp = "//?/C:/../",
				.Out = "\\\\?\\C:\\",
				.Prefix = 7,
			},
			{
				.Inp = "//?/C:/../../",
				.Out = "\\\\?\\C:\\",
				.Prefix = 7,
			},
			{
				.Inp = "//?/C:/../../../",
				.Out = "\\\\?\\C:\\",
				.Prefix = 7,
			},
			{
				.Inp = "/foo/../../bar",
				.Out = "\\bar",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar",
				.Out = "\\foo\\bar",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar/",
				.Out = "\\foo\\bar\\",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar/..",
				.Out = "\\foo\\",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar/../..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar/../../..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar/./././///",
				.Out = "\\foo\\bar\\",
				.Prefix = 1,
			},
			{
				.Inp = "/path///////to/////file",
				.Out = "\\path\\to\\file",
				.Prefix = 1,
			},
			{
				.Inp = "/path//to///file",
				.Out = "\\path\\to\\file",
				.Prefix = 1,
			},
			{
				.Inp = "/proc/sys",
				.Out = "\\proc\\sys",
				.Prefix = 1,
			},
			{
				.Inp = "/test/../path",
				.Out = "\\path",
				.Prefix = 1,
			},
			{
				.Inp = "/test/./path/",
				.Out = "\\test\\path\\",
				.Prefix = 1,
			},
			{
				.Inp = "/test/path/../../..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "/test/path/../../../..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\.",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\...",
				.Out = "\\...",
				.Prefix = 1,
			},
			{
				.Inp = "\\..\\..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\..\\..\\",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\..\\\\",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\..\\test",
				.Out = "\\test",
				.Prefix = 1,
			},
			{
				.Inp = "\\.\\",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\.\\\\.\\",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\??\\C:\\..\\..\\",
				.Out = "\\??\\C:\\..\\..\\",
				.Prefix = 4,
			},
			{
				.Inp = "\\?\\C:\\..\\..\\",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\",
				.Out = "\\\\",
				.Prefix = 2,
			},
			{
				.Inp = "\\\\..",
				.Out = "\\\\",
				.Prefix = 2,
			},
			{
				.Inp = "\\.a",
				.Out = "\\.a",
				.Prefix = 1,
			},
			{
				.Inp = "\\..a",
				.Out = "\\..a",
				.Prefix = 1,
			},
			{
				.Inp = "\\a..",
				.Out = "\\a..",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\.a",
				.Out = "\\\\.a",
				.Prefix = 4,
			},
			{
				.Inp = "\\\\?\\C:\\..\\..\\",
				.Out = "\\\\?\\C:\\..\\..\\",
				.Prefix = 4,
			},
			{
				.Inp = "\\\\?\\C:\\testing/123",
				.Out = "\\\\?\\C:\\testing/123",
				.Prefix = 4,
			},
			{
				.Inp = "\\\\\\",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\\\\\\\\\\\",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\\\\\\\server",
				.Out = "\\server",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\\\\\server\\...\\.",
				.Out = "\\server\\...\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\\\\\server\\.\\.",
				.Out = "\\server\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\\\\\server\\..\\..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\\\\\server\\\\\\..\\share\\testing",
				.Out = "\\share\\testing",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\\\\\server\\\\\\\\share",
				.Out = "\\server\\share",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\\\\\server\\\\\\\\share\\..\\..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\\\\\server\\\\\\\\share\\..\\..\\..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\\\a\\b\\c\\d",
				.Out = "\\\\a\\b\\c\\d",
				.Prefix = 6,
			},
			{
				.Inp = "\\\\server",
				.Out = "\\\\server",
				.Prefix = 8,
			},
			{
				.Inp = "\\\\server\\\\\\\\\\",
				.Out = "\\\\server\\",
				.Prefix = 9,
			},
			{
				.Inp = "\\\\server\\\\\\\\share",
				.Out = "\\\\server\\share",
				.Prefix = 14,
			},
			{
				.Inp = "\\\\",
				.Out = "\\\\",
				.Prefix = 2,
			},
			{
				.Inp = "\\\\server",
				.Out = "\\\\server",
				.Prefix = 8,
			},
			{
				.Inp = "\\\\server\\...\\.",
				.Out = "\\\\server\\...\\",
				.Prefix = 13,
			},
			{
				.Inp = "\\\\server\\.\\.",
				.Out = "\\\\server\\",
				.Prefix = 9,
			},
			{
				.Inp = "\\\\server\\..\\..",
				.Out = "\\\\server\\",
				.Prefix = 9,
			},
			{
				.Inp = "\\\\server\\\\\\..\\share\\testing",
				.Out = "\\\\server\\share\\testing",
				.Prefix = 9,
			},
			{
				.Inp = "\\\\server\\\\\\\\share",
				.Out = "\\\\server\\share",
				.Prefix = 14,
			},
			{
				.Inp = "\\\\server\\\\\\\\share\\..\\..",
				.Out = "\\\\server\\share\\",
				.Prefix = 15,
			},
			{
				.Inp = "\\\\server\\\\\\\\share\\..\\..\\..",
				.Out = "\\\\server\\share\\",
				.Prefix = 15,
			},
			{
				.Inp = "\\\\쿿\\퀀\\𘚟\\■",
				.Out = "\\\\쿿\\퀀\\𘚟\\■",
				.Prefix = 10,
			},
			{
				.Inp = "\\foo\\..\\..\\bar",
				.Out = "\\bar",
				.Prefix = 1,
			},
			{
				.Inp = "\\foo\\bar",
				.Out = "\\foo\\bar",
				.Prefix = 1,
			},
			{
				.Inp = "\\foo\\bar\\",
				.Out = "\\foo\\bar\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\foo\\bar\\..",
				.Out = "\\foo\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\foo\\bar\\..\\..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\foo\\bar\\..\\..\\..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\foo\\bar\\.\\.\\.\\\\\\\\",
				.Out = "\\foo\\bar\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\path\\\\\\\\\\\\\\to\\\\\\\\\\file",
				.Out = "\\path\\to\\file",
				.Prefix = 1,
			},
			{
				.Inp = "\\path\\\\to\\\\\\file",
				.Out = "\\path\\to\\file",
				.Prefix = 1,
			},
			{
				.Inp = "\\proc\\sys",
				.Out = "\\proc\\sys",
				.Prefix = 1,
			},
			{
				.Inp = "\\test\\..\\path",
				.Out = "\\path",
				.Prefix = 1,
			},
			{
				.Inp = "\\test\\.\\path\\",
				.Out = "\\test\\path\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\test\\path\\..\\..\\..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "\\test\\path\\..\\..\\..\\..",
				.Out = "\\",
				.Prefix = 1,
			},
			{
				.Inp = "C:",
				.Out = "C:",
				.Prefix = 2,
			},
			{
				.Inp = "C:\\",
				.Out = "C:\\",
				.Prefix = 3,
			},
			{
				.Inp = "C:\\..\\..\\",
				.Out = "C:\\",
				.Prefix = 3,
			},
			{
				.Inp = "C:\\testing/123",
				.Out = "C:\\testing\\123",
				.Prefix = 3,
			},
			{
				.Inp = "C:\\쿿퀀𘚟\\..\\■",
				.Out = "C:\\■",
				.Prefix = 3,
			},
			{
				.Inp = "C:\\쿿퀀𘚟\\■",
				.Out = "C:\\쿿퀀𘚟\\■",
				.Prefix = 3,
			},
			{
				.Inp = "foo/..",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "foo/../../bar",
				.Out = "..\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo/../bar",
				.Out = "bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar",
				.Out = "foo\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/",
				.Out = "foo\\bar\\",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/.",
				.Out = "foo\\bar\\",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/..",
				.Out = "foo\\",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../..",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../../",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../../..",
				.Out = "..",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../../../..",
				.Out = "..\\..",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../../tee/bar",
				.Out = "tee\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../../tee/bar/..",
				.Out = "tee\\",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/./././///",
				.Out = "foo\\bar\\",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\..",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\..\\..\\bar",
				.Out = "..\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\..\\bar",
				.Out = "bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\bar",
				.Out = "foo\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\bar\\",
				.Out = "foo\\bar\\",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\bar\\.",
				.Out = "foo\\bar\\",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\bar\\..",
				.Out = "foo\\",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\bar\\..\\..",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\bar\\..\\..\\",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\bar\\..\\..\\..",
				.Out = "..",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\bar\\..\\..\\..\\..",
				.Out = "..\\..",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\bar\\..\\..\\tee\\bar",
				.Out = "tee\\bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\bar\\..\\..\\tee\\bar\\..",
				.Out = "tee\\",
				.Prefix = 0,
			},
			{
				.Inp = "foo\\bar\\.\\.\\.\\\\\\\\",
				.Out = "foo\\bar\\",
				.Prefix = 0,
			},
			{
				.Inp = "path//to///file",
				.Out = "path\\to\\file",
				.Prefix = 0,
			},
			{
				.Inp = "path\\\\to\\\\\\file",
				.Out = "path\\to\\file",
				.Prefix = 0,
			},
			{
				.Inp = "a",
				.Out = "a",
				.Prefix = 0,
			},
			{
				.Inp = "../a",
				.Out = "..\\a",
				.Prefix = 0,
			},
			{
				.Inp = "a/..",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "..\\a",
				.Out = "..\\a",
				.Prefix = 0,
			},
			{
				.Inp = "a\\..",
				.Out = ".",
				.Prefix = 0,
			},
		};
	#else
		struct TestArgs TestArgs[] = {
			{
				.Inp = "",
				.Out = "",
				.Prefix = -EINVAL,
			},
			{
				.Inp = "    ",
				.Out = "    ",
				.Prefix = 0,
			},
			{
				.Inp = NULL,
				.Out = NULL,
				.Prefix = -EINVAL,
			},
			{
				.Inp = "/does/not//not/...///.//.///exist/./..//at////all",
				.Out = "/does/not/not/.../at/all",
				.Prefix = 1,
			},
			{
				.Inp = "/sys/class/hwmon/../hwmon/../hwmon/./../../class/hwmon",
				.Out = "/sys/class/hwmon",
				.Prefix = 1,
			},
			{
				.Inp = "/tmp/../../../../tmp/common/.//..////../tmp/common/.",
				.Out = "/tmp/common/",
				.Prefix = 1,
			},
			{
				.Inp = "/tmp/../../../../tmp/common/.//..////../tmp/common/./",
				.Out = "/tmp/common/",
				.Prefix = 1,
			},
			{
				.Inp = "/tmp/symlink/../symlink/../..//usr/../..//home/user/data/../../..//example.txt",
				.Out = "/example.txt",
				.Prefix = 1,
			},
			{
				.Inp = "/usr//local/bin///scripts/../../../../../usr//bin/example/../../../example.txt",
				.Out = "/example.txt",
				.Prefix = 1,
			},
			{
				.Inp = "/var/run/././temp/../cache/../../log/../instances///./.././data/../example.txt",
				.Out = "/var/example.txt",
				.Prefix = 1,
			},
			{
				.Inp = "does/not//////////exist////at////all",
				.Out = "does/not/exist/at/all",
				.Prefix = 0,
			},
			{
				.Inp = "does/not//not/...///.//.///exist/./..//at////all",
				.Out = "does/not/not/.../at/all",
				.Prefix = 0,
			},
			{
				.Inp = ".",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "..",
				.Out = "..",
				.Prefix = 0,
			},
			{
				.Inp = "../.../../..",
				.Out = "../..",
				.Prefix = 0,
			},
			{
				.Inp = "../.../../../",
				.Out = "../../",
				.Prefix = 0,
			},
			{
				.Inp = "../../",
				.Out = "../../",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar",
				.Out = "../../foo/bar",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar/",
				.Out = "../../foo/bar/",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar/..",
				.Out = "../../foo/",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar/../..",
				.Out = "../../",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar/../../..",
				.Out = "../../..",
				.Prefix = 0,
			},
			{
				.Inp = "../../foo/bar/./././///",
				.Out = "../../foo/bar/",
				.Prefix = 0,
			},
			{
				.Inp = "..//",
				.Out = "../",
				.Prefix = 0,
			},
			{
				.Inp = "../foo",
				.Out = "../foo",
				.Prefix = 0,
			},
			{
				.Inp = "../foo/",
				.Out = "../foo/",
				.Prefix = 0,
			},
			{
				.Inp = "../foo/..",
				.Out = "../",
				.Prefix = 0,
			},
			{
				.Inp = "../foo/../../bar",
				.Out = "../../bar",
				.Prefix = 0,
			},
			{
				.Inp = "../foo/bar",
				.Out = "../foo/bar",
				.Prefix = 0,
			},
			{
				.Inp = "../쿿/퀀/𘚟/../■",
				.Out = "../쿿/퀀/■",
				.Prefix = 0,
			},
			{
				.Inp = "./",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "././/./",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = ".//",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = ".////./.",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "./foo",
				.Out = "foo",
				.Prefix = 0,
			},
			{
				.Inp = "./foo/./bar",
				.Out = "foo/bar",
				.Prefix = 0,
			},
			{
				.Inp = "/",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "/.",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "/..",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "/...",
				.Out = "/...",
				.Prefix = 1,
			},
			{
				.Inp = "/../..",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "/../../",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "/..//",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "/../test",
				.Out = "/test",
				.Prefix = 1,
			},
			{
				.Inp = "/./",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "/.//./",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "//",
				.Out = "//",
				.Prefix = 2,
			},
			{
				.Inp = "//.",
				.Out = "//",
				.Prefix = 2,
			},
			{
				.Inp = "//..",
				.Out = "//",
				.Prefix = 2,
			},
			{
				.Inp = "//../../",
				.Out = "//",
				.Prefix = 2,
			},
			{
				.Inp = "//./foo/./bar",
				.Out = "//foo/bar",
				.Prefix = 2,
			},
			{
				.Inp = "///",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "///////",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "//foo/bar",
				.Out = "//foo/bar",
				.Prefix = 2,
			},
			{
				.Inp = "/foo/../../bar",
				.Out = "/bar",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar",
				.Out = "/foo/bar",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar/",
				.Out = "/foo/bar/",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar/..",
				.Out = "/foo/",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar/../..",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar/../../..",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "/foo/bar/./././///",
				.Out = "/foo/bar/",
				.Prefix = 1,
			},
			{
				.Inp = "/path///////to/////file",
				.Out = "/path/to/file",
				.Prefix = 1,
			},
			{
				.Inp = "/path//to///file",
				.Out = "/path/to/file",
				.Prefix = 1,
			},
			{
				.Inp = "/proc/sys",
				.Out = "/proc/sys",
				.Prefix = 1,
			},
			{
				.Inp = "/test/../path",
				.Out = "/path",
				.Prefix = 1,
			},
			{
				.Inp = "/test/./path/",
				.Out = "/test/path/",
				.Prefix = 1,
			},
			{
				.Inp = "/test/path/../../..",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "/test/path/../../../..",
				.Out = "/",
				.Prefix = 1,
			},
			{
				.Inp = "/쿿/퀀/𘚟/../■",
				.Out = "/쿿/퀀/■",
				.Prefix = 1,
			},
			{
				.Inp = "/쿿/퀀/𘚟/■",
				.Out = "/쿿/퀀/𘚟/■",
				.Prefix = 1,
			},
			{
				.Inp = "foo/..",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "foo/../../bar",
				.Out = "../bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo/../bar",
				.Out = "bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar",
				.Out = "foo/bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/",
				.Out = "foo/bar/",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/.",
				.Out = "foo/bar/",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/..",
				.Out = "foo/",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../..",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../../",
				.Out = ".",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../../..",
				.Out = "..",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../../../..",
				.Out = "../..",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../../tee/bar",
				.Out = "tee/bar",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/../../tee/bar/..",
				.Out = "tee/",
				.Prefix = 0,
			},
			{
				.Inp = "foo/bar/./././///",
				.Out = "foo/bar/",
				.Prefix = 0,
			},
			{
				.Inp = "//foo/bar/./././///",
				.Out = "//foo/bar/",
				.Prefix = 2,
			},
			{
				.Inp = "path//to///file",
				.Out = "path/to/file",
				.Prefix = 0,
			},
			{
				.Inp = "쿿/퀀/𘚟/■",
				.Out = "쿿/퀀/𘚟/■",
				.Prefix = 0,
			},
			{
				.Inp = "a",
				.Out = "a",
				.Prefix = 0,
			},
			{
				.Inp = "../a",
				.Out = "../a",
				.Prefix = 0,
			},
			{
				.Inp = "a/..",
				.Out = ".",
				.Prefix = 0,
			},
		};
	#endif

	for (size_t Index = 0; Index < BIFROST_ARRLEN(TestArgs); Index += 1) {
		(void)TestNormalize__(Heap, TestArgs[Index]);
	}
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
		RunTest__(&Heap);
	return (BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0);
}
