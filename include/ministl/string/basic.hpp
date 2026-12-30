#pragma once

#include <algorithm>
#include <compare>
#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace ministl::step1 {

// always heap allocated so no small string optimization yet
// data_ is nullptr until something needs a buffer

class string {
public:
  using value_type = char;
  using size_type = std::size_t;
  using iterator = char *;
  using const_iterator = const char *;

  string() = default;

  string(const char *s) { append(s); }

  // exactly n chars, so '\0' in the middle is allowed
  string(const char *s, std::size_t n) { append(s, n); }

  string(std::size_t n, char c) { resize(n, c); }

  string(const string &other) : size_(other.size_), capacity_(other.capacity_) {
    data_ = new char[other.capacity_ + 1];
    for (std::size_t i = 0; i < other.size_; i++) {
      data_[i] = other.data_[i];
    }
    data_[size_] = '\0';
  }
  string &operator=(const string &other) {
    if (this != &other) {
      string temp(other);
      swap(temp);
    }
    return *this;
  }

  string(string &&other) noexcept { swap(other); }
  string &operator=(string &&other) noexcept {
    if (this != &other) {
      delete[] data_;
      data_ = nullptr;
      size_ = 0;
      capacity_ = 0;
      swap(other);
    }
    return *this;
  }

  ~string() { delete[] data_; }

  void swap(string &other) noexcept {
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
  }
  friend void swap(string &a, string &b) noexcept { a.swap(b); }

  const char *c_str() const noexcept { return data_ ? data_ : ""; }
  const char *data() const noexcept { return c_str(); }

  std::size_t size() const noexcept { return size_; }
  std::size_t length() const noexcept { return size_; }
  std::size_t capacity() const noexcept { return capacity_; }
  bool empty() const noexcept { return size_ == 0; }

  char &operator[](std::size_t index) { return data_[index]; }
  const char &operator[](std::size_t index) const { return data_[index]; }
  char &front() { return data_[0]; }
  const char &front() const { return data_[0]; }
  char &back() { return data_[size_ - 1]; }
  const char &back() const { return data_[size_ - 1]; }

  char &at(std::size_t index) {
    if (index >= size_) {
      throw std::out_of_range("Index out of range.");
    }
    return data_[index];
  }
  const char &at(std::size_t index) const {
    if (index >= size_) {
      throw std::out_of_range("Index out of range.");
    }
    return data_[index];
  }

  iterator begin() noexcept { return data_; }
  iterator end() noexcept { return data_ + size_; }
  const_iterator begin() const noexcept { return data_; }
  const_iterator end() const noexcept { return data_ + size_; }

  void reserve(std::size_t n) {
    if (n <= capacity_)
      return;
    char *new_data = new char[n + 1];

    for (std::size_t i = 0; i < size_; i++) {
      new_data[i] = data_[i];
    }
    new_data[size_] = '\0';
    delete[] data_;
    data_ = new_data;
    capacity_ = n;
  }

  void resize(std::size_t n, char c = '\0') {
    if (n < size_) {
      data_[n] = '\0';
      size_ = n;
      return;
    }

    if (n > capacity_) {
      reserve(std::max(n, capacity_ * 2));
    }

    for (std::size_t i = size_; i < n; i++) {
      data_[i] = c;
    }
    size_ = n;
    if (data_) {
      data_[size_] = '\0';
    }
  }

  void clear() noexcept {
    if (data_) {
      size_ = 0;
      data_[0] = '\0';
    }
  }

  void push_back(char c) {
    if (size_ == capacity_)
      reserve(capacity_ == 0 ? 1 : capacity_ * 2);

    data_[size_] = c;
    size_++;
    data_[size_] = '\0';
  }

  void pop_back() {
    if (size_ == 0)
      throw std::out_of_range("String is empty.");

    size_--;
    data_[size_] = '\0';
  }

  string &append(const char *s, std::size_t n) {
    if (n == 0)
      return *this;
    std::size_t new_size = size_ + n;

    if (new_size <= capacity_) {
      for (std::size_t i = 0; i < n; i++) {
        data_[size_ + i] = s[i];
      }
      data_[size_ + n] = '\0';
      size_ += n;
      return *this;
    }

    // not reserve(), because s can point into our own buffer (str.append(str))
    // and has to stay alive until we've copied from it
    std::size_t new_cap = std::max(new_size, capacity_ * 2);
    char *new_data = new char[new_cap + 1];
    for (std::size_t i = 0; i < size_; i++) {
      new_data[i] = data_[i];
    }
    for (std::size_t i = 0; i < n; i++) {
      new_data[size_ + i] = s[i];
    }
    delete[] data_;
    capacity_ = new_cap;
    data_ = new_data;
    size_ += n;
    new_data[size_] = '\0';
    return *this;
  }
  string &append(const char *s) {
    std::size_t len = 0;
    while (*(s + len) != '\0') {
      len++;
    }
    return append(s, len);
  }
  string &append(const string &other) {
    return append(other.data(), other.size());
  }

  string &operator+=(const string &other) { return append(other); }
  string &operator+=(const char *s) { return append(s); }
  string &operator+=(char c) {
    push_back(c);
    return *this;
  }

  friend string operator+(string a, const string &b) {
    a += b;
    return a;
  }

  friend bool operator==(const string &a, const string &b) {
    if (a.size_ != b.size_)
      return false;

    for (std::size_t i = 0; i < a.size(); i++) {
      if (a[i] != b[i])
        return false;
    }
    return true;
  }

  friend std::strong_ordering operator<=>(const string &a, const string &b) {
    std::size_t n = std::min(a.size_, b.size_);
    for (std::size_t i = 0; i < n; i++) {
      if (a[i] != b[i]) {
        // char can be negative, which would sort "\x80" before "a"
        return static_cast<unsigned char>(a[i]) <=>
               static_cast<unsigned char>(b[i]);
      }
    }
    return a.size_ <=> b.size_;
  }

  friend std::ostream &operator<<(std::ostream &out, const string &s) {
    return out.write(s.data(), static_cast<std::streamsize>(s.size()));
  }

private:
  char *data_ = nullptr;
  std::size_t size_ = 0;
  std::size_t capacity_ = 0;
};

} // namespace ministl::step1
