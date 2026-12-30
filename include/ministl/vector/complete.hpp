#pragma once

#include <algorithm>
#include <compare>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <utility>

namespace ministl {

// the finished vector: std::vector's constructors, emplace anywhere,
// shrink_to_fit and comparisons

template <typename T> class vector {
public:
  using value_type = T;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using reference = T &;
  using const_reference = const T &;
  using iterator = T *;
  using const_iterator = const T *;

  vector() = default;

  explicit vector(std::size_t n) : vector() { resize(n); }
  vector(std::size_t n, const T &value) : vector() { resize(n, value); }

  // input_iterator keeps vector<int>(3, 5) from picking this one
  template <std::input_iterator It> vector(It first, It last) : vector() {
    if constexpr (std::forward_iterator<It>) {
      reserve(static_cast<std::size_t>(std::distance(first, last)));
    }
    for (; first != last; ++first) {
      emplace_back(*first);
    }
  }

  // vector<int> v{1, 2, 3}
  vector(std::initializer_list<T> list) : vector(list.begin(), list.end()) {}

  // size_ counts what's built so if one throws we only destroy those
  vector(const vector &other)
      : capacity_(other.size_), data_(allocate(other.size_)) {
    try {
      for (; size_ < other.size_; size_++) {
        std::construct_at(data_ + size_, other.data_[size_]);
      }
    } catch (...) {
      destroy_all();
      deallocate(data_);
      throw;
    }
  }
  // replace this object resource with other
  vector &operator=(const vector &other) {
    if (this != &other) {
      vector temp(other); // if this throws we're untouched
      swap(temp);
    }
    return *this;
  }

  void swap(vector &other) noexcept {
    std::swap(capacity_, other.capacity_);
    std::swap(size_, other.size_);
    std::swap(data_, other.data_);
  }

  // move constructor
  vector(vector &&other) noexcept
      : capacity_(std::exchange(other.capacity_, 0)),
        size_(std::exchange(other.size_, 0)),
        data_(std::exchange(other.data_, nullptr)) {}
  // move assignment
  vector &operator=(vector &&other) noexcept {
    if (this != &other) {
      destroy_all();
      deallocate(data_);
      data_ = std::exchange(other.data_, nullptr);
      capacity_ = std::exchange(other.capacity_, 0);
      size_ = std::exchange(other.size_, 0);
    }

    return *this;
  }

  ~vector() {
    destroy_all();
    deallocate(data_);
  }

  void push_back(const T &item) { emplace_back(item); }
  void push_back(T &&item) { emplace_back(std::move(item)); }

  template <typename... Args> T &emplace_back(Args &&...args) {
    if (size_ < capacity_) {
      std::construct_at(data_ + size_, std::forward<Args>(args)...);
      return data_[size_++];
    }
    std::size_t new_cap = capacity_ == 0 ? 1 : capacity_ * 2;
    T *new_data = allocate(new_cap);

    try {
      std::construct_at(new_data + size_, std::forward<Args>(args)...);
    } catch (...) {
      deallocate(new_data);
      throw;
    }

    std::size_t built = 0;
    try {
      for (; built < size_; built++) {
        std::construct_at(new_data + built,
                          std::move_if_noexcept(data_[built]));
      }
    } catch (...) {
      for (std::size_t i = 0; i < built; i++) {
        std::destroy_at(new_data + i);
      }
      std::destroy_at(new_data + size_);
      deallocate(new_data);
      throw;
    }

    destroy_all();
    deallocate(data_);
    data_ = new_data;
    capacity_ = new_cap;
    return data_[size_++];
  }

  // builds an element from args before pos and returns an iterator to it
  template <typename... Args>
  iterator emplace(const_iterator pos, Args &&...args) {
    std::size_t index = static_cast<std::size_t>(pos - begin());
    if (index == size_) {
      emplace_back(std::forward<Args>(args)...);
      return data_ + index;
    }

    // args may refer to an element that's about to shift
    T temp(std::forward<Args>(args)...);
    if (size_ == capacity_) {
      reallocate();
    }

    std::construct_at(data_ + size_, std::move(data_[size_ - 1]));
    size_++;
    std::move_backward(data_ + index, data_ + size_ - 2, data_ + size_ - 1);
    data_[index] = std::move(temp);
    return data_ + index;
  }

  iterator insert(const_iterator pos, const T &value) {
    return emplace(pos, value);
  }
  iterator insert(const_iterator pos, T &&value) {
    return emplace(pos, std::move(value));
  }

  // inserts count copies of value before pos
  iterator insert(const_iterator pos, std::size_t count, const T &value) {
    std::size_t index = static_cast<std::size_t>(pos - begin());
    if (count == 0) {
      return data_ + index;
    }

    T temp = value; // value could be one of our own elements
    grow_to_fit(size_ + count);

    std::size_t old_size = size_;
    std::size_t gap_end = index + count;

    // slots past old_size are raw memory so they get constructed, slots before
    // it already hold elements so they get assigned
    while (size_ < gap_end) {
      std::construct_at(data_ + size_, temp);
      size_++;
    }
    while (size_ < old_size + count) {
      std::construct_at(data_ + size_, std::move(data_[size_ - count]));
      size_++;
    }
    if (gap_end < old_size) {
      std::move_backward(data_ + index, data_ + old_size - count,
                         data_ + old_size);
    }
    std::fill(data_ + index, data_ + std::min(gap_end, old_size), temp);
    return data_ + index;
  }

  // removes the element at pos and returns an iterator to the one after it
  iterator erase(const_iterator pos) {
    std::size_t index = static_cast<std::size_t>(pos - begin());
    for (std::size_t i = index + 1; i < size_; i++) {
      data_[i - 1] = std::move(data_[i]);
    }

    std::destroy_at(data_ + size_ - 1);
    size_--;
    return data_ + index;
  }

  // removes [first, last) and returns an iterator to what came after
  iterator erase(const_iterator first, const_iterator last) {
    std::size_t f_index = static_cast<std::size_t>(first - begin());
    std::size_t l_index = static_cast<std::size_t>(last - begin());
    std::size_t count = l_index - f_index;

    if (count == 0)
      return data_ + f_index;

    for (std::size_t i = l_index; i < size_; i++) {
      data_[i - count] = std::move(data_[i]);
    }

    for (std::size_t i = size_ - count; i < size_; i++) {
      std::destroy_at(data_ + i);
    }

    size_ -= count;
    return data_ + f_index;
  }

  // gives back unused capacity
  void shrink_to_fit() {
    if (size_ < capacity_) {
      reallocate_to(size_);
    }
  }

  // destroys every element but keeps the memory
  void clear() noexcept {
    destroy_all();
    size_ = 0;
  }

  T &front() { return data_[0]; }
  const T &front() const { return data_[0]; }
  T &back() { return data_[size_ - 1]; }
  const T &back() const { return data_[size_ - 1]; }
  T *data() noexcept { return data_; }
  const T *data() const noexcept { return data_; }

  void pop_back() {
    if (empty()) {
      throw std::out_of_range("Cannot pop empty vector.");
    }
    size_--;
    std::destroy_at(data_ + size_);
  }

  T &at(std::size_t index) {
    if (index >= size_) {
      throw std::out_of_range("Index out of range.");
    }
    return data_[index];
  }
  // const version
  const T &at(std::size_t index) const {
    if (index >= size_) {
      throw std::out_of_range("Index out of range.");
    }
    return data_[index];
  }

  iterator begin() noexcept { return data_; }
  iterator end() noexcept { return data_ + size_; }
  const_iterator begin() const noexcept { return data_; }
  const_iterator end() const noexcept { return data_ + size_; }
  const_iterator cbegin() const noexcept { return begin(); }
  const_iterator cend() const noexcept { return end(); }

  // grow capacity to at least n
  void reserve(std::size_t n) {
    if (n <= capacity_) {
      return;
    }
    reallocate_to(n);
  }

  // new elements are T() like 0 or empty string
  void resize(std::size_t n) {
    grow_to_fit(n);
    shrink_to(n);
    for (; size_ < n; size_++) {
      std::construct_at(data_ + size_);
    }
  }

  // same but copies value
  void resize(std::size_t n, const T &value) {
    T temp = value; // value could be one of our own elements
    grow_to_fit(n);
    shrink_to(n);
    for (; size_ < n; size_++) {
      std::construct_at(data_ + size_, temp);
    }
  }

  std::size_t size() const { return size_; }
  std::size_t capacity() const { return capacity_; }
  bool empty() const { return size_ == 0; }

  T &operator[](std::size_t index) { return data_[index]; }

  const T &operator[](std::size_t index) const { return data_[index]; }

  friend bool operator==(const vector &a, const vector &b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end());
  }

