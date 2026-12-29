#!/usr/bin/env sh

DIR=$(dirname -- $(realpath -- $0))

ln -snf "$DIR/.vscode" .vscode
ln -snf "$DIR/.clang-format" .clang-format
ln -snf "$DIR/.clangd" .clangd
ln -snf "$DIR/CMakeLists.txt" CMakeLists.txt
ln -snf "$DIR/CMakePresets.json" CMakePresets.json

cmake --preset default

ln -snf build/debug/compile_commands.json compile_commands.json
