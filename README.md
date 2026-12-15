# ministl

My own implementation of the C++ standard library.

Currently implemented:
* unique_ptr
* vector
* working on shared_ptr

## Build

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build