  // compares element by element, like strings: {1, 2} < {1, 3} < {2}
  friend auto operator<=>(const vector &a, const vector &b)
    requires std::three_way_comparable<T>
  {
    return std::lexicographical_compare_three_way(a.begin(), a.end(), b.begin(),
                                                  b.end());
  }

  friend void swap(vector &a, vector &b) noexcept { a.swap(b); }

private:
  // max size
  std::size_t capacity_ = 0;
  // current size of vector
  std::size_t size_ = 0;
  T *data_ = nullptr;

  // move everything into a new buffer of exactly n, n has to be >= size_
  void reallocate_to(std::size_t n) {
    T *newData = allocate(n);
    std::size_t built = 0;
    try {
      for (; built < size_; built++) {
        // move if T's move can't throw, otherwise copy
        std::construct_at(newData + built, std::move_if_noexcept(data_[built]));
      }
    } catch (...) {
      // destroy what we built, old buffer is still fine
      for (std::size_t i = 0; i < built; i++) {
        std::destroy_at(newData + i);
      }
      deallocate(newData);
      throw;
    }
    destroy_all();
    deallocate(data_);
    data_ = newData;
    capacity_ = n;
  }

  void reallocate() { reserve(capacity_ == 0 ? 1 : capacity_ * 2); }

  // grow at least 2x so resize isn't slow
  void grow_to_fit(std::size_t n) {
    if (n > capacity_) {
      reserve(n > capacity_ * 2 ? n : capacity_ * 2);
    }
  }

  // destroy from the back until n are left
  void shrink_to(std::size_t n) noexcept {
    while (size_ > n) {
      size_--;
      std::destroy_at(data_ + size_);
    }
  }

  // get memory for n elements but don't construct anything
  static T *allocate(std::size_t n) {
    if (n == 0) {
      return nullptr;
    }
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }

  // give memory back, everything in it has to be destroyed first
  static void deallocate(T *p) noexcept { ::operator delete(p); }

  // call the destructor on every element
  void destroy_all() noexcept {
    for (std::size_t i = 0; i < size_; i++) {
      std::destroy_at(data_ + i);
    }
  }
};
} // namespace ministl
