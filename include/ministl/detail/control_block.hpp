#pragma once

#include <cstddef>

namespace ministl::cb {

struct control_block {
  std::size_t strong = 1;
  std::size_t weak = 1;

  virtual ~control_block() = default;

  virtual void dispose() noexcept = 0;

  virtual void destroy() noexcept { delete this; }
};

template <typename Y> struct control_block_ptr : control_block {
  Y *ptr;

  explicit control_block_ptr(Y *p) noexcept : ptr(p) {}

  void dispose() noexcept override {
    delete ptr;
    ptr = nullptr;
  }
};
} // namespace ministl::cb
