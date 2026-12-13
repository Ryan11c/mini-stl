# ministl

My own implementation of the C++ standard library.

Currently only implemented unique_ptr, excited to implement more!

## Build

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build