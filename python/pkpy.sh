tcc="$(realpath ../C/tinycc/tcc) -B$(realpath ../c/tinycc)"
cmake="$(realpath ../Tools/cmake)"
make="$(realpath ../Tools/bmake/bmake)"

sudo rm -rf pocketpy
unzip pocketpy.zip

cd pocketpy

$cmake .
$make
