#!/bin/sh
#+--------------------------------------------------------------------------------------------------------------+
#| Copyright (C) 2025 Kolade Ayomide                                                                            |
#+--------------------------------------------------------------------------------------------------------------+
#| This file is part of libbifrost: <https://codeberg.org/lanre/bifrost/>.                                      |
#+--------------------------------------------------------------------------------------------------------------+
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
#+--------------------------------------------------------------------------------------------------------------+

#+--------------------------------------------------------------------------------------------------------------+
#| Save the current directory.                                                                                  |
#+--------------------------------------------------------------------------------------------------------------+
CURRENT="$PWD"

#+--------------------------------------------------------------------------------------------------------------+
#| Set script name.                                                                                             |
#+--------------------------------------------------------------------------------------------------------------+
SCRIPT_NAME="${0##*/}"

#+--------------------------------------------------------------------------------------------------------------+
#| Set script directory.                                                                                        |
#+--------------------------------------------------------------------------------------------------------------+
SCRIPT_DIRECTORY="${0%/*}"

#+--------------------------------------------------------------------------------------------------------------+
#| Set help message.                                                                                            |
#+--------------------------------------------------------------------------------------------------------------+
HELP="$SCRIPT_NAME - Build script for bifrost

Usage:
    $SCRIPT_NAME OPTION

Options:
    --debug
          Build libbifrost as a static library with debug symbols enabled.

    --help
          Display this help message and exit.

    --release
          Build libbifrost as a static library in release mode. i.e, with the -DNDEBUG flag enabled.

You can report bugs by opening a new issue at <https://codeberg.org/lanre/bifrost/>."

#+--------------------------------------------------------------------------------------------------------------+
#| Print formatted error messages.                                                                              |
#+--------------------------------------------------------------------------------------------------------------+
print_error() {
	if [ -t 2 ]; then
		printf "\033[1;31merror:\033[00m %s \n" "$@" >&2
		exit 1
	else
		printf "error: %s\n" "$@" >&2
		exit 1
	fi
}

#+--------------------------------------------------------------------------------------------------------------+
#| Set build flags.                                                                                             |
#+--------------------------------------------------------------------------------------------------------------+
AR="ar"
ARFLAGS="rcs"
CFLAGS="-std=c99
	-pedantic-errors
	-Wall
	-Wcast-align
	-Wconversion
	-Werror
	-Wextra
	-Winline
	-Wmissing-braces
	-Wmissing-declarations
	-Wmissing-prototypes
	-Wold-style-definition
	-Wpedantic
	-Wpointer-arith
	-Wredundant-decls
	-Wshadow
	-Wstrict-aliasing
	-Wstrict-prototypes
	-Wuninitialized
	-Wunreachable-code
	-Wunused-macros
	-Wunused-result
	-Wwrite-strings"

if [ -z "$TOOLCHAIN" ]; then
	print_error "missing TOOLCHAIN environment variable"
fi

#+--------------------------------------------------------------------------------------------------------------+
#| Check for missing dependencies.                                                                              |
#+--------------------------------------------------------------------------------------------------------------+
check_dependencies() {
	for deps in "mkdir" "ar"; do
		if [ ! "$(which "$deps")" ]; then
			print_error "Missing dependency '$deps'"
		fi
	done
}

#+--------------------------------------------------------------------------------------------------------------+
#| Build bifrost as a static library.                                                                           |
#+--------------------------------------------------------------------------------------------------------------+
build_lib() {
	mkdir -p "build" 2>/dev/null || print_error "failed to create directory 'build'";

	if [ "$DEBUG" -eq 0 ]; then
		CFLAGS="$CFLAGS -DNDEBUG"
	fi

	for file in src/*.c; do
		object="${file##*/}"
		$TOOLCHAIN $CFLAGS -I include -c "$file" -o "build/${object%.c}.o" || exit 1
	done

	$AR $ARFLAGS build/libbifrost.a build/*.o || exit 1
}

#+--------------------------------------------------------------------------------------------------------------+
#| Build and run tests.                                                                                         |
#+--------------------------------------------------------------------------------------------------------------+
build_test() {
	mkdir -p "bin" 2>/dev/null || print_error "failed to create directory 'bin'";
	build_lib;

	# Build test / testrunner binary.
	$TOOLCHAIN $CFLAGS -I include test/src/main.c -o bin/bifrost_testrunner build/libbifrost.a || exit 1
	return 0;
}

#+--------------------------------------------------------------------------------------------------------------+
#| Parse command line arguments.                                                                                |
#+--------------------------------------------------------------------------------------------------------------+
check_input_option() {
	for primary_options in "$@"; do
		case "$primary_options" in
			--debug)
				check_dependencies

				cd "$SCRIPT_DIRECTORY" || exit 1
				DEBUG=1; build_lib;

				cd "$CURRENT" || exit 1
				exit 0
			;;
			--help)
				echo "$HELP"; exit 0
			;;
			--lint)
				if [ ! "$(which "cppcheck")" ]; then
					print_error "Missing dependency 'cppcheck'"
				fi

				cppcheck --std=c99 --check-level=exhaustive include/* src/* test/*
				exit 0
			;;
			--release)
				check_dependencies

				cd "$SCRIPT_DIRECTORY" || exit 1
				DEBUG=0; build_lib;

				cd "$CURRENT" || exit 1
				exit 0
			;;
			--test)
				check_dependencies

				cd "$SCRIPT_DIRECTORY" || exit 1
				DEBUG=1; build_test; ./bin/bifrost_testrunner; rm -r test/test-main.c 2>/dev/null;

				cd "$CURRENT" || exit 1
				exit 0
			;;
			--valgrind-test)
				if [ ! "$(which "valgrind")" ]; then
					print_error "Missing dependency 'valgrind'"
				fi

				cd "$SCRIPT_DIRECTORY" || exit 1
				DEBUG=1; build_test;

				valgrind --show-leak-kinds=all --track-origins=yes --leak-check=full ./bin/bifrost_testrunner
				rm -r test/test-main.c 2>/dev/null;

				cd "$CURRENT" || exit 1
				exit 0
			;;
			*)
				if [ "$primary_options" = "$0" ]; then
					shift
				fi

				print_error "Unrecognized option \`${primary_options}'"
			;;
		esac
	done
}

#+--------------------------------------------------------------------------------------------------------------+
#| Main.                                                                                                        |
#+--------------------------------------------------------------------------------------------------------------+
if [ $# -eq 0 ]; then
	print_error "Missing command line options"
fi

check_input_option "$@"
