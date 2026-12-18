#pragma once

#include <cstddef>
#include <type_traits>
#include <typeinfo>
#include <utility>

#include "ministl/detail/control_block.hpp"

namespace ministl::step3 {

// default is just delete
template <typename T> struct default_delete {
  void operator()(T *p) const noexcept { delete p; }
};

template <typename T> class shared_ptr;

template <typename D, typename T>
D *get_deleter(const shared_ptr<T> &p) noexcept;

// D runs instead of delete, e.g. fclose
template <typename T> class shared_ptr {
public:
  shared_ptr() noexcept = default;
  shared_ptr(std::nullptr_t) noexcept {}

  // plain pointer is just a custom deleter that calls delete
  template <typename Y>
    requires std::is_convertible_v<Y *, T *>
  explicit shared_ptr(Y *p) : shared_ptr(p, default_delete<Y>{}) {}

  // run d on p if allocating the block throws
  template <typename Y, typename D>
    requires(std::is_convertible_v<Y *, T *> && std::is_invocable_v<D &, Y *>)
  shared_ptr(Y *p, D d) : ptr_(p) {
    try {
      cb_ = new cb::control_block_deleter<Y, D>(p, std::move(d));
    } catch (...) {
      d(p);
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

  template <typename Y, typename D>
    requires(std::is_convertible_v<Y *, T *> && std::is_invocable_v<D &, Y *>)
  void reset(Y *p, D d) {
    shared_ptr(p, std::move(d)).swap(*this);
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

  template <typename D, typename U>
  friend D *get_deleter(const shared_ptr<U> &p) noexcept;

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

// nullptr if empty or if the deleter isn't a D
template <typename D, typename T>
D *get_deleter(const shared_ptr<T> &p) noexcept {
  return p.cb_ ? static_cast<D *>(p.cb_->get_deleter(typeid(D))) : nullptr;
}
} // namespace ministl::step3
