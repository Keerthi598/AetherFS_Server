set -euo pipefail
cd ..

echo -e "\n\e[36m=== Preparing build Directory ===\e[0m\n"

# Remove old files if it exists
if [ -d build ]; then
    rm -rf build
fi

# Create the folder
mkdir build

# Configure CMake for Release with -O3 and no sanitizers
cd build
echo -e "\n\e[36m=== CMake Configuration (Release, -O3) ===\e[0m\n"
cmake -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_FLAGS="-O3 -DNDEBUG" \
    ..

echo -e "\n\e[36m=== Compilation ===\e[0m\n"
cmake --build . --parallel

cd src
echo -e "\n\e[36m=== Execution ===\e[0m\n"
./aether_daemon