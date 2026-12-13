#pragma once

#include <gtest/gtest.h>

// counts alive objects to catch leaks and double deletes
struct Tracked {
  static inline int alive = 0;
  int value;

  explicit Tracked(int v = 0) : value(v) { ++alive; }
  Tracked(const Tracked &) = delete;
  virtual ~Tracked() { --alive; }
};

struct DerivedTracked : Tracked {
  using Tracked::Tracked;
};

// checks nothing leaked after each test
class TrackedTest : public ::testing::Test {
protected:
  void SetUp() override { Tracked::alive = 0; }
  void TearDown() override {
    EXPECT_EQ(Tracked::alive, 0) << "leak or double delete";
  }
};
