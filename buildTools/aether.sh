set -euo pipefail
cd ..

echo  -e "\n\e[36m=== Preparing build Directory ===\e[0m\n"

# Remove old files if it exists
if [ -d build ]; then
    rm -r build
fi

# Create the folder
mkdir build

# Cmake into the build folder
cd build 
echo -e "\n\e[36m=== CMake Configuration ===\e[0m\n"
cmake -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" \
    -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined" \
    ..

echo -e "\n\e[36m=== Compilation ===\e[0m\n"
cmake --build .

cd src
echo -e "\n\e[36m=== Execution ===\e[0m\n"
ASAN_OPTIONS=halt_on_error=1:detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 ./aether_daemon
# ./aether_daemon



# #!/usr/bin/env bash

# echo -e "\n\e[36m=== Preparing build Directory ===\e[0m\n"

# # Remove old files if it exists
# if [ -d build ]; then
#     rm -rf build
# fi

# # Create the folder
# mkdir build

# # Configure CMake for Release with -O3 and no sanitizers
# cd build
# echo -e "\n\e[36m=== CMake Configuration (Release, -O3) ===\e[0m\n"
# cmake -DCMAKE_BUILD_TYPE=Release \
#     -DCMAKE_CXX_FLAGS="-O3 -DNDEBUG" \
#     ..

# echo -e "\n\e[36m=== Compilation ===\e[0m\n"
# cmake --build . --parallel

# cd src
# echo -e "\n\e[36m=== Execution ===\e[0m\n"
# ./aether_daemon