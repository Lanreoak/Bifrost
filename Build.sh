#!/bin/sh
#+==============================================================================================================+
#| Copyright (C) 2025-2026 Kolade Ayomide                                                                       |
#+==============================================================================================================+
#| This file is part of Bifrost: <https://codeberg.org/Lanre/Bifrost/>.                                         |
#+==============================================================================================================+
#| This program is free software: you can redistribute it and / or modify it under the terms of the GNU         |
#| General Public License as published by the Free Software Foundation, either version 3 of the License,        |
#| or (at your option) any later version.                                                                       |
#|                                                                                                              |
#| This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even       |
#| the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public      |
#| License for more details.                                                                                    |
#|                                                                                                              |
#| You should have received a copy of the GNU General Public License along with this program. If not, see       |
#| <https://www.gnu.org/licenses/>.                                                                             |
#+==============================================================================================================+

BUILD_DIR="Build";

COMPILER="/bin/gcc";
# COMPILER="/bin/x86_64-w64-mingw32-gcc";
# COMPILER="/bin/aarch64-linux-android/aarch64-linux-android35-clang";

mkdir -p "$BUILD_DIR" || exit 1;

for File in Source/*.c; do
	Object="${File##*/}";
	"$COMPILER" -Wall -Wextra -O3 -std=c99 -c -DNDEBUG "$File" -I Include -o "$BUILD_DIR/${Object%.c}.o" || exit 1;
done

ar rcs "$BUILD_DIR/libBifrost.a" "$BUILD_DIR"/*.o && rm "$BUILD_DIR"/*.o;
