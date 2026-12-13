#pragma once

#include <cstddef>
#include <utility>

namespace ministl::step2 {

template <typename T> class unique_ptr {
public:
  unique_ptr() = default;
  unique_ptr(std::nullptr_t) {}
  explicit unique_ptr(T *p) : ptr_(p) {}
  ~unique_ptr() { delete ptr_; }

  // deleting copy because no sharing
  unique_ptr(const unique_ptr &) = delete;
  unique_ptr &operator=(const unique_ptr &) = delete;

  // take other's pointer and leave it empty
  unique_ptr(unique_ptr &&other) noexcept : ptr_(other.release()) {}

  // no self check needed, release() empties us first so reset() deletes nothing
  unique_ptr &operator=(unique_ptr &&other) noexcept {
    reset(other.release());
    return *this;
  }

  unique_ptr &operator=(std::nullptr_t) noexcept {
    reset();
    return *this;
  }

  // give up ownership, caller has to delete it now
  [[nodiscard]] T *release() noexcept { return std::exchange(ptr_, nullptr); }

  // put the new pointer in first, then delete the old one
  void reset(T *p = nullptr) noexcept {
    T *old = std::exchange(ptr_, p);
    delete old;
  }

  void swap(unique_ptr &other) noexcept { std::swap(ptr_, other.ptr_); }

  T *get() const { return ptr_; }
  T &operator*() const { return *ptr_; }
  T *operator->() const { return ptr_; }
  explicit operator bool() const { return ptr_ != nullptr; }

private:
  T *ptr_ = nullptr;
};

// same as unique_ptr<T>(new T(args...)) but without writing new
template <typename T, typename... Args>
unique_ptr<T> make_unique(Args &&...args) {
  return unique_ptr<T>(new T(std::forward<Args>(args)...));
}
} // namespace ministl::step2
