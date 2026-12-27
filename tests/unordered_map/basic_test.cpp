#include "ministl/unordered_map/basic.hpp"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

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

TEST(UnorderedMap, CopyConstructIsIndependent) {
  unordered_map<std::string, int> a;
  a.insert("x", 1);
  a.insert("y", 2);
  unordered_map<std::string, int> b(a);
  EXPECT_EQ(b.size(), 2u);
  EXPECT_EQ(*b.find("x"), 1);
  *b.find("x") = 100;
  b.insert("z", 3);
  EXPECT_EQ(*a.find("x"), 1); // original untouched
  EXPECT_FALSE(a.contains("z"));
  EXPECT_EQ(a.size(), 2u);
}

TEST(UnorderedMap, CopyAssignReplacesOldContents) {
  unordered_map<int, int> a;
  for (int i = 0; i < 20; i++) {
    a.insert(i, i * 2);
  }
  unordered_map<int, int> b;
  b.insert(-1, -1);
  b = a;
  EXPECT_EQ(b.size(), 20u);
  EXPECT_FALSE(b.contains(-1));
  EXPECT_EQ(b.bucket_count(), a.bucket_count());
  for (int i = 0; i < 20; i++) {
    EXPECT_EQ(*b.find(i), i * 2);
  }
  a.erase(3);
  EXPECT_TRUE(b.contains(3)); // copy is independent
}

TEST(UnorderedMap, CopyAssignSelf) {
  unordered_map<int, int> a;
  a.insert(1, 10);
  auto &ref = a; // through a reference to avoid -Wself-assign
  a = ref;
  EXPECT_EQ(a.size(), 1u);
  EXPECT_EQ(*a.find(1), 10);
}

TEST(UnorderedMap, MoveConstructLeavesSourceEmptyAndUsable) {
  unordered_map<int, int> a;
  for (int i = 0; i < 50; i++) {
    a.insert(i, i);
  }
  int *p = a.find(7);
  unordered_map<int, int> b(std::move(a));
  EXPECT_EQ(b.size(), 50u);
  EXPECT_EQ(b.find(7), p); // nodes moved, not copied
  EXPECT_TRUE(a.empty());
  EXPECT_FALSE(a.contains(7));
  EXPECT_TRUE(a.insert(1, 1)); // moved-from map still works
  EXPECT_EQ(a.size(), 1u);
}

TEST(UnorderedMap, MoveAssign) {
  unordered_map<int, int> a;
  for (int i = 0; i < 50; i++) {
    a.insert(i, i);
  }
  unordered_map<int, int> b;
  b.insert(-1, -1);
  int *p = a.find(7);
  b = std::move(a);
  EXPECT_EQ(b.size(), 50u);
  EXPECT_FALSE(b.contains(-1));
  EXPECT_EQ(b.find(7), p);
  EXPECT_TRUE(a.empty());
  EXPECT_FALSE(a.contains(-1)); // old contents of b were freed, not handed over
  EXPECT_TRUE(a.insert(2, 2));
  EXPECT_EQ(a.size(), 1u);
}

TEST(UnorderedMap, MoveAssignIsNoexcept) {
  EXPECT_TRUE((std::is_nothrow_move_assignable_v<unordered_map<int, int>>));
}

TEST(UnorderedMap, MemberAndFreeSwap) {
  unordered_map<int, int> a;
  unordered_map<int, int> b;
  a.insert(1, 1);
  b.insert(2, 2);
  b.insert(3, 3);

  a.swap(b);
  EXPECT_EQ(a.size(), 2u);
  EXPECT_TRUE(a.contains(2));
  EXPECT_EQ(b.size(), 1u);
  EXPECT_TRUE(b.contains(1));

  using std::swap;
  swap(a, b); // finds the friend swap through ADL
  EXPECT_EQ(a.size(), 1u);
  EXPECT_TRUE(a.contains(1));
  EXPECT_EQ(b.size(), 2u);
}

// copyable value that counts live instances, to catch leaks and double frees
struct Counted {
  static inline int alive = 0;
  int value = 0;
  Counted() { ++alive; }
  Counted(int v) : value(v) { ++alive; }
  Counted(const Counted &o) : value(o.value) { ++alive; }
  Counted &operator=(const Counted &) = default;
  ~Counted() { --alive; }
};

TEST(UnorderedMap, CopyMoveSwapDoNotLeak) {
  Counted::alive = 0;
  {
    unordered_map<int, Counted> a;
    for (int i = 0; i < 30; i++) {
      a.insert(i, Counted(i));
    }
    EXPECT_EQ(Counted::alive, 30);

    unordered_map<int, Counted> b(a);
    EXPECT_EQ(Counted::alive, 60);

    unordered_map<int, Counted> c;
    c.insert(100, Counted(100));
    c = b; // c's old node must be freed
    EXPECT_EQ(Counted::alive, 90);

    unordered_map<int, Counted> d(std::move(a));
    EXPECT_EQ(Counted::alive, 90); // move doesn't copy

    b = std::move(d); // b's old 30 freed
    EXPECT_EQ(Counted::alive, 60);

    swap(b, c);
    EXPECT_EQ(Counted::alive, 60);
  }
  EXPECT_EQ(Counted::alive, 0);
}
