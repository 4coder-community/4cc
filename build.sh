#!/bin/sh

set -e

# Make sure we are at the root of the project
cd "$(realpath "$(dirname "$0")")"

SRC_ROOT="$PWD/code"
CUSTOM_ROOT="$SRC_ROOT/custom"
BUILD_ROOT="$PWD/build"

# c++ is the default toolchain's compiler installed on the machine
CXX="${CXX:-c++}"
printf 'Compiling using: %s\n' "$("$CXX" --version | head -n 1)"

CFLAGS="-std=c++11 -fPIC -fpermissive -Wno-write-strings -Wno-comment -Wno-null-dereference -Wno-logical-op-parentheses -Wno-switch"
CFLAGS="$CFLAGS -I$SRC_ROOT -I$CUSTOM_ROOT"

if [ ! -d "$BUILD_ROOT" ]; then
    mkdir -p "$BUILD_ROOT"
fi

$CXX $CFLAGS $SRC_ROOT/4ed_build.cpp -g -o $BUILD_ROOT/build

"$BUILD_ROOT/build" $*
rm "$BUILD_ROOT/build"    2> /dev/null
rm "$BUILD_ROOT/one_time" 2> /dev/null
