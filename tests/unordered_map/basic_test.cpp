#include "ministl/unordered_map/basic.hpp"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

using ministl::step1::unordered_map;

TEST(UnorderedMap, StartsEmpty) {
  unordered_map<int, int> m;
  EXPECT_TRUE(m.empty());
  EXPECT_EQ(m.find(1), nullptr);
}

TEST(UnorderedMap, InsertAndFind) {
  unordered_map<std::string, int> m;
  EXPECT_TRUE(m.insert("a", 1));
  EXPECT_TRUE(m.insert("b", 2));
  ASSERT_NE(m.find("a"), nullptr);
  EXPECT_EQ(*m.find("a"), 1);
  EXPECT_EQ(*m.find("b"), 2);
  EXPECT_EQ(m.size(), 2u);
}

TEST(UnorderedMap, InsertDuplicateKeepsOld) {
  unordered_map<int, int> m;
  m.insert(1, 10);
  EXPECT_FALSE(m.insert(1, 99));
  EXPECT_EQ(*m.find(1), 10);
  EXPECT_EQ(m.size(), 1u);
}

TEST(UnorderedMap, SubscriptDefaultConstructs) {
  unordered_map<int, int> m;
  EXPECT_EQ(m[5], 0);
  m[5] += 3;
  EXPECT_EQ(m[5], 3);
  EXPECT_EQ(m.size(), 1u);
}

TEST(UnorderedMap, AtThrowsWhenMissing) {
  unordered_map<int, int> m;
  EXPECT_THROW(m.at(1), std::out_of_range);
}

TEST(UnorderedMap, Erase) {
  unordered_map<int, int> m;
  m.insert(1, 1);
  m.insert(2, 2);
  EXPECT_EQ(m.erase(1), 1u);
  EXPECT_EQ(m.erase(1), 0u);
  EXPECT_FALSE(m.contains(1));
  EXPECT_TRUE(m.contains(2));
}

// everything goes in one bucket
struct BadHash {
  std::size_t operator()(int) const { return 0; }
};

TEST(UnorderedMap, CollisionsAndEraseMiddleOfChain) {
  unordered_map<int, int, BadHash> m;
  for (int i = 0; i < 5; i++) {
    m.insert(i, i * 10);
  }
  EXPECT_EQ(m.erase(2), 1u);
  for (int i = 0; i < 5; i++) {
    EXPECT_EQ(m.contains(i), i != 2);
  }
}

TEST(UnorderedMap, GrowsAndKeepsLoadFactor) {
  unordered_map<int, int> m;
  for (int i = 0; i < 1000; i++) {
    m.insert(i, i);
  }
  EXPECT_EQ(m.size(), 1000u);
  EXPECT_LE(m.load_factor(), m.max_load_factor());
  for (int i = 0; i < 1000; i++) {
    ASSERT_NE(m.find(i), nullptr);
    EXPECT_EQ(*m.find(i), i);
  }
}

TEST(UnorderedMap, RehashKeepsPointersValid) {
  unordered_map<int, int> m;
  m.insert(42, 7);
  int *p = m.find(42);
  m.rehash(1024);
  EXPECT_EQ(p, m.find(42)); // same node after rehash
}

TEST(UnorderedMap, Clear) {
  unordered_map<int, int> m;
  m.insert(1, 1);
  m.clear();
  EXPECT_TRUE(m.empty());
  EXPECT_FALSE(m.contains(1));
}
