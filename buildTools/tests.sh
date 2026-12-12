cd ..
echo  -e "\n\e[36m=== Running Tests ===\e[0m"
echo  -e "\e[36m=== Preparing build Directory ===\e[0m\n"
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
        -DAETHER_TEST=ON \
        -DAETHER_MAIN=OFF .. 
echo -e "\n\e[36m=== Compilation ===\e[0m\n"
cmake --build .

cd tests
echo -e "\n\e[36m=== Execution ===\e[0m\n"
./tests_all