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

struct Path {
	const char *StrPtr;
	size_t StrLen;
};

static int BifrostTestNormalizePath__(struct BifrostString *Source, struct Path Path, size_t *Prefix, struct Path Exp, int ExpRet) {
	size_t PrefixLen = 0;
	int RetVal = BifrostNormalizePath(Path.StrPtr, Path.StrLen, (Prefix == NULL) ? NULL : &PrefixLen, &Source->StrPtr, &Source->StrLen, &Source->StrCap);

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
			Path.StrPtr, Path.StrLen, -ExpRet, BifrostStrError(-ExpRet), -RetVal, BifrostStrError(-RetVal)
		);
		return -1;
	}

	if (strcmp(Source->StrPtr, Exp.StrPtr) != 0 || Source->StrLen != Exp.StrLen || (Prefix != NULL && *Prefix != PrefixLen)) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: PathBuf: '%s', PathLen '%zu'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"StrPtr: '%s', StrLen: '%zu', PrefixLen: '%zu'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"StrPtr: '%s', StrLen: '%zu', PrefixLen: '%zu'\n\n",
			Path.StrPtr, Path.StrLen, Exp.StrPtr, Exp.StrLen, (Prefix == NULL) ? 0 : *Prefix, Source->StrPtr, Source->StrLen, PrefixLen
		);
		return -1;
	}

	(void)fprintf(
		stderr,
		"[+] TEST PASSED: PathBuf: '%s', PathLen: '%zu' -> StrPtr: '%s', StrLen: '%zu'\n",
		Path.StrPtr, Path.StrLen, Source->StrPtr, Source->StrLen
	);
	return 0;
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostNormalizePath() tests.                                                                         |\n"
		"+===============================================================================================================+\n"
	);

	struct BifrostString Source = { 0 };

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
	};

	//+=====================================================================================================+
	//| _WIN32.                                                                                             |
	//+=====================================================================================================+
	#endif

	for (size_t Index = 0; Index < BIFROST_ARRAY_SIZE(TestArgs); Index += 1) {
		struct Path Path = {
			.StrPtr = TestArgs[Index].PathBuf,
			.StrLen = strlen(TestArgs[Index].PathBuf),
		};

		struct Path Exp = {
			.StrPtr = TestArgs[Index].ExpStr,
			.StrLen = strlen(TestArgs[Index].ExpStr),
		};

		(void)BifrostTestNormalizePath__(&Source, Path, TestArgs[Index].Prefix, Exp, TestArgs[Index].ExpRet);
	}

	BifrostFree((void **)&Source.StrPtr, Source.StrCap, sizeof(*Source.StrPtr), BIFROST_MEM_ZERO_RANGE);
	return EXIT_SUCCESS;
}
