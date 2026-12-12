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
cmake -DCMAKE_BUILD_TYPE=Debug .. 
echo -e "\n\e[36m=== Compilation ===\e[0m\n"
cmake --build .

cd src
echo -e "\n\e[36m=== Execution ===\e[0m\n"
./aether_daemon