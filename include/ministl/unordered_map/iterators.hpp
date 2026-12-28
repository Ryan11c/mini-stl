#pragma once

#include <cstddef>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// forward iterators that walk bucket 0's chain, then bucket 1's and so on

namespace ministl::step2 {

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

private:
  // one template for both iterator and const_iterator
  template <bool IsConst> class basic_iterator {
    using map_ptr =
        std::conditional_t<IsConst, const unordered_map *, unordered_map *>;

  public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = unordered_map::value_type;
    using difference_type = std::ptrdiff_t;
    using reference =
        std::conditional_t<IsConst, const value_type &, value_type &>;
    using pointer =
        std::conditional_t<IsConst, const value_type *, value_type *>;

    basic_iterator() = default;
    basic_iterator(const basic_iterator &) = default;
    basic_iterator &operator=(const basic_iterator &) = default;

    // lets an iterator turn into a const_iterator, not the other way around
    basic_iterator(const basic_iterator<false> &other)
      requires IsConst
        : map_(other.map_), bucket_(other.bucket_), node_(other.node_) {}

    reference operator*() const { return node_->kv; }
    pointer operator->() const { return &node_->kv; }

    basic_iterator &operator++() {
      if (node_->next) {
        node_ = node_->next;
      } else {
        bucket_++;
        while (bucket_ < map_->buckets_.size() && !map_->buckets_[bucket_]) {
          bucket_++;
        }
        node_ =
            bucket_ < map_->buckets_.size() ? map_->buckets_[bucket_] : nullptr;
      }
      return *this;
    }

    basic_iterator operator++(int) {
      basic_iterator old = *this;
      ++*this;
      return old;
    }

    friend bool operator==(const basic_iterator &a, const basic_iterator &b) {
      return a.node_ == b.node_;
    }

  private:
    friend class unordered_map;
    friend class basic_iterator<!IsConst>;

    basic_iterator(map_ptr map, size_type bucket, node *n)
        : map_(map), bucket_(bucket), node_(n) {}

    map_ptr map_ = nullptr; // needed to reach the next bucket
    size_type bucket_ = 0;  // which bucket node_ is in
    node *node_ = nullptr;  // nullptr means end()
  };

public:
  using iterator = basic_iterator<false>;
  using const_iterator = basic_iterator<true>;

  explicit unordered_map(std::size_t bucket_count = 8)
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
      unordered_map tmp(other);
      swap(tmp);
    }
    return *this;
  }

  // move constructor
  unordered_map(unordered_map &&other)
      : buckets_(1, nullptr), size_(other.size_),
        max_load_factor_(other.max_load_factor_), hash_(std::move(other.hash_)),
        eq_(std::move(other.eq_)) {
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
      hash_ = std::move(other.hash_);
      eq_ = std::move(other.eq_);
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
    return static_cast<float>(size_) / static_cast<float>(buckets_.size());
  }

  float max_load_factor() const noexcept { return max_load_factor_; }

  iterator begin() {
    for (std::size_t i = 0; i < buckets_.size(); i++) {
      if (buckets_[i]) {
        return iterator(this, i, buckets_[i]);
      }
    }
    return end();
  }
  const_iterator begin() const {
    for (std::size_t i = 0; i < buckets_.size(); i++) {
      if (buckets_[i]) {
        return const_iterator(this, i, buckets_[i]);
      }
    }
    return end();
  }
  const_iterator cbegin() const { return begin(); }

  iterator end() { return iterator(this, buckets_.size(), nullptr); }
  const_iterator end() const {
    return const_iterator(this, buckets_.size(), nullptr);
  }
  const_iterator cend() const { return end(); }

  iterator find(const Key &key) {
    node *n = find_node(key);
    if (n)
      return iterator(this, bucket_index(key), n);
    return end();
  }
  const_iterator find(const Key &key) const {
    node *n = find_node(key);
    if (n)
      return const_iterator(this, bucket_index(key), n);
    return end();
  }

  bool contains(const Key &key) const { return find_node(key) != nullptr; }
  size_type count(const Key &key) const { return contains(key) ? 1 : 0; }

  T &at(const Key &key) {
    node *n = find_node(key);
    if (!n) {
      throw std::out_of_range("Key not found.");
    }
    return n->kv.second;
  }
  const T &at(const Key &key) const {
    const node *n = find_node(key);
    if (!n) {
      throw std::out_of_range("Key not found.");
    }
    return n->kv.second;
  }

  // {iterator to the existing element, false} if the key was already there
  // {iterator to the element, true} if inserted
  std::pair<iterator, bool> insert(const Key &key, const T &value) {
    iterator it = find(key);
    if (it != end())
      return {it, false};

    node *n = insert_new(key, value);
    return {iterator(this, bucket_index(key), n), true};
  }

  T &operator[](const Key &key) {
    if (node *n = find_node(key))
      return n->kv.second;
    return insert_new(key, T{})->kv.second;
  }

  // removes the element at pos and returns an iterator to the one after it
  // takes const_iterator so both iterator and const_iterator work
  iterator erase(const_iterator pos) {
    const_iterator next = pos;
    next++;
    node *n = buckets_[pos.bucket_];
    node *prev = nullptr;

    while (n != pos.node_) {
      prev = n;
      n = n->next;
    }

    if (prev)
      prev->next = n->next;
    else
      buckets_[pos.bucket_] = n->next;
    delete n;
    size_--;

    return iterator(this, next.bucket_, next.node_);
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

  // swaps every member. Also, using std::swap lets ADL find a custom swap for
  // hash and eq
  void swap(unordered_map &other) noexcept {
    using std::swap;
    swap(buckets_, other.buckets_);
    swap(size_, other.size_);
    swap(max_load_factor_, other.max_load_factor_);
    swap(hash_, other.hash_);
    swap(eq_, other.eq_);
  }

  friend void swap(unordered_map &a, unordered_map &b) noexcept { a.swap(b); }

private:
  size_type bucket_index(const Key &key) const {
    return hash_(key) % buckets_.size();
  }

  // walks the key's chain and nullptr if missing
  node *find_node(const Key &key) const {
    node *cur = buckets_[bucket_index(key)];
    while (cur) {
      if (eq_(cur->kv.first, key))
        return cur;
      cur = cur->next;
    }
    return nullptr;
  }

  // caller has already checked the key is missing
  node *insert_new(const Key &key, const T &value) {
    if (static_cast<float>(size_ + 1) / static_cast<float>(buckets_.size()) >
        max_load_factor_) {
      rehash(buckets_.size() * 2);
    }
    node *&head = buckets_[bucket_index(key)];
    head = new node{{key, value}, head};
    ++size_;
    return head;
  }

  std::vector<node *> buckets_;
  size_type size_ = 0;
  float max_load_factor_ = 1.0f;
  [[no_unique_address]] Hash hash_;
  [[no_unique_address]] KeyEqual eq_;
};

} // namespace ministl::step2
