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

static int BifrostTestNorm__(struct BifrostPath *OutPath, struct BifrostSlice InpPath, size_t Prefix, struct BifrostSlice Exp, int ExpRet) {
	int RetVal = BifrostNormPath(InpPath, OutPath);

	if (RetVal != ExpRet) {
		(void)fprintf(
			stderr,
			"[-] TEST FAILED: InpPtr: '%s', InpLen '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			InpPath.Ptr, InpPath.Len, -ExpRet, strerror(-ExpRet), -RetVal, strerror(-RetVal)
		);
		return -1;
	}

	if (strcmp(OutPath->Ptr, Exp.Ptr) != 0 || OutPath->Len != Exp.Len || Prefix != OutPath->Prefix) {
		(void)fprintf(
			stderr,
			"[-] TEST FAILED: InpPtr: '%s', InpLen '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"OutPtr: '%s'\nOutLen: '%zu'\nPrefixLen: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"OutPtr: '%s'\nOutLen: '%zu'\nPrefixLen: '%zu'\n\n",
			InpPath.Ptr, InpPath.Len, Exp.Ptr, Exp.Len, Prefix, OutPath->Ptr, OutPath->Len, OutPath->Prefix
		);
		return -1;
	}

	(void)fprintf(
		stderr,
		"[+] TEST PASSED: InpPtr: '%s', InpLen: '%zu'\nOutPtr: '%s'\nOutLen: '%zu'\nPrefixLen: '%zu'\n\n",
		InpPath.Ptr, InpPath.Len, OutPath->Ptr, OutPath->Len, OutPath->Prefix
	);
	return 0;
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostNormPath() tests.                                                                              |\n"
		"+===============================================================================================================+\n"
	);

	struct BifrostPath OutPath = { 0 };

	struct TestArgs {
		size_t Prefix;
		const char *InpStr;
		const char *ExpStr;
		int ExpRet;
	};

	#if defined(_WIN32)

		struct TestArgs TestArgs[] = {
			{
				.InpStr = "\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
				.ExpStr = "\\does\\not\\not\\...\\at\\all",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
				.ExpStr = "\\does\\not\\not\\...\\at\\all",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\sys\\class\\hwmon\\..\\hwmon\\..\\hwmon\\.\\..\\..\\class\\hwmon",
				.ExpStr = "\\sys\\class\\hwmon",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\tmp\\..\\..\\..\\..\\tmp\\common\\.\\\\..\\\\\\\\..\\tmp\\common\\.",
				.ExpStr = "\\tmp\\common\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\tmp\\..\\..\\..\\..\\tmp\\common\\.\\\\..\\\\\\\\..\\tmp\\common\\.",
				.ExpStr = "\\tmp\\common\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\tmp\\symlink\\..\\symlink\\..\\..\\\\usr\\..\\..\\\\home\\user\\data\\..\\..\\..\\\\example.txt",
				.ExpStr = "\\example.txt",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\usr\\\\local\\bin\\\\\\scripts\\..\\..\\..\\..\\..\\usr\\\\bin\\example\\..\\..\\..\\example.txt",
				.ExpStr = "\\example.txt",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\var\\run\\.\\.\\temp\\..\\cache\\..\\..\\log\\..\\instances\\\\\\.\\..\\.\\data\\..\\example.txt",
				.ExpStr = "\\var\\example.txt",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "does\\not\\\\\\\\\\\\\\\\\\\\exist\\\\\\\\at\\\\\\\\all",
				.ExpStr = "does\\not\\exist\\at\\all",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
				.ExpStr = "does\\not\\not\\...\\at\\all",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "c:\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
				.ExpStr = "c:\\does\\not\\not\\...\\at\\all",
				.Prefix = 3,
				.ExpRet = 0,
			},
			{
				.InpStr = "C:\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
				.ExpStr = "C:\\does\\not\\not\\...\\at\\all",
				.Prefix = 3,
				.ExpRet = 0,
			},
			{
				.InpStr = ".",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..",
				.ExpStr = "..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../",
				.ExpStr = "..\\..\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar",
				.ExpStr = "..\\..\\foo\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar/",
				.ExpStr = "..\\..\\foo\\bar\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar/..",
				.ExpStr = "..\\..\\foo\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar/../..",
				.ExpStr = "..\\..\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar/../../..",
				.ExpStr = "..\\..\\..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar/./././///",
				.ExpStr = "..\\..\\foo\\bar\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..//",
				.ExpStr = "..\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../foo",
				.ExpStr = "..\\foo",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../foo/",
				.ExpStr = "..\\foo\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../foo/..",
				.ExpStr = "..\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../foo/../../bar",
				.ExpStr = "..\\..\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../foo/bar",
				.ExpStr = "..\\foo\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\..\\",
				.ExpStr = "..\\..\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\..\\foo\\bar",
				.ExpStr = "..\\..\\foo\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\..\\foo\\bar\\",
				.ExpStr = "..\\..\\foo\\bar\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\..\\foo\\bar\\..",
				.ExpStr = "..\\..\\foo\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\..\\foo\\bar\\..\\..",
				.ExpStr = "..\\..\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\..\\foo\\bar\\..\\..\\..",
				.ExpStr = "..\\..\\..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\..\\foo\\bar\\.\\.\\.\\\\\\\\",
				.ExpStr = "..\\..\\foo\\bar\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\\\",
				.ExpStr = "..\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\foo",
				.ExpStr = "..\\foo",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\foo\\",
				.ExpStr = "..\\foo\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\foo\\..",
				.ExpStr = "..\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\foo\\..\\..\\bar",
				.ExpStr = "..\\..\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\foo\\bar",
				.ExpStr = "..\\foo\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "./",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "././/./",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = ".//",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = ".////./.",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "./foo",
				.ExpStr = "foo",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "./foo/./bar",
				.ExpStr = "foo\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = ".\\",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = ".\\.\\\\.\\",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = ".\\\\",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = ".\\\\\\\\.\\.",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = ".\\foo",
				.ExpStr = "foo",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = ".\\foo\\.\\bar",
				.ExpStr = "foo\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "/",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/.",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/...",
				.ExpStr = "\\...",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/../..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/../../",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/..//",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/../test",
				.ExpStr = "\\test",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/./",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/.//./",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "//",
				.ExpStr = "\\\\",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "//..",
				.ExpStr = "\\\\",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "///",
				.ExpStr = "\\\\",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "///////",
				.ExpStr = "\\\\",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "//////?/C:/../../../",
				.ExpStr = "\\\\?\\C:\\",
				.Prefix = 7,
				.ExpRet = 0,
			},
			{
				.InpStr = "//?/",
				.ExpStr = "\\\\?\\",
				.Prefix = 4,
				.ExpRet = 0,
			},
			{
				.InpStr = "//?/C:",
				.ExpStr = "\\\\?\\C:",
				.Prefix = 6,
				.ExpRet = 0,
			},
			{
				.InpStr = "//?/C:/",
				.ExpStr = "\\\\?\\C:\\",
				.Prefix = 7,
				.ExpRet = 0,
			},
			{
				.InpStr = "//?/C:/../",
				.ExpStr = "\\\\?\\C:\\",
				.Prefix = 7,
				.ExpRet = 0,
			},
			{
				.InpStr = "//?/C:/../../",
				.ExpStr = "\\\\?\\C:\\",
				.Prefix = 7,
				.ExpRet = 0,
			},
			{
				.InpStr = "//?/C:/../../../",
				.ExpStr = "\\\\?\\C:\\",
				.Prefix = 7,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/../../bar",
				.ExpStr = "\\bar",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar",
				.ExpStr = "\\foo\\bar",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar/",
				.ExpStr = "\\foo\\bar\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar/..",
				.ExpStr = "\\foo\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar/../..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar/../../..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar/./././///",
				.ExpStr = "\\foo\\bar\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/path///////to/////file",
				.ExpStr = "\\path\\to\\file",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/path//to///file",
				.ExpStr = "\\path\\to\\file",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/proc/sys",
				.ExpStr = "\\proc\\sys",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/test/../path",
				.ExpStr = "\\path",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/test/./path/",
				.ExpStr = "\\test\\path\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/test/path/../../..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/test/path/../../../..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\.",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\...",
				.ExpStr = "\\...",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\..\\..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\..\\..\\",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\..\\\\",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\..\\test",
				.ExpStr = "\\test",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\.\\",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\.\\\\.\\",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\??\\C:\\..\\..\\",
				.ExpStr = "\\??\\C:\\..\\..\\",
				.Prefix = 4,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\?\\C:\\..\\..\\",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\",
				.ExpStr = "\\\\",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\..",
				.ExpStr = "\\\\",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\.a",
				.ExpStr = "\\.a",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\..a",
				.ExpStr = "\\..a",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\a..",
				.ExpStr = "\\a..",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\.a",
				.ExpStr = "\\\\.a",
				.Prefix = 4,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\?\\C:\\..\\..\\",
				.ExpStr = "\\\\?\\C:\\..\\..\\",
				.Prefix = 4,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\?\\C:\\testing/123",
				.ExpStr = "\\\\?\\C:\\testing/123",
				.Prefix = 4,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\\\",
				.ExpStr = "\\\\",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\\\\\\\\\\\",
				.ExpStr = "\\\\",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\\\\\\\server",
				.ExpStr = "\\\\server",
				.Prefix = 8,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\\\\\server\\..\\..",
				.ExpStr = "\\\\server\\",
				.Prefix = 9,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\\\\\server\\\\\\..\\share\\testing",
				.ExpStr = "\\\\server\\share\\testing",
				.Prefix = 9,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\\\\\server\\\\\\\\share",
				.ExpStr = "\\\\server\\share",
				.Prefix = 14,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\\\\\server\\\\\\\\share\\..\\..",
				.ExpStr = "\\\\server\\share\\",
				.Prefix = 15,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\\\\\server\\\\\\\\share\\..\\..\\..",
				.ExpStr = "\\\\server\\share\\",
				.Prefix = 15,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\a\\b\\c\\d",
				.ExpStr = "\\\\a\\b\\c\\d",
				.Prefix = 6,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\server",
				.ExpStr = "\\\\server",
				.Prefix = 8,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\server\\\\\\\\\\",
				.ExpStr = "\\\\server\\",
				.Prefix = 9,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\server\\\\\\\\share",
				.ExpStr = "\\\\server\\share",
				.Prefix = 14,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\\\쿿\\퀀\\𘚟\\■",
				.ExpStr = "\\\\쿿\\퀀\\𘚟\\■",
				.Prefix = 10,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\foo\\..\\..\\bar",
				.ExpStr = "\\bar",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\foo\\bar",
				.ExpStr = "\\foo\\bar",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\foo\\bar\\",
				.ExpStr = "\\foo\\bar\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\foo\\bar\\..",
				.ExpStr = "\\foo\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\foo\\bar\\..\\..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\foo\\bar\\..\\..\\..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\foo\\bar\\.\\.\\.\\\\\\\\",
				.ExpStr = "\\foo\\bar\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\path\\\\\\\\\\\\\\to\\\\\\\\\\file",
				.ExpStr = "\\path\\to\\file",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\path\\\\to\\\\\\file",
				.ExpStr = "\\path\\to\\file",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\proc\\sys",
				.ExpStr = "\\proc\\sys",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\test\\..\\path",
				.ExpStr = "\\path",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\test\\.\\path\\",
				.ExpStr = "\\test\\path\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\test\\path\\..\\..\\..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "\\test\\path\\..\\..\\..\\..",
				.ExpStr = "\\",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "C:",
				.ExpStr = "C:",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "C:\\",
				.ExpStr = "C:\\",
				.Prefix = 3,
				.ExpRet = 0,
			},
			{
				.InpStr = "C:\\..\\..\\",
				.ExpStr = "C:\\",
				.Prefix = 3,
				.ExpRet = 0,
			},
			{
				.InpStr = "C:\\testing/123",
				.ExpStr = "C:\\testing\\123",
				.Prefix = 3,
				.ExpRet = 0,
			},
			{
				.InpStr = "C:\\쿿퀀𘚟\\..\\■",
				.ExpStr = "C:\\■",
				.Prefix = 3,
				.ExpRet = 0,
			},
			{
				.InpStr = "C:\\쿿퀀𘚟\\■",
				.ExpStr = "C:\\쿿퀀𘚟\\■",
				.Prefix = 3,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/..",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/../../bar",
				.ExpStr = "..\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/../bar",
				.ExpStr = "bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar",
				.ExpStr = "foo\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/",
				.ExpStr = "foo\\bar\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/.",
				.ExpStr = "foo\\bar\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/..",
				.ExpStr = "foo\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../..",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../../",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../../..",
				.ExpStr = "..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../../../..",
				.ExpStr = "..\\..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../../tee/bar",
				.ExpStr = "tee\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../../tee/bar/..",
				.ExpStr = "tee\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/./././///",
				.ExpStr = "foo\\bar\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\..",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\..\\..\\bar",
				.ExpStr = "..\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\..\\bar",
				.ExpStr = "bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\bar",
				.ExpStr = "foo\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\bar\\",
				.ExpStr = "foo\\bar\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\bar\\.",
				.ExpStr = "foo\\bar\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\bar\\..",
				.ExpStr = "foo\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\bar\\..\\..",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\bar\\..\\..\\",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\bar\\..\\..\\..",
				.ExpStr = "..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\bar\\..\\..\\..\\..",
				.ExpStr = "..\\..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\bar\\..\\..\\tee\\bar",
				.ExpStr = "tee\\bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\bar\\..\\..\\tee\\bar\\..",
				.ExpStr = "tee\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo\\bar\\.\\.\\.\\\\\\\\",
				.ExpStr = "foo\\bar\\",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "path//to///file",
				.ExpStr = "path\\to\\file",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "path\\\\to\\\\\\file",
				.ExpStr = "path\\to\\file",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "a",
				.ExpStr = "a",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../a",
				.ExpStr = "..\\a",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "a/..",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..\\a",
				.ExpStr = "..\\a",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "a\\..",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
		};

	//+=====================================================================================================+
	//| #if !defined(_WIN32).                                                                               |
	//+=====================================================================================================+
	#else

		struct TestArgs TestArgs[] = {
			{
				.InpStr = "/does/not//not/...///.//.///exist/./..//at////all",
				.ExpStr = "/does/not/not/.../at/all",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/sys/class/hwmon/../hwmon/../hwmon/./../../class/hwmon",
				.ExpStr = "/sys/class/hwmon",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/tmp/../../../../tmp/common/.//..////../tmp/common/.",
				.ExpStr = "/tmp/common/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/tmp/../../../../tmp/common/.//..////../tmp/common/./",
				.ExpStr = "/tmp/common/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/tmp/symlink/../symlink/../..//usr/../..//home/user/data/../../..//example.txt",
				.ExpStr = "/example.txt",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/usr//local/bin///scripts/../../../../../usr//bin/example/../../../example.txt",
				.ExpStr = "/example.txt",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/var/run/././temp/../cache/../../log/../instances///./.././data/../example.txt",
				.ExpStr = "/var/example.txt",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "does/not//////////exist////at////all",
				.ExpStr = "does/not/exist/at/all",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "does/not//not/...///.//.///exist/./..//at////all",
				.ExpStr = "does/not/not/.../at/all",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = ".",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..",
				.ExpStr = "..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../.../../..",
				.ExpStr = "../..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../.../../../",
				.ExpStr = "../../",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../",
				.ExpStr = "../../",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar",
				.ExpStr = "../../foo/bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar/",
				.ExpStr = "../../foo/bar/",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar/..",
				.ExpStr = "../../foo/",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar/../..",
				.ExpStr = "../../",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar/../../..",
				.ExpStr = "../../..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../../foo/bar/./././///",
				.ExpStr = "../../foo/bar/",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "..//",
				.ExpStr = "../",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../foo",
				.ExpStr = "../foo",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../foo/",
				.ExpStr = "../foo/",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../foo/..",
				.ExpStr = "../",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../foo/../../bar",
				.ExpStr = "../../bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../foo/bar",
				.ExpStr = "../foo/bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../쿿/퀀/𘚟/../■",
				.ExpStr = "../쿿/퀀/■",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "./",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "././/./",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = ".//",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = ".////./.",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "./foo",
				.ExpStr = "foo",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "./foo/./bar",
				.ExpStr = "foo/bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "/",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/.",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/..",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/...",
				.ExpStr = "/...",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/../..",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/../../",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/..//",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/../test",
				.ExpStr = "/test",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/./",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/.//./",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "//",
				.ExpStr = "//",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "//.",
				.ExpStr = "//",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "//..",
				.ExpStr = "//",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "//../../",
				.ExpStr = "//",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "//./foo/./bar",
				.ExpStr = "//foo/bar",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "///",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "///////",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "//foo/bar",
				.ExpStr = "//foo/bar",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/../../bar",
				.ExpStr = "/bar",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar",
				.ExpStr = "/foo/bar",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar/",
				.ExpStr = "/foo/bar/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar/..",
				.ExpStr = "/foo/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar/../..",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar/../../..",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/foo/bar/./././///",
				.ExpStr = "/foo/bar/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/path///////to/////file",
				.ExpStr = "/path/to/file",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/path//to///file",
				.ExpStr = "/path/to/file",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/proc/sys",
				.ExpStr = "/proc/sys",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/test/../path",
				.ExpStr = "/path",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/test/./path/",
				.ExpStr = "/test/path/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/test/path/../../..",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/test/path/../../../..",
				.ExpStr = "/",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/쿿/퀀/𘚟/../■",
				.ExpStr = "/쿿/퀀/■",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "/쿿/퀀/𘚟/■",
				.ExpStr = "/쿿/퀀/𘚟/■",
				.Prefix = 1,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/..",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/../../bar",
				.ExpStr = "../bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/../bar",
				.ExpStr = "bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar",
				.ExpStr = "foo/bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/",
				.ExpStr = "foo/bar/",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/.",
				.ExpStr = "foo/bar/",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/..",
				.ExpStr = "foo/",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../..",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../../",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../../..",
				.ExpStr = "..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../../../..",
				.ExpStr = "../..",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../../tee/bar",
				.ExpStr = "tee/bar",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/../../tee/bar/..",
				.ExpStr = "tee/",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "foo/bar/./././///",
				.ExpStr = "foo/bar/",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "//foo/bar/./././///",
				.ExpStr = "//foo/bar/",
				.Prefix = 2,
				.ExpRet = 0,
			},
			{
				.InpStr = "path//to///file",
				.ExpStr = "path/to/file",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "쿿/퀀/𘚟/■",
				.ExpStr = "쿿/퀀/𘚟/■",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "a",
				.ExpStr = "a",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "../a",
				.ExpStr = "../a",
				.Prefix = 0,
				.ExpRet = 0,
			},
			{
				.InpStr = "a/..",
				.ExpStr = ".",
				.Prefix = 0,
				.ExpRet = 0,
			},
		};

	//+=====================================================================================================+
	//| _WIN32.                                                                                             |
	//+=====================================================================================================+
	#endif

	for (size_t Index = 0; Index < BIFROST_ARRLEN(TestArgs); Index += 1) {
		struct BifrostSlice InpPath = {
			.Ptr = TestArgs[Index].InpStr,
			.Len = strlen(TestArgs[Index].InpStr),
		};

		struct BifrostSlice Exp = {
			.Ptr = TestArgs[Index].ExpStr,
			.Len = strlen(TestArgs[Index].ExpStr),
		};

		(void)BifrostTestNorm__(&OutPath, InpPath, TestArgs[Index].Prefix, Exp, TestArgs[Index].ExpRet);
	}

	BifrostFree(OutPath.Ptr, OutPath.Cap, sizeof(*OutPath.Ptr), BIFROST_MEM_ERASE);
	return EXIT_SUCCESS;
}
