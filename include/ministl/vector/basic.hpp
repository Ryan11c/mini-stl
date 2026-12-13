#pragma once

#include <cstddef>

namespace ministl::step1 {

template <typename T> class vector {
public:
  vector() = default;
  ~vector() { delete[] data_; }

  void size() const { return size_; }
  void capacity() const { return capacity_; }
  bool empty() const { return size_ == 0; }

private:
  std::size_t capacity_ = 0;
  std::size_t size_ = 0;
  T *data_ = nullptr;
};
} // namespace ministl::step1