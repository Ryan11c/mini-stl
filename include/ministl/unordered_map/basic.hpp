#pragma once

#include <cstddef>
#include <functional>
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

  unordered_map() = default;
  ~unordered_map() { clear(); }

  // TODO copy and move later
  unordered_map(const unordered_map &) = delete;
  unordered_map &operator=(const unordered_map &) = delete;

  size_type size() const noexcept { return size_; }
  bool empty() const noexcept { return size_ == 0; }
  size_type bucket_count() const noexcept { return buckets_.size(); }
  float load_factor() const noexcept {
    // TODO watch out for zero buckets
    return 0.0f;
  }
  float max_load_factor() const noexcept { return max_load_factor_; }

  // nullptr if missing since there are no iterators yet
  T *find(const Key &key) {
    // TODO walk the bucket and compare keys with eq_
    (void)key;
    return nullptr;
  }
  bool contains(const Key &key) { return find(key) != nullptr; }

  T &at(const Key &key) {
    // TODO throw out_of_range if missing
    return *find(key);
  }

  // false if the key is already there and the old value stays
  bool insert(const Key &key, const T &value) {
    (void)key;
    (void)value;
    return false;
  }

  T &operator[](const Key &key) {
    // TODO insert a default T if missing
    return *find(key);
  }

  // how many got removed so 0 or 1
  size_type erase(const Key &key) {
    // TODO unlink the node and delete it
    (void)key;
    return 0;
  }

  void clear() noexcept {
    for (auto& b : buckets_) {
      node* start = b;
      while (start) {
        node* next = start->next;
        delete start;
        start = next;
      }
    }
  }

  void rehash(size_type new_bucket_count) {
    // TODO relink the old nodes into new buckets without allocating
    (void)new_bucket_count;
  }

private:
  size_type bucket_index(const Key &key) const {
    // TODO hash mod bucket count
    (void)key;
    return 0;
  }

  std::vector<node *> buckets_;
  size_type size_ = 0;
  float max_load_factor_ = 1.0f;
  [[no_unique_address]] Hash hash_;
  [[no_unique_address]] KeyEqual eq_;
};

} // namespace ministl::step1
