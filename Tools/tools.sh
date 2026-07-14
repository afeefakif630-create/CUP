#!/bin/bash
set -e

tcc="$(realpath ../c/tinycc/tcc) -B$(realpath ../c/tinycc)"

rm -rf bmake
unzip bmake.zip
cd bmake

sh configure CC="$tcc" 
$tcc -c -o getopt.o getopt.c
for f in make-bootstrap.sh make-bootstrap.sh.in; do
  while IFS= read -r line; do
    echo "${line//getopt/getopt.o}"
  done < "$f" > "$f.tmp" && mv "$f.tmp" "$f"
done

export MAKESYSPATH=$(pwd)/mk

sh ./make-bootstrap.sh 

cd ..

rm cmake
$tcc cmake.c -o cmake
