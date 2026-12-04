#!/usr/bin/env bash

git clone https://github.com/randy408/libspng.git
mkdir -p src/external
cp -r libspng/spng src/external/
rm -rf libspng
gcc -c src/external/spng/spng.c -o src/external/spng/spng.o
