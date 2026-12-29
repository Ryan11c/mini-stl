#pragma once

#include <gtest/gtest.h>

#include <stdexcept>

// counts live objects, copies and moves
struct Item {
  static inline int alive = 0;
  static inline int copies = 0;
  static inline int moves = 0;
  int value = 0;

  Item() { ++alive; }
  Item(int v) : value(v) { ++alive; }
  Item(int a, int b) : value(a * b) { ++alive; }
  Item(const Item &o) : value(o.value) {
    ++alive;
    ++copies;
  }
  Item(Item &&o) noexcept : value(o.value) {
    ++alive;
    ++moves;
  }
  Item &operator=(const Item &) = default;
  Item &operator=(Item &&) noexcept = default;
  ~Item() { --alive; }
};

// no move constructor, so the vector has to copy it when growing.
// copies_left copies succeed, then the next one throws (-1 means never)
struct Fragile {
  static inline int alive = 0;
  static inline int copies_left = -1;
  int value = 0;

  Fragile(int v) : value(v) { ++alive; }
  Fragile(const Fragile &o) : value(o.value) {
    if (copies_left == 0) {
      throw std::runtime_error("copy failed");
    }
    if (copies_left > 0) {
      --copies_left;
    }
    ++alive;
  }
  Fragile &operator=(const Fragile &) = default;
  ~Fragile() { --alive; }
};

class VectorTest : public ::testing::Test {
protected:
  void SetUp() override {
    Item::alive = Item::copies = Item::moves = 0;
    Fragile::alive = 0;
    Fragile::copies_left = -1;
  }
  void TearDown() override {
    EXPECT_EQ(Item::alive, 0) << "leak or double destroy";
    EXPECT_EQ(Fragile::alive, 0) << "leak or double destroy";
  }
};
