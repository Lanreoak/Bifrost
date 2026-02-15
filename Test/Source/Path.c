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

static int BifrostTestNormPath__(struct BifrostString *String, struct BifrostSlice Path, size_t *Prefix, struct BifrostSlice Exp, int ExpRet) {
	size_t PrefixLen = 0;
	int RetVal = BifrostNormPath(Path, (Prefix == NULL) ? NULL : &PrefixLen, String);

	if (RetVal != ExpRet) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: PathBuf: '%s', PathLen '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			Path.Ptr, Path.Len, -ExpRet, strerror(-ExpRet), -RetVal, strerror(-RetVal)
		);
		return -1;
	}

	if (strcmp(String->Ptr, Exp.Ptr) != 0 || String->Len != Exp.Len || (Prefix != NULL && *Prefix != PrefixLen)) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: PathBuf: '%s', PathLen '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"Ptr: '%s', Len: '%zu', PrefixLen: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"Ptr: '%s', Len: '%zu', PrefixLen: '%zu'\n\n",
			Path.Ptr, Path.Len, Exp.Ptr, Exp.Len, (Prefix == NULL) ? 0 : *Prefix, String->Ptr, String->Len, PrefixLen
		);
		return -1;
	}

	(void)fprintf(
		stderr,
		"[+] TEST PASSED: PathBuf: '%s', PathLen: '%zu' -> Ptr: '%s', Len: '%zu'\n", Path.Ptr, Path.Len, String->Ptr, String->Len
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

	struct BifrostString String = { 0 };

	struct TestArgs {
		size_t *Prefix;
		const char *PathBuf;
		const char *ExpStr;
		int ExpRet;
	};

	#if defined(_WIN32)

	struct TestArgs TestArgs[] = {
		{
			.PathBuf = "\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
			.ExpStr = "\\does\\not\\not\\...\\at\\all",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
			.ExpStr = "\\does\\not\\not\\...\\at\\all",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\sys\\class\\hwmon\\..\\hwmon\\..\\hwmon\\.\\..\\..\\class\\hwmon",
			.ExpStr = "\\sys\\class\\hwmon",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\tmp\\..\\..\\..\\..\\tmp\\common\\.\\\\..\\\\\\\\..\\tmp\\common\\.",
			.ExpStr = "\\tmp\\common\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\tmp\\..\\..\\..\\..\\tmp\\common\\.\\\\..\\\\\\\\..\\tmp\\common\\.",
			.ExpStr = "\\tmp\\common\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\tmp\\symlink\\..\\symlink\\..\\..\\\\usr\\..\\..\\\\home\\user\\data\\..\\..\\..\\\\example.txt",
			.ExpStr = "\\example.txt",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\usr\\\\local\\bin\\\\\\scripts\\..\\..\\..\\..\\..\\usr\\\\bin\\example\\..\\..\\..\\example.txt",
			.ExpStr = "\\example.txt",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\var\\run\\.\\.\\temp\\..\\cache\\..\\..\\log\\..\\instances\\\\\\.\\..\\.\\data\\..\\example.txt",
			.ExpStr = "\\var\\example.txt",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "does\\not\\\\\\\\\\\\\\\\\\\\exist\\\\\\\\at\\\\\\\\all",
			.ExpStr = "does\\not\\exist\\at\\all",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
			.ExpStr = "does\\not\\not\\...\\at\\all",
			.Prefix = NULL,
			.ExpRet = 0,
		},
		{
			.PathBuf = "c:\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
			.ExpStr = "c:\\does\\not\\not\\...\\at\\all",
			.Prefix = &(size_t) { 3 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "C:\\does\\not\\\\not\\...\\\\\\.\\\\.\\\\\\exist\\.\\..\\\\at\\\\\\\\all",
			.ExpStr = "C:\\does\\not\\not\\...\\at\\all",
			.Prefix = &(size_t) { 3 },
			.ExpRet = 0,
		},
		{
			.PathBuf = ".",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..",
			.ExpStr = "..",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../",
			.ExpStr = "..\\..\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar",
			.ExpStr = "..\\..\\foo\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar/",
			.ExpStr = "..\\..\\foo\\bar\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar/..",
			.ExpStr = "..\\..\\foo\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar/../..",
			.ExpStr = "..\\..\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar/../../..",
			.ExpStr = "..\\..\\..",
			.Prefix = NULL,
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar/./././///",
			.ExpStr = "..\\..\\foo\\bar\\",
			.Prefix = NULL,
			.ExpRet = 0,
		},
		{
			.PathBuf = "..//",
			.ExpStr = "..\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../foo",
			.ExpStr = "..\\foo",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../foo/",
			.ExpStr = "..\\foo\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../foo/..",
			.ExpStr = "..\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../foo/../../bar",
			.ExpStr = "..\\..\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../foo/bar",
			.ExpStr = "..\\foo\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\..\\",
			.ExpStr = "..\\..\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\..\\foo\\bar",
			.ExpStr = "..\\..\\foo\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\..\\foo\\bar\\",
			.ExpStr = "..\\..\\foo\\bar\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\..\\foo\\bar\\..",
			.ExpStr = "..\\..\\foo\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\..\\foo\\bar\\..\\..",
			.ExpStr = "..\\..\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\..\\foo\\bar\\..\\..\\..",
			.ExpStr = "..\\..\\..",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\..\\foo\\bar\\.\\.\\.\\\\\\\\",
			.ExpStr = "..\\..\\foo\\bar\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\\\",
			.ExpStr = "..\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\foo",
			.ExpStr = "..\\foo",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\foo\\",
			.ExpStr = "..\\foo\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\foo\\..",
			.ExpStr = "..\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\foo\\..\\..\\bar",
			.ExpStr = "..\\..\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\foo\\bar",
			.ExpStr = "..\\foo\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "./",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "././/./",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = ".//",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = ".////./.",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "./foo",
			.ExpStr = "foo",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "./foo/./bar",
			.ExpStr = "foo\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = ".\\",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = ".\\.\\\\.\\",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = ".\\\\",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = ".\\\\\\\\.\\.",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = ".\\foo",
			.ExpStr = "foo",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = ".\\foo\\.\\bar",
			.ExpStr = "foo\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/.",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/...",
			.ExpStr = "\\...",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/../..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/../../",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/..//",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/../test",
			.ExpStr = "\\test",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/./",
			.ExpStr = "\\",
			.Prefix = NULL,
			.ExpRet = 0,
		},
		{
			.PathBuf = "/.//./",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//",
			.ExpStr = "\\\\",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//..",
			.ExpStr = "\\\\",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "///",
			.ExpStr = "\\\\",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "///////",
			.ExpStr = "\\\\",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//////?/C:/../../../",
			.ExpStr = "\\\\?\\C:\\",
			.Prefix = &(size_t) { 7 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//?/",
			.ExpStr = "\\\\?\\",
			.Prefix = &(size_t) { 4 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//?/C:",
			.ExpStr = "\\\\?\\C:",
			.Prefix = &(size_t) { 6 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//?/C:/",
			.ExpStr = "\\\\?\\C:\\",
			.Prefix = &(size_t) { 7 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//?/C:/../",
			.ExpStr = "\\\\?\\C:\\",
			.Prefix = &(size_t) { 7 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//?/C:/../../",
			.ExpStr = "\\\\?\\C:\\",
			.Prefix = &(size_t) { 7 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//?/C:/../../../",
			.ExpStr = "\\\\?\\C:\\",
			.Prefix = &(size_t) { 7 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/../../bar",
			.ExpStr = "\\bar",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar",
			.ExpStr = "\\foo\\bar",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar/",
			.ExpStr = "\\foo\\bar\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar/..",
			.ExpStr = "\\foo\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar/../..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar/../../..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar/./././///",
			.ExpStr = "\\foo\\bar\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/path///////to/////file",
			.ExpStr = "\\path\\to\\file",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/path//to///file",
			.ExpStr = "\\path\\to\\file",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/proc/sys",
			.ExpStr = "\\proc\\sys",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/test/../path",
			.ExpStr = "\\path",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/test/./path/",
			.ExpStr = "\\test\\path\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/test/path/../../..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/test/path/../../../..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\.",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\...",
			.ExpStr = "\\...",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\..\\..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\..\\..\\",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\..\\\\",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\..\\test",
			.ExpStr = "\\test",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\.\\",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\.\\\\.\\",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\??\\C:\\..\\..\\",
			.ExpStr = "\\??\\C:\\..\\..\\",
			.Prefix = &(size_t) { 4 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\?\\C:\\..\\..\\",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\",
			.ExpStr = "\\\\",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\..",
			.ExpStr = "\\\\",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\.a",
			.ExpStr = "\\.a",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\..a",
			.ExpStr = "\\..a",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\a..",
			.ExpStr = "\\a..",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\.a",
			.ExpStr = "\\\\.a",
			.Prefix = &(size_t) { 4 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\?\\C:\\..\\..\\",
			.ExpStr = "\\\\?\\C:\\..\\..\\",
			.Prefix = &(size_t) { 4 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\?\\C:\\testing/123",
			.ExpStr = "\\\\?\\C:\\testing/123",
			.Prefix = &(size_t) { 4 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\\\",
			.ExpStr = "\\\\",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\\\\\\\\\\\",
			.ExpStr = "\\\\",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\\\\\\\server",
			.ExpStr = "\\\\server",
			.Prefix = &(size_t) { 8 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\\\\\server\\..\\..",
			.ExpStr = "\\\\server\\",
			.Prefix = &(size_t) { 9 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\\\\\server\\\\\\\\share",
			.ExpStr = "\\\\server\\share",
			.Prefix = &(size_t) { 14 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\\\\\server\\\\\\\\share\\..\\..",
			.ExpStr = "\\\\server\\share\\",
			.Prefix = &(size_t) { 15 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\\\\\server\\\\\\\\share\\..\\..\\..",
			.ExpStr = "\\\\server\\share\\",
			.Prefix = &(size_t) { 15 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\a\\b\\c\\d",
			.ExpStr = "\\\\a\\b\\c\\d",
			.Prefix = &(size_t) { 6 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\server",
			.ExpStr = "\\\\server",
			.Prefix = &(size_t) { 8 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\server\\\\\\\\\\",
			.ExpStr = "\\\\server\\",
			.Prefix = &(size_t) { 9 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\server\\\\\\\\share",
			.ExpStr = "\\\\server\\share",
			.Prefix = &(size_t) { 14 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\\\쿿\\퀀\\𘚟\\■",
			.ExpStr = "\\\\쿿\\퀀\\𘚟\\■",
			.Prefix = &(size_t) { 10 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\foo\\..\\..\\bar",
			.ExpStr = "\\bar",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\foo\\bar",
			.ExpStr = "\\foo\\bar",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\foo\\bar\\",
			.ExpStr = "\\foo\\bar\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\foo\\bar\\..",
			.ExpStr = "\\foo\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\foo\\bar\\..\\..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\foo\\bar\\..\\..\\..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\foo\\bar\\.\\.\\.\\\\\\\\",
			.ExpStr = "\\foo\\bar\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\path\\\\\\\\\\\\\\to\\\\\\\\\\file",
			.ExpStr = "\\path\\to\\file",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\path\\\\to\\\\\\file",
			.ExpStr = "\\path\\to\\file",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\proc\\sys",
			.ExpStr = "\\proc\\sys",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\test\\..\\path",
			.ExpStr = "\\path",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\test\\.\\path\\",
			.ExpStr = "\\test\\path\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\test\\path\\..\\..\\..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "\\test\\path\\..\\..\\..\\..",
			.ExpStr = "\\",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "C:",
			.ExpStr = "C:",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "C:\\",
			.ExpStr = "C:\\",
			.Prefix = &(size_t) { 3 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "C:\\..\\..\\",
			.ExpStr = "C:\\",
			.Prefix = &(size_t) { 3 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "C:\\testing/123",
			.ExpStr = "C:\\testing\\123",
			.Prefix = &(size_t) { 3 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "C:\\쿿퀀𘚟\\..\\■",
			.ExpStr = "C:\\■",
			.Prefix = &(size_t) { 3 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "C:\\쿿퀀𘚟\\■",
			.ExpStr = "C:\\쿿퀀𘚟\\■",
			.Prefix = &(size_t) { 3 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/..",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/../../bar",
			.ExpStr = "..\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/../bar",
			.ExpStr = "bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar",
			.ExpStr = "foo\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/",
			.ExpStr = "foo\\bar\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/.",
			.ExpStr = "foo\\bar\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/..",
			.ExpStr = "foo\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../..",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../../",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../../..",
			.ExpStr = "..",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../../../..",
			.ExpStr = "..\\..",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../../tee/bar",
			.ExpStr = "tee\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../../tee/bar/..",
			.ExpStr = "tee\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/./././///",
			.ExpStr = "foo\\bar\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\..",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\..\\..\\bar",
			.ExpStr = "..\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\..\\bar",
			.ExpStr = "bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\bar",
			.ExpStr = "foo\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\bar\\",
			.ExpStr = "foo\\bar\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\bar\\.",
			.ExpStr = "foo\\bar\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\bar\\..",
			.ExpStr = "foo\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\bar\\..\\..",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\bar\\..\\..\\",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\bar\\..\\..\\..",
			.ExpStr = "..",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\bar\\..\\..\\..\\..",
			.ExpStr = "..\\..",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\bar\\..\\..\\tee\\bar",
			.ExpStr = "tee\\bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\bar\\..\\..\\tee\\bar\\..",
			.ExpStr = "tee\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo\\bar\\.\\.\\.\\\\\\\\",
			.ExpStr = "foo\\bar\\",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "path//to///file",
			.ExpStr = "path\\to\\file",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "path\\\\to\\\\\\file",
			.ExpStr = "path\\to\\file",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "a",
			.ExpStr = "a",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../a",
			.ExpStr = "..\\a",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "a/..",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..\\a",
			.ExpStr = "..\\a",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "a\\..",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
	};

	//+=====================================================================================================+
	//| #if !defined(_WIN32).                                                                               |
	//+=====================================================================================================+
	#else

	struct TestArgs TestArgs[] = {
		{
			.PathBuf = "/does/not//not/...///.//.///exist/./..//at////all",
			.ExpStr = "/does/not/not/.../at/all",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/sys/class/hwmon/../hwmon/../hwmon/./../../class/hwmon",
			.ExpStr = "/sys/class/hwmon",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/tmp/../../../../tmp/common/.//..////../tmp/common/.",
			.ExpStr = "/tmp/common/",
			.Prefix = NULL,
			.ExpRet = 0,
		},
		{
			.PathBuf = "/tmp/../../../../tmp/common/.//..////../tmp/common/./",
			.ExpStr = "/tmp/common/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/tmp/symlink/../symlink/../..//usr/../..//home/user/data/../../..//example.txt",
			.ExpStr = "/example.txt",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/usr//local/bin///scripts/../../../../../usr//bin/example/../../../example.txt",
			.ExpStr = "/example.txt",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/var/run/././temp/../cache/../../log/../instances///./.././data/../example.txt",
			.ExpStr = "/var/example.txt",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "does/not//////////exist////at////all",
			.ExpStr = "does/not/exist/at/all",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "does/not//not/...///.//.///exist/./..//at////all",
			.ExpStr = "does/not/not/.../at/all",
			.Prefix = NULL,
			.ExpRet = 0,
		},
		{
			.PathBuf = ".",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..",
			.ExpStr = "..",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../.../../..",
			.ExpStr = "../..",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../.../../../",
			.ExpStr = "../../",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../",
			.ExpStr = "../../",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar",
			.ExpStr = "../../foo/bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar/",
			.ExpStr = "../../foo/bar/",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar/..",
			.ExpStr = "../../foo/",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar/../..",
			.ExpStr = "../../",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar/../../..",
			.ExpStr = "../../..",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../../foo/bar/./././///",
			.ExpStr = "../../foo/bar/",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "..//",
			.ExpStr = "../",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../foo",
			.ExpStr = "../foo",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../foo/",
			.ExpStr = "../foo/",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../foo/..",
			.ExpStr = "../",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../foo/../../bar",
			.ExpStr = "../../bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../foo/bar",
			.ExpStr = "../foo/bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../쿿/퀀/𘚟/../■",
			.ExpStr = "../쿿/퀀/■",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "./",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "././/./",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = ".//",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = ".////./.",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "./foo",
			.ExpStr = "foo",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "./foo/./bar",
			.ExpStr = "foo/bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/.",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/..",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/...",
			.ExpStr = "/...",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/../..",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/../../",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/..//",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/../test",
			.ExpStr = "/test",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/./",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/.//./",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//",
			.ExpStr = "//",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//.",
			.ExpStr = "//",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//..",
			.ExpStr = "//",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//../../",
			.ExpStr = "//",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//./foo/./bar",
			.ExpStr = "//foo/bar",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "///",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "///////",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//foo/bar",
			.ExpStr = "//foo/bar",
			.Prefix = &(size_t) { 2 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/../../bar",
			.ExpStr = "/bar",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar",
			.ExpStr = "/foo/bar",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar/",
			.ExpStr = "/foo/bar/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar/..",
			.ExpStr = "/foo/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar/../..",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar/../../..",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/foo/bar/./././///",
			.ExpStr = "/foo/bar/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/path///////to/////file",
			.ExpStr = "/path/to/file",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/path//to///file",
			.ExpStr = "/path/to/file",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/proc/sys",
			.ExpStr = "/proc/sys",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/test/../path",
			.ExpStr = "/path",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/test/./path/",
			.ExpStr = "/test/path/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/test/path/../../..",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/test/path/../../../..",
			.ExpStr = "/",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/쿿/퀀/𘚟/../■",
			.ExpStr = "/쿿/퀀/■",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "/쿿/퀀/𘚟/■",
			.ExpStr = "/쿿/퀀/𘚟/■",
			.Prefix = &(size_t) { 1 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/..",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/../../bar",
			.ExpStr = "../bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/../bar",
			.ExpStr = "bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar",
			.ExpStr = "foo/bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/",
			.ExpStr = "foo/bar/",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/.",
			.ExpStr = "foo/bar/",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/..",
			.ExpStr = "foo/",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../..",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../../",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../../..",
			.ExpStr = "..",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../../../..",
			.ExpStr = "../..",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../../tee/bar",
			.ExpStr = "tee/bar",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/../../tee/bar/..",
			.ExpStr = "tee/",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "foo/bar/./././///",
			.ExpStr = "foo/bar/",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "//foo/bar/./././///",
			.ExpStr = "//foo/bar/",
			.Prefix = NULL,
			.ExpRet = 0,
		},
		{
			.PathBuf = "path//to///file",
			.ExpStr = "path/to/file",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "쿿/퀀/𘚟/■",
			.ExpStr = "쿿/퀀/𘚟/■",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "a",
			.ExpStr = "a",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "../a",
			.ExpStr = "../a",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
		{
			.PathBuf = "a/..",
			.ExpStr = ".",
			.Prefix = &(size_t) { 0 },
			.ExpRet = 0,
		},
	};

	//+=====================================================================================================+
	//| _WIN32.                                                                                             |
	//+=====================================================================================================+
	#endif

	for (size_t Index = 0; Index < BIFROST_ARRLEN(TestArgs); Index += 1) {
		struct BifrostSlice Path = {
			.Ptr = TestArgs[Index].PathBuf,
			.Len = strlen(TestArgs[Index].PathBuf),
		};

		struct BifrostSlice Exp = {
			.Ptr = TestArgs[Index].ExpStr,
			.Len = strlen(TestArgs[Index].ExpStr),
		};

		(void)BifrostTestNormPath__(&String, Path, TestArgs[Index].Prefix, Exp, TestArgs[Index].ExpRet);
	}

	BifrostFree(String.Ptr, String.Cap, sizeof(*String.Ptr), BIFROST_MEM_ERASE);
	return EXIT_SUCCESS;
}
