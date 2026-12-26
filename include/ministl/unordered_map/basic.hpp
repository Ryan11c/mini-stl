#pragma once

#include <cstddef>
#include <functional>
#include <nl_types.h>
#include <stdexcept>
#include <utility>
#include <vector>

// each bucket is a linked list of nodes and buckets_ holds the heads

namespace ministl::step1 {

template <typename Key, typename T, typename Hash = std::hash<Key>,
          typename KeyEqual = std::equal_to<Key>>
class unordered_map {
  struct node {
    std::pair<const Key, T> kv;
    node *next = nullptr;
  };

public:
  using key_type = Key;
  using mapped_type = T;
  using value_type = std::pair<const Key, T>;
  using size_type = std::size_t;

  unordered_map(std::size_t bucket_count = 8)
      : buckets_(bucket_count == 0 ? 1 : bucket_count, nullptr) {}
  ~unordered_map() { clear(); }

  // copy constructor
  unordered_map(const unordered_map &other)
      : buckets_(other.buckets_.size(), nullptr), size_(other.size_),
        max_load_factor_(other.max_load_factor_), hash_(other.hash_),
        eq_(other.eq_) {
    try {
      for (std::size_t i = 0; i < other.buckets_.size(); i++) {
        const node *cur = other.buckets_[i];
        while (cur) {
          node *new_node = new node{cur->kv, buckets_[i]};
          buckets_[i] = new_node;
          cur = cur->next;
        }
      }
    } catch (...) {
      clear();
      throw;
    }
  }

  // copy assignment
  unordered_map &operator=(const unordered_map &other) {
    if (this != &other) {
      clear();
      buckets_.assign(other.buckets_.size(), nullptr);
      hash_ = other.hash_;
      eq_ = other.eq_;
      max_load_factor_ = other.max_load_factor_;
      size_ = other.size_;

      for (std::size_t i = 0; i < other.buckets_.size(); i++) {
        const node *cur = other.buckets_[i];
        while (cur) {
          node *new_node = new node{cur->kv, buckets_[i]};
          buckets_[i] = new_node;
          cur = cur->next;
        }
      }
    }
    return *this;
  }

  // move constructor
  unordered_map(unordered_map &&other)
      : buckets_(1, nullptr), size_(other.size_),
        max_load_factor_(other.max_load_factor_), hash_(other.hash_),
        eq_(other.eq_) {
    other.size_ = 0;
    buckets_.swap(other.buckets_);
  }

  // move assignment
  unordered_map &operator=(unordered_map &&other) noexcept {
    if (this != &other) {
      clear();
      buckets_.swap(other.buckets_);
      size_ = other.size_;
      max_load_factor_ = other.max_load_factor_;
      hash_ = other.hash_;
      eq_ = other.eq_;
      other.size_ = 0;
    }
    return *this;
  }

  size_type size() const noexcept { return size_; }
  bool empty() const noexcept { return size_ == 0; }
  size_type bucket_count() const noexcept { return buckets_.size(); }

  float load_factor() const noexcept {
    if (buckets_.empty())
      return 0.0f;
    return static_cast<float>(size_) / buckets_.size();
  }

  float max_load_factor() const noexcept { return max_load_factor_; }

  T *find(const Key &key) {
    if (buckets_.empty())
      return nullptr;
    std::size_t index = bucket_index(key);

    node *start = buckets_[index];

    while (start) {
      if (eq_(start->kv.first, key)) {
        return &start->kv.second;
      }
      start = start->next;
    }
    return nullptr;
  }

  bool contains(const Key &key) { return find(key) != nullptr; }

  T &at(const Key &key) {
    T *ptr = find(key);
    if (!ptr) {
      throw std::out_of_range("Key not found.");
    }
    return *ptr;
  }

  // false if the key is already there and the old value stays
  bool insert(const Key &key, const T &value) {
    if (find(key))
      return false;

    if (static_cast<float>(size_ + 1) / buckets_.size() > max_load_factor_) {
      rehash(buckets_.size() * 2);
    }

    std::size_t index = bucket_index(key);
    node *&start = buckets_[index];

    node *new_node = new node{{key, value}, start};
    start = new_node;
    size_++;
    return true;
  }

  T &operator[](const Key &key) {
    T *value = find(key);
    if (value) {
      return *value;
    }
    insert(key, T{});
    return *find(key);
  }

  // how many got removed so 0 or 1
  size_type erase(const Key &key) {
    std::size_t index = bucket_index(key);
    node *cur = buckets_[index];
    node *prev = nullptr;
    while (cur) {
      if (eq_(cur->kv.first, key)) {
        if (!prev)
          buckets_[index] = cur->next;
        else
          prev->next = cur->next;
        delete cur;
        size_--;
        return 1;
      }
      prev = cur;
      cur = cur->next;
    }
    return 0;
  }

  void clear() noexcept {
    for (auto &b : buckets_) {
      node *start = b;
      while (start) {
        node *next = start->next;
        delete start;
        start = next;
      }
      b = nullptr;
    }
    size_ = 0;
  }

  void rehash(size_type new_bucket_count) {
    if (new_bucket_count == 0) {
      new_bucket_count = 1;
    }

    std::vector<node *> new_buckets(new_bucket_count, nullptr);

    for (const auto &b : buckets_) {
      node *cur = b;

      while (cur) {
        node *next = cur->next;
        std::size_t index = hash_(cur->kv.first) % new_bucket_count;
        cur->next = new_buckets[index];
        new_buckets[index] = cur;
        cur = next;
      }
    }
    buckets_ = std::move(new_buckets);
  }

private:
  size_type bucket_index(const Key &key) const {
    return hash_(key) % buckets_.size();
  }

  // helper for swapping unordered_map objects
  void swap(unordered_map &other) {
    std::swap(buckets_, other.buckets_);
    std::swap(size_, other.size_);
    std::swap(max_load_factor_, other.max_load_factor_);
    std::swap(hash_, other.hash_);
    std::swap(eq_, other.eq_);
  }

  std::vector<node *> buckets_;
  size_type size_ = 0;
  float max_load_factor_ = 1.0f;
  [[no_unique_address]] Hash hash_;
  [[no_unique_address]] KeyEqual eq_;
};

} // namespace ministl::step1
