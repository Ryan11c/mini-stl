#pragma once

#include <cstddef>
#include <utility>

namespace ministl::step1 {

template <typename T> class shared_ptr {
public:
  shared_ptr() noexcept = default;

  // delete p if allocating the count throws
  explicit shared_ptr(T *p) : ptr_(p) {
    try {
      ref_ = new std::size_t(1);
    } catch (...) {
      delete p;
      throw;
    }
  }

  ~shared_ptr() { release(); }

  // copy constructor
  shared_ptr(const shared_ptr &other) noexcept
      : ptr_(other.ptr_), ref_(other.ref_) {
    if (ref_) {
      ++(*ref_);
    }
  }

  // copy assignment, copy then swap so other is read before release
  shared_ptr &operator=(const shared_ptr &other) noexcept {
    shared_ptr(other).swap(*this);
    return *this;
  }

  // move constructor
  shared_ptr(shared_ptr &&other) noexcept
      : ptr_(std::exchange(other.ptr_, nullptr)),
        ref_(std::exchange(other.ref_, nullptr)) {}

  // move assignment
  shared_ptr &operator=(shared_ptr &&other) noexcept {
    shared_ptr(std::move(other)).swap(*this);
    return *this;
  }

  // reset and swap
  void reset() noexcept { shared_ptr().swap(*this); }
  void reset(T *p) { shared_ptr(p).swap(*this); }

  void swap(shared_ptr &other) noexcept {
    std::swap(ptr_, other.ptr_);
    std::swap(ref_, other.ref_);
  }

  T *get() const noexcept { return ptr_; }
  T *operator->() const noexcept { return ptr_; }
  T &operator*() const noexcept { return *ptr_; }
  explicit operator bool() const noexcept { return ptr_ != nullptr; }
  std::size_t use_count() const noexcept { return ref_ ? *ref_ : 0; }

private:
  T *ptr_ = nullptr;
  std::size_t *ref_ = nullptr;

  // helper to release current pointer
  void release() noexcept {
    if (ref_ && --(*ref_) == 0) {
      delete ptr_;
      delete ref_;
    }
    ptr_ = nullptr;
    ref_ = nullptr;
  }
};
} // namespace ministl::step1
