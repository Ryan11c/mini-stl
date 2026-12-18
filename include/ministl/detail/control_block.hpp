#pragma once

#include <cstddef>
#include <memory>
#include <typeinfo>
#include <utility>

namespace ministl::cb {

struct control_block {
  std::size_t strong = 1;
  std::size_t weak = 1;

  virtual ~control_block() = default;

  virtual void dispose() noexcept = 0;

  virtual void destroy() noexcept { delete this; }

  // lets get_deleter find D without knowing the block's real type
  virtual void *get_deleter(const std::type_info &) noexcept { return nullptr; }
};

template <typename Y> struct control_block_ptr : control_block {
  Y *ptr;

  explicit control_block_ptr(Y *p) noexcept : ptr(p) {}

  void dispose() noexcept override {
    delete ptr;
    ptr = nullptr;
  }
};

// D lives in the block, not in shared_ptr's type
template <typename Y, typename D> struct control_block_deleter : control_block {
  Y *ptr;
  // empty deleter takes 0 bytes
  [[no_unique_address]] D deleter;

  control_block_deleter(Y *p, D d) : ptr(p), deleter(std::move(d)) {}

  void dispose() noexcept override { deleter(ptr); }

  void *get_deleter(const std::type_info &ti) noexcept override {
    return ti == typeid(D) ? std::addressof(deleter) : nullptr;
  }
};
} // namespace ministl::cb
