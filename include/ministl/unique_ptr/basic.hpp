#pragma once

namespace ministl::step1 {

template <typename T> class unique_ptr {
public:
  unique_ptr() = default;
  explicit unique_ptr(T *p) : ptr_(p) {}
  ~unique_ptr() { delete ptr_; }

  // deleting copy because no sharing
  unique_ptr(const unique_ptr &) = delete;
  unique_ptr &operator=(const unique_ptr &) = delete;

  // move is valid
  unique_ptr(unique_ptr &&other) noexcept : ptr_(other.ptr_) {
    other.ptr_ = nullptr;
  }

  unique_ptr &operator=(unique_ptr &&other) noexcept {
    if (this != &other) {
      delete ptr_;
      ptr_ = other.ptr_;
      other.ptr_ = nullptr;
    }
    return *this;
  }

  T *get() const { return ptr_; }
  T &operator*() const { return *ptr_; }
  T *operator->() const { return ptr_; }
  explicit operator bool() const { return ptr_ != nullptr; }

private:
  T *ptr_ = nullptr;
};
} // namespace ministl::step1