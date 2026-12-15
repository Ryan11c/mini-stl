#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

namespace ministl::step2 {

template <typename T> class vector {
public:
  using iterator = T*;
  using const_iterator = const T*;
  vector() = default;
  explicit vector(std::size_t capacity) : capacity_(capacity) {
    data_ = new T[capacity_];
  }

  // one vector object exist and need to copy over resource to this object
  vector(const vector &other)
      : capacity_(other.capacity_), size_(other.size_),
        data_(new T[capacity_]) {
    try {
      for (std::size_t i = 0; i < size_; i++) {
        data_[i] = other.data_[i];
      }
    } catch (...) {
      delete[] data_;
      throw;
    }
  }
  // replace this object resource with other
  vector &operator=(const vector &other) {
    if (this != &other) {
      vector temp(other); // if this throws, *this is untouched and temp cleans up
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
      delete[] data_;
      data_ = std::exchange(other.data_, nullptr);
      capacity_ = std::exchange(other.capacity_, 0);
      size_ = std::exchange(other.size_, 0);
    }

    return *this;
  }

  ~vector() { delete[] data_; }

  // item may refer to an element of this vector so take our own copy before reallocate()
  void push_back(const T &item) {
    if (size_ == capacity_) {
      T copy = item;
      reallocate();
      data_[size_] = std::move(copy);
    } else {
      data_[size_] = item;
    }
    size_++;
  }

  // same aliasing issue for v.push_back(std::move(v[0]))
  void push_back(T &&item) {
    if (size_ == capacity_) {
      T moved = std::move(item);
      reallocate();
      data_[size_] = std::move(moved);
    } else {
      data_[size_] = std::move(item);
    }
    size_++;
  }

  void pop_back() {
    if (empty()) {
      throw std::out_of_range("Cannot pop empty vector.");
    }
    data_[size_ - 1] = T{};
    size_--;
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
    T *tempData = new T[n];
    try {
      for (std::size_t i = 0; i < size_; i++) {
        // move if T's move can't throw, otherwise copy
        tempData[i] = std::move_if_noexcept(data_[i]);
      }
    } catch (...) {
      delete[] tempData;
      throw;
    }
    delete[] data_;
    data_ = tempData;
    capacity_ = n;
  }

  void resize(std::size_t n) { resize(n, T{}); }

  void resize(std::size_t n, const T &value) {
    if (n > capacity_) {
      reserve(n > capacity_ * 2 ? n : capacity_ * 2);
    }
    // shrinking reset the dropped slots
    for (std::size_t i = n; i < size_; i++) {
      data_[i] = T{};
    }
    for (std::size_t i = size_; i < n; i++) {
      data_[i] = value;
    }
    size_ = n;
  }

  std::size_t size() const { return size_; }
  std::size_t capacity() const { return capacity_; }
  bool empty() const { return size_ == 0; }

  T &operator[](std::size_t index) { return data_[index]; }

  const T &operator[](std::size_t index) const { return data_[index]; }

private:
  std::size_t capacity_ = 0;
  std::size_t size_ = 0;
  T *data_ = nullptr;

  void reallocate() { reserve(capacity_ == 0 ? 1 : capacity_ * 2); }

  // get memory for n T's without constructing any of them
  static T *allocate(std::size_t n) {
    if (n == 0) {
      return nullptr;
    }
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }

  // give memory back; every object in it must already be destroyed
  static void deallocate(T *p) noexcept { ::operator delete(p); }

  // run the destructor of every live element, [0, size_)
  void destroy_all() noexcept {
    for (std::size_t i = 0; i < size_; i++) {
      std::destroy_at(data_ + i);
    }
  }
};
} // namespace ministl::step2
