#!/usr/bin/env sh

DIR=$(dirname -- $(realpath -- $0))

ln -snf "$DIR/.clang-format" .clang-format
ln -snf "$DIR/.clangd" .clangd
ln -snf "$DIR/../.vscode" .vscode

bear -- "$DIR/build.sh" --platform=linux
