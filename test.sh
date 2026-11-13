mkdir build;
cd build;
cmake .. && cmake --build .;
cd ..;
ctest --test-dir build --output-on-failure;