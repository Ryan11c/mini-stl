#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace ministl::step1 {

template <typename T> class vector {
public:
  vector() = default;
  vector(std::size_t capacity) : capacity_(capacity) {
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
      T *tempData = new T[other.capacity_];
      for (std::size_t i = 0; i < other.size_; i++) {
        tempData[i] = other.data_[i];
      }

      delete[] data_;

      data_ = tempData;
      capacity_ = other.capacity_;
      size_ = other.size_;
    }

    return *this;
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

  void push_back(const T &item) {
    if (size_ == capacity_) {
      reallocate();
    }
    data_[size_] = item;
    size_++;
  }

  void push_back(T &&item) {
    if (size_ == capacity_) {
      reallocate();
    }
    data_[size_] = std::move(item);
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

  std::size_t size() const { return size_; }
  std::size_t capacity() const { return capacity_; }
  bool empty() const { return size_ == 0; }

  T &operator[](std::size_t index) { return data_[index]; }

  const T &operator[](std::size_t index) const { return data_[index]; }

private:
  std::size_t capacity_ = 0;
  std::size_t size_ = 0;
  T *data_ = nullptr;

  void reallocate() {
    std::size_t new_capacity_ = capacity_ == 0 ? 1 : capacity_ * 2;
    T *tempData = new T[new_capacity_];
    for (std::size_t i = 0; i < size_; i++) {
      tempData[i] = data_[i];
    }
    delete[] data_;
    data_ = tempData;
    capacity_ = new_capacity_;
  }
};
} // namespace ministl::step1
