#!/usr/bin/env sh

DIR=$(dirname -- $(realpath -- $0))

ln -snf "$DIR/.vscode" .vscode
ln -snf "$DIR/.clang-format" .clang-format
ln -snf "$DIR/.clangd" .clangd
ln -snf "$DIR/CMakeLists.txt" CMakeLists.txt

cmake -B build/debug -G Ninja \
	-DCMAKE_C_COMPILER=clang \
	-DCMAKE_BUILD_TYPE=Debug \
	-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY

cmake -B build/release -G Ninja \
	-DCMAKE_C_COMPILER=clang \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY

ln -snf build/debug/compile_commands.json compile_commands.json
