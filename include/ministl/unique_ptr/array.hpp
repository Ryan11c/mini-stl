#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

namespace ministl::step4 {

template <typename T> struct default_delete {
  default_delete() = default;

  template <typename U>
    requires std::is_convertible_v<U *, T *>
  default_delete(const default_delete<U> &) {}

  void operator()(T *p) const { delete p; }
};

// arrays need delete[]
template <typename T> struct default_delete<T[]> {
  void operator()(T *p) const { delete[] p; }
};

// same as deleter.hpp
template <typename T, typename D = default_delete<T>> class unique_ptr {
public:
  unique_ptr() = default;
  unique_ptr(std::nullptr_t) {}
  explicit unique_ptr(T *p) : ptr_(p) {}
  unique_ptr(T *p, D d) : ptr_(p), deleter_(std::move(d)) {}

  ~unique_ptr() {
    if (ptr_)
      deleter_(ptr_);
  }

  unique_ptr(const unique_ptr &) = delete;
  unique_ptr &operator=(const unique_ptr &) = delete;

  unique_ptr(unique_ptr &&other) noexcept
      : ptr_(other.release()), deleter_(std::move(other.deleter_)) {}

  unique_ptr &operator=(unique_ptr &&other) noexcept {
    reset(other.release());
    deleter_ = std::move(other.deleter_);
    return *this;
  }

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
  [[no_unique_address]] D deleter_{};
};

// array version, [] instead of * and ->
template <typename T, typename D> class unique_ptr<T[], D> {
public:
  unique_ptr() = default;
  unique_ptr(std::nullptr_t) {}
  explicit unique_ptr(T *p) : ptr_(p) {}
  unique_ptr(T *p, D d) : ptr_(p), deleter_(std::move(d)) {}

  // no Derived[] into Base[], indexing would break
  template <typename U> explicit unique_ptr(U *) = delete;

  ~unique_ptr() {
    if (ptr_)
      deleter_(ptr_);
  }

  unique_ptr(const unique_ptr &) = delete;
  unique_ptr &operator=(const unique_ptr &) = delete;

  unique_ptr(unique_ptr &&other) noexcept
      : ptr_(other.release()), deleter_(std::move(other.deleter_)) {}

  unique_ptr &operator=(unique_ptr &&other) noexcept {
    reset(other.release());
    deleter_ = std::move(other.deleter_);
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
  T &operator[](std::size_t i) const { return ptr_[i]; }
  explicit operator bool() const { return ptr_ != nullptr; }

private:
  T *ptr_ = nullptr;
  [[no_unique_address]] D deleter_{};
};

// make_unique<Foo>(args...)
template <typename T, typename... Args>
  requires(!std::is_array_v<T>)
unique_ptr<T> make_unique(Args &&...args) {
  return unique_ptr<T>(new T(std::forward<Args>(args)...));
}

// make_unique<int[]>(n), zeroed
template <typename T>
  requires std::is_unbounded_array_v<T>
unique_ptr<T> make_unique(std::size_t n) {
  return unique_ptr<T>(new std::remove_extent_t<T>[n]());
}
} // namespace ministl::step4
