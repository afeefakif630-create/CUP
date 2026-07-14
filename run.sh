#!/bin/bash

case "$(uname -s)" in
    Linux)
        LIB_EXTENSION=".so"
        ;;
    Darwin)
        LIB_EXTENSION=".dylib"
        ;;
    CYGWIN*|MINGW*|MSYS*)
        LIB_EXTENSION=".dll"
        ;;
    *)
        echo "Unknown OS: $(uname -s)"
        LIB_EXTENSION=""
        ;;
esac

cd c
sudo sh tcc.sh 
tcc="$(realpath ./tinycc/tcc) -B$(realpath ./tinycc)"
cd ..

cd Tools
Sh tools.sh
cd ..
cd python
sudo sh py.sh
cd .. 

./c/tinycc/tcc -B./c/tinycc -o test main.c
