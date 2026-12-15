#pragma once

#include <cstddef>

namespace ministl::step1 {

template <typename T> class shared_ptr {
public:
  shared_ptr() = default;
  explicit shared_ptr(T *p) : ptr_(p), ref_(new std::size_t(1)) {}
  ~shared_ptr() { release(); }

  // copy constructor
  shared_ptr(const shared_ptr &other) {
    ptr_ = other.ptr_;
    ref_ = other.ref_;
    if (ref_) {
      (*ref_)++;
    }
  }
  // copy assignment
  shared_ptr &operator=(const shared_ptr &other) {
    if (this != &other) {
      release();
      ptr_ = other.ptr_;
      ref_ = other.ref_;
      if (ref_) {
        (*ref_)++;
      }
    }

    return *this;
  }

private:
  T *ptr_ = nullptr;
  std::size_t *ref_ = nullptr;

  // helper to release current pointer
  void release() {
    if (ref_) {
      (*ref_)--;
      if (*ref_ == 0) {
        delete ptr_;
        delete ref_;
      }
    }
    ptr_ = nullptr;
    ref_ = nullptr;
  }
};
} // namespace ministl::step1