#pragma once

#include <compare>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

namespace ministl {

template <typename T> struct default_delete {
  constexpr default_delete() noexcept = default;

  template <typename U>
    requires std::is_convertible_v<U *, T *>
  constexpr default_delete(const default_delete<U> &) noexcept {}

  constexpr void operator()(T *p) const {
    // incomplete type would skip the destructor
    static_assert(sizeof(T) > 0, "can't delete an incomplete type");
    delete p;
  }
};

template <typename T> struct default_delete<T[]> {
  constexpr default_delete() noexcept = default;

  template <typename U>
    requires std::is_convertible_v<U (*)[], T (*)[]>
  constexpr default_delete(const default_delete<U[]> &) noexcept {}

  template <typename U>
    requires std::is_convertible_v<U (*)[], T (*)[]>
  constexpr void operator()(U *p) const {
    static_assert(sizeof(U) > 0, "can't delete an incomplete type");
    delete[] p;
  }
};

namespace detail {

// use D::pointer if it has one, else T*
template <typename T, typename D> struct pointer_type {
  using type = T *;
};

template <typename T, typename D>
  requires requires { typename std::remove_reference_t<D>::pointer; }
struct pointer_type<T, D> {
  using type = typename std::remove_reference_t<D>::pointer;
};

// function pointer deleter can't default to null
template <typename D>
inline constexpr bool default_deleter_ok =
    std::is_default_constructible_v<D> && !std::is_pointer_v<D>;

// ref deleter must match exactly
template <typename D, typename E>
inline constexpr bool deleter_convertible =
    std::is_reference_v<D> ? std::is_same_v<E, D> : std::is_convertible_v<E, D>;

} // namespace detail

template <typename T, typename D = default_delete<T>> class unique_ptr {
public:
  using pointer = typename detail::pointer_type<T, D>::type;
  using element_type = T;
  using deleter_type = D;

  constexpr unique_ptr() noexcept
    requires detail::default_deleter_ok<D>
      : ptr_(), deleter_() {}

  constexpr unique_ptr(std::nullptr_t) noexcept
    requires detail::default_deleter_ok<D>
      : unique_ptr() {}

  constexpr explicit unique_ptr(pointer p) noexcept
    requires detail::default_deleter_ok<D>
      : ptr_(p), deleter_() {}

  // deleter by value
  constexpr unique_ptr(pointer p, const D &d) noexcept
    requires(!std::is_reference_v<D> && std::is_copy_constructible_v<D>)
      : ptr_(p), deleter_(d) {}

  constexpr unique_ptr(pointer p, D &&d) noexcept
    requires(!std::is_reference_v<D> && std::is_move_constructible_v<D>)
      : ptr_(p), deleter_(std::move(d)) {}

  // deleter by reference, no temporaries
  constexpr unique_ptr(pointer p, D d) noexcept
    requires std::is_lvalue_reference_v<D>
      : ptr_(p), deleter_(d) {}

  unique_ptr(pointer, std::remove_reference_t<D> &&)
    requires std::is_lvalue_reference_v<D>
  = delete;

  constexpr unique_ptr(unique_ptr &&u) noexcept
    requires std::is_move_constructible_v<D>
      : ptr_(u.release()), deleter_(std::forward<D>(u.get_deleter())) {}

  // unique_ptr<Derived> -> unique_ptr<Base>
  template <typename U, typename E>
    requires(std::is_convertible_v<typename unique_ptr<U, E>::pointer,
                                   pointer> &&
             !std::is_array_v<U> && detail::deleter_convertible<D, E>)
  constexpr unique_ptr(unique_ptr<U, E> &&u) noexcept
      : ptr_(u.release()), deleter_(std::forward<E>(u.get_deleter())) {}

  // deleting copy because no sharing
  unique_ptr(const unique_ptr &) = delete;
  unique_ptr &operator=(const unique_ptr &) = delete;

  constexpr ~unique_ptr() {
    if (ptr_ != pointer())
      get_deleter()(ptr_);
  }

  constexpr unique_ptr &operator=(unique_ptr &&u) noexcept
    requires std::is_move_assignable_v<D>
  {
    reset(u.release());
    deleter_ = std::forward<D>(u.get_deleter());
    return *this;
  }

  template <typename U, typename E>
    requires(
        std::is_convertible_v<typename unique_ptr<U, E>::pointer, pointer> &&
        !std::is_array_v<U> && std::is_assignable_v<D &, E &&>)
  constexpr unique_ptr &operator=(unique_ptr<U, E> &&u) noexcept {
    reset(u.release());
    deleter_ = std::forward<E>(u.get_deleter());
    return *this;
  }

  constexpr unique_ptr &operator=(std::nullptr_t) noexcept {
    reset();
    return *this;
  }

  constexpr std::add_lvalue_reference_t<T> operator*() const
      noexcept(noexcept(*std::declval<pointer>())) {
    return *ptr_;
  }

  constexpr pointer operator->() const noexcept { return ptr_; }
  constexpr pointer get() const noexcept { return ptr_; }
  constexpr D &get_deleter() noexcept { return deleter_; }
  constexpr const D &get_deleter() const noexcept { return deleter_; }
  constexpr explicit operator bool() const noexcept {
    return ptr_ != pointer();
  }

  [[nodiscard]] constexpr pointer release() noexcept {
    return std::exchange(ptr_, pointer());
  }

  constexpr void reset(pointer p = pointer()) noexcept {
    pointer old = std::exchange(ptr_, p);
    if (old != pointer())
      get_deleter()(old);
  }

  constexpr void swap(unique_ptr &u) noexcept {
    using std::swap; // lets custom swap be found
    swap(ptr_, u.ptr_);
    swap(deleter_, u.deleter_);
  }

private:
  pointer ptr_;
  [[no_unique_address]] D deleter_;
};

template <typename T, typename D> class unique_ptr<T[], D> {
public:
  using pointer = typename detail::pointer_type<T, D>::type;
  using element_type = T;
  using deleter_type = D;

private:
  // no Derived* into Base[], more const is ok
  template <typename U>
  static constexpr bool compatible_pointer =
      std::is_same_v<U, pointer> || std::is_same_v<U, std::nullptr_t> ||
      (std::is_same_v<pointer, element_type *> && std::is_pointer_v<U> &&
       std::is_convertible_v<std::remove_pointer_t<U> (*)[],
                             element_type (*)[]>);

  template <typename U, typename E>
  static constexpr bool compatible_unique_ptr =
      std::is_array_v<U> && std::is_same_v<pointer, element_type *> &&
      std::is_same_v<typename unique_ptr<U, E>::pointer,
                     typename unique_ptr<U, E>::element_type *> &&
      std::is_convertible_v<typename unique_ptr<U, E>::element_type (*)[],
                            element_type (*)[]>;

public:
  constexpr unique_ptr() noexcept
    requires detail::default_deleter_ok<D>
      : ptr_(), deleter_() {}

  constexpr unique_ptr(std::nullptr_t) noexcept
    requires detail::default_deleter_ok<D>
      : unique_ptr() {}

  template <typename U>
    requires(detail::default_deleter_ok<D> && compatible_pointer<U>)
  constexpr explicit unique_ptr(U p) noexcept : ptr_(p), deleter_() {}

  template <typename U>
    requires(compatible_pointer<U> && !std::is_reference_v<D> &&
             std::is_copy_constructible_v<D>)
  constexpr unique_ptr(U p, const D &d) noexcept : ptr_(p), deleter_(d) {}

  template <typename U>
    requires(compatible_pointer<U> && !std::is_reference_v<D> &&
             std::is_move_constructible_v<D>)
  constexpr unique_ptr(U p, D &&d) noexcept : ptr_(p), deleter_(std::move(d)) {}

  template <typename U>
    requires(compatible_pointer<U> && std::is_lvalue_reference_v<D>)
  constexpr unique_ptr(U p, D d) noexcept : ptr_(p), deleter_(d) {}

  template <typename U>
    requires(compatible_pointer<U> && std::is_lvalue_reference_v<D>)
  unique_ptr(U, std::remove_reference_t<D> &&) = delete;

  constexpr unique_ptr(unique_ptr &&u) noexcept
    requires std::is_move_constructible_v<D>
      : ptr_(u.release()), deleter_(std::forward<D>(u.get_deleter())) {}

  template <typename U, typename E>
    requires(compatible_unique_ptr<U, E> && detail::deleter_convertible<D, E>)
  constexpr unique_ptr(unique_ptr<U, E> &&u) noexcept
      : ptr_(u.release()), deleter_(std::forward<E>(u.get_deleter())) {}

  unique_ptr(const unique_ptr &) = delete;
  unique_ptr &operator=(const unique_ptr &) = delete;

  constexpr ~unique_ptr() {
    if (ptr_ != pointer())
      get_deleter()(ptr_);
  }

  constexpr unique_ptr &operator=(unique_ptr &&u) noexcept
    requires std::is_move_assignable_v<D>
  {
    reset(u.release());
    deleter_ = std::forward<D>(u.get_deleter());
    return *this;
  }

  template <typename U, typename E>
    requires(compatible_unique_ptr<U, E> && std::is_assignable_v<D &, E &&>)
  constexpr unique_ptr &operator=(unique_ptr<U, E> &&u) noexcept {
    reset(u.release());
    deleter_ = std::forward<E>(u.get_deleter());
    return *this;
  }

  constexpr unique_ptr &operator=(std::nullptr_t) noexcept {
    reset();
    return *this;
  }

  constexpr T &operator[](std::size_t i) const { return ptr_[i]; }
  constexpr pointer get() const noexcept { return ptr_; }
  constexpr D &get_deleter() noexcept { return deleter_; }
  constexpr const D &get_deleter() const noexcept { return deleter_; }
  constexpr explicit operator bool() const noexcept {
    return ptr_ != pointer();
  }

  [[nodiscard]] constexpr pointer release() noexcept {
    return std::exchange(ptr_, pointer());
  }

  template <typename U>
    requires compatible_pointer<U>
  constexpr void reset(U p) noexcept {
    pointer old = std::exchange(ptr_, p);
    if (old != pointer())
      get_deleter()(old);
  }

  constexpr void reset(std::nullptr_t = nullptr) noexcept { reset(pointer()); }

  constexpr void swap(unique_ptr &u) noexcept {
    using std::swap;
    swap(ptr_, u.ptr_);
    swap(deleter_, u.deleter_);
  }

private:
  pointer ptr_;
  [[no_unique_address]] D deleter_;
};

template <typename T, typename... Args>
  requires(!std::is_array_v<T>)
constexpr unique_ptr<T> make_unique(Args &&...args) {
  return unique_ptr<T>(new T(std::forward<Args>(args)...));
}

template <typename T>
  requires std::is_unbounded_array_v<T>
constexpr unique_ptr<T> make_unique(std::size_t n) {
  return unique_ptr<T>(new std::remove_extent_t<T>[n]());
}

// no make_unique<int[5]>, use int[] instead
template <typename T, typename... Args>
  requires std::is_bounded_array_v<T>
void make_unique(Args &&...) = delete;

// same but not zeroed
template <typename T>
  requires(!std::is_array_v<T>)
constexpr unique_ptr<T> make_unique_for_overwrite() {
  return unique_ptr<T>(new T);
}

template <typename T>
  requires std::is_unbounded_array_v<T>
constexpr unique_ptr<T> make_unique_for_overwrite(std::size_t n) {
  return unique_ptr<T>(new std::remove_extent_t<T>[n]);
}

template <typename T, typename... Args>
  requires std::is_bounded_array_v<T>
void make_unique_for_overwrite(Args &&...) = delete;

template <typename T, typename D>
  requires std::is_swappable_v<D>
constexpr void swap(unique_ptr<T, D> &x, unique_ptr<T, D> &y) noexcept {
  x.swap(y);
}

// C++20 makes the rest from == and <=>
template <typename T1, typename D1, typename T2, typename D2>
constexpr bool operator==(const unique_ptr<T1, D1> &x,
                          const unique_ptr<T2, D2> &y) {
  return x.get() == y.get();
}

// < on unrelated pointers isn't safe
template <typename T1, typename D1, typename T2, typename D2>
  requires std::three_way_comparable_with<typename unique_ptr<T1, D1>::pointer,
                                          typename unique_ptr<T2, D2>::pointer>
constexpr std::compare_three_way_result_t<typename unique_ptr<T1, D1>::pointer,
                                          typename unique_ptr<T2, D2>::pointer>
operator<=>(const unique_ptr<T1, D1> &x, const unique_ptr<T2, D2> &y) {
  return std::compare_three_way{}(x.get(), y.get());
}

template <typename T, typename D>
constexpr bool operator==(const unique_ptr<T, D> &x, std::nullptr_t) noexcept {
  return !x;
}

template <typename T, typename D>
  requires std::three_way_comparable<typename unique_ptr<T, D>::pointer>
constexpr std::compare_three_way_result_t<typename unique_ptr<T, D>::pointer>
operator<=>(const unique_ptr<T, D> &x, std::nullptr_t) {
  using P = typename unique_ptr<T, D>::pointer;
  return std::compare_three_way{}(x.get(), static_cast<P>(nullptr));
}
} // namespace ministl

// so it works in unordered_set/map
namespace std {
template <typename T, typename D> struct hash<ministl::unique_ptr<T, D>> {
  std::size_t operator()(const ministl::unique_ptr<T, D> &p) const {
    return std::hash<typename ministl::unique_ptr<T, D>::pointer>{}(p.get());
  }
};
} // namespace std
