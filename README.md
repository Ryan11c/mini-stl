# ministl

My own implementation of the C++ standard library.

Currently implemented:
* unique_ptr
* shared_ptr
* weak_ptr
* working on vector
* working on unordered_map

## Build

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build