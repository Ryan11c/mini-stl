# ministl

My own implementation of the C++ standard library.

Currently implemented:
* unique_ptr
* shared_ptr
* weak_ptr
* vector
* working on unordered_map
* working on optional
* working on string

## Build

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build