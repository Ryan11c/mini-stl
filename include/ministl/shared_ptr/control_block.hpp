#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

#include "ministl/detail/control_block.hpp"

namespace ministl::step2 {

template <typename T> class shared_ptr {
public:
  shared_ptr() noexcept = default;
  shared_ptr(std::nullptr_t) noexcept {}

  // delete p if allocating the block throws
  template <typename Y>
    requires std::is_convertible_v<Y *, T *>
  explicit shared_ptr(Y *p) : ptr_(p) {
    try {
      cb_ = new cb::control_block_ptr<Y>(p);
    } catch (...) {
      delete p;
      throw;
    }
  }

  ~shared_ptr() { release(); }

  // copy constructor
  shared_ptr(const shared_ptr &other) noexcept
      : ptr_(other.ptr_), cb_(other.cb_) {
    if (cb_) {
      ++cb_->strong;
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
        cb_(std::exchange(other.cb_, nullptr)) {}

  // move assignment
  shared_ptr &operator=(shared_ptr &&other) noexcept {
    shared_ptr(std::move(other)).swap(*this);
    return *this;
  }

  // reset and swap
  void reset() noexcept { shared_ptr().swap(*this); }

  template <typename Y>
    requires std::is_convertible_v<Y *, T *>
  void reset(Y *p) {
    shared_ptr(p).swap(*this);
  }

  void swap(shared_ptr &other) noexcept {
    std::swap(ptr_, other.ptr_);
    std::swap(cb_, other.cb_);
  }

  T *get() const noexcept { return ptr_; }
  T *operator->() const noexcept { return ptr_; }
  T &operator*() const noexcept { return *ptr_; }
  explicit operator bool() const noexcept { return ptr_ != nullptr; }
  std::size_t use_count() const noexcept { return cb_ ? cb_->strong : 0; }

private:
  // ptr_ is what get() returns, cb_ owns the object and the count
  T *ptr_ = nullptr;
  cb::control_block *cb_ = nullptr;

  // helper to release current pointer
  void release() noexcept {
    if (cb_ && --cb_->strong == 0) {
      cb_->dispose();

      if (--cb_->weak == 0) {
        cb_->destroy();
      }
    }
    ptr_ = nullptr;
    cb_ = nullptr;
  }
};
} // namespace ministl::step2
