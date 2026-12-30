#pragma once

#include <exception>
#include <memory>
#include <type_traits>
#include <utility>

namespace ministl::step1 {

struct nullopt_t {
  explicit constexpr nullopt_t(int) {}
};
inline constexpr nullopt_t nullopt{0};

class bad_optional_access : public std::exception {
public:
  const char *what() const noexcept override { return "optional is empty"; }
};

template <typename T> class optional {
public:
  using value_type = T;

  optional() noexcept {}
  optional(nullopt_t) noexcept {}

  optional(const T &value) {
    std::construct_at(&value_, value);
    has_value_ = true;
  }
  optional(T &&value) {
    std::construct_at(&value_, std::move(value));
    has_value_ = true;
  }

  optional(const optional &other) {
    if (other.has_value_) {
      has_value_ = true;
      std::construct_at(&value_, other.value_);
    }
  }

  optional(optional &&other) noexcept(std::is_nothrow_move_constructible_v<T>) {
    if (other.has_value_) {
      has_value_ = true;
      std::construct_at(&value_, std::move(other.value_));
    } 
  }

  optional &operator=(const optional &other) {
    if (has_value_ && other.has_value_) {
      value_ = other.value_;
    }
    else if(!has_value_ && other.has_value_) {
      std::construct_at(&value_, other.value_);
      has_value_ = true;
    }
    else if(has_value_ && !other.has_value_) {
      reset();
    }
    return *this;
  }
  optional &operator=(optional &&other) noexcept(
      std::is_nothrow_move_constructible_v<T> &&
      std::is_nothrow_move_assignable_v<T>) {
    if (has_value_ && other.has_value_) {
      value_ = std::move(other.value_);
    }
    else if(!has_value_ && other.has_value_) {
      std::construct_at(&value_, std::move(other.value_));
      has_value_ = true;
    }
    else if(has_value_ && !other.has_value_) {
      reset();
    }
    return *this;
  }

  optional &operator=(nullopt_t) noexcept {
    reset();
    return *this;
  }

  ~optional() { reset(); }

  void reset() noexcept {
    if (has_value_) {
      has_value_ = false;
      std::destroy_at(&value_);
    }
  }

  // replaces whatever is here with a T built from args
  template <typename... Args> T &emplace(Args &&...args) {
    if (has_value_) reset();

    std::construct_at(&value_, std::forward<Args>(args)...);
    has_value_ = true;
    return value_;
  }

  bool has_value() const noexcept { return has_value_; }
  explicit operator bool() const noexcept { return has_value_; }

  T &operator*() & noexcept { return value_; }
  const T &operator*() const & noexcept { return value_; }
  T &&operator*() && noexcept { return std::move(value_); }
  T *operator->() noexcept { return std::addressof(value_); }
  const T *operator->() const noexcept { return std::addressof(value_); }

  T &value() & { 
    if (!has_value_) throw bad_optional_access{};
    return value_;
  }
  const T &value() const & {
    if (!has_value_) throw bad_optional_access{};
    return value_;
  }
  T &&value() && { 
    if (!has_value_) throw bad_optional_access{};
    return std::move(value_);
  }

  // the value or fallback converted to T
  template <typename U> T value_or(U &&fallback) const & {
    if (has_value_) return value_;
    return static_cast<T>(std::forward<U>(fallback));
  }
  template <typename U> T value_or(U &&fallback) && {
    if (has_value_) return std::move(value_);
    return static_cast<T>(std::forward<U>(fallback));
  }

  void swap(optional &other) {
    if (has_value_ && other.has_value_) {
      using std::swap; // so T's own swap is used if it has one
      swap(value_, other.value_);
    }
    else if (has_value_ && !other.has_value_) {
      other.swap(*this); 
    }
    else if (!has_value_ && other.has_value_) {
      std::construct_at(&value_, std::move(other.value_));
      other.reset();
      has_value_ = true;
    }
  }
  friend void swap(optional &a, optional &b) { a.swap(b); }

private:
  // using union so that this is raw memory for T value_
  union {
    T value_;
  };
  bool has_value_ = false;
};

} // namespace ministl::step1
