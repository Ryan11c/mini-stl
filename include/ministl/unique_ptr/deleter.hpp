#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

namespace ministl::step3 {

// default is just delete
template <typename T> struct default_delete {
  default_delete() = default;

  // so Derived deleter works for Base
  template <typename U>
    requires std::is_convertible_v<U *, T *>
  default_delete(const default_delete<U> &) {}

  void operator()(T *p) const { delete p; }
};

// D runs instead of delete, e.g. fclose
template <typename T, typename D = default_delete<T>> class unique_ptr {
public:
  unique_ptr() = default;
  unique_ptr(std::nullptr_t) {}
  explicit unique_ptr(T *p) : ptr_(p) {}
  unique_ptr(T *p, D d) : ptr_(p), deleter_(std::move(d)) {}

  // custom deleter might not handle null
  ~unique_ptr() {
    if (ptr_)
      deleter_(ptr_);
  }

  // deleting copy because no sharing
  unique_ptr(const unique_ptr &) = delete;
  unique_ptr &operator=(const unique_ptr &) = delete;

  // move the deleter too
  unique_ptr(unique_ptr &&other) noexcept
      : ptr_(other.release()), deleter_(std::move(other.deleter_)) {}

  unique_ptr &operator=(unique_ptr &&other) noexcept {
    reset(other.release());
    deleter_ = std::move(other.deleter_);
    return *this;
  }

  // unique_ptr<Derived> -> unique_ptr<Base>
  template <typename U, typename E>
    requires(std::is_convertible_v<U *, T *> && std::is_convertible_v<E, D>)
  unique_ptr(unique_ptr<U, E> &&other) noexcept
      : ptr_(other.release()), deleter_(std::move(other.get_deleter())) {}

  template <typename U, typename E>
    requires(std::is_convertible_v<U *, T *> && std::is_assignable_v<D &, E>)
  unique_ptr &operator=(unique_ptr<U, E> &&other) noexcept {
    reset(other.release());
    deleter_ = std::move(other.get_deleter());
    return *this;
  }

  unique_ptr &operator=(std::nullptr_t) noexcept {
    reset();
    return *this;
  }

  [[nodiscard]] T *release() noexcept { return std::exchange(ptr_, nullptr); }

  void reset(T *p = nullptr) noexcept {
    T *old = std::exchange(ptr_, p);
    if (old)
      deleter_(old);
  }

  void swap(unique_ptr &other) noexcept {
    std::swap(ptr_, other.ptr_);
    std::swap(deleter_, other.deleter_);
  }

  T *get() const { return ptr_; }
  D &get_deleter() { return deleter_; }
  const D &get_deleter() const { return deleter_; }
  T &operator*() const { return *ptr_; }
  T *operator->() const { return ptr_; }
  explicit operator bool() const { return ptr_ != nullptr; }

private:
  T *ptr_ = nullptr;
  // empty deleter takes 0 bytes
  [[no_unique_address]] D deleter_{};
};

template <typename T, typename... Args>
unique_ptr<T> make_unique(Args &&...args) {
  return unique_ptr<T>(new T(std::forward<Args>(args)...));
}
} // namespace ministl::step3
