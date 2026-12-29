#include "ministl/vector/raw_memory.hpp"
#include "vector/item.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>

using ministl::step2::vector;
using VectorRawMemory = VectorTest;

TEST_F(VectorRawMemory, CapacityConstructorBuildsNothing) {
  vector<Item> v(10);
  EXPECT_EQ(v.capacity(), 10u);
  EXPECT_EQ(v.size(), 0u);
  EXPECT_EQ(Item::alive, 0);
}

TEST_F(VectorRawMemory, EveryElementDestroyedOnce) {
  {
    vector<Item> v;
    for (int i = 0; i < 100; i++) {
      v.push_back(Item(i));
    }
    EXPECT_EQ(Item::alive, 100);
    v.pop_back();
    v.resize(50);
    EXPECT_EQ(Item::alive, 50);
  }
  EXPECT_EQ(Item::alive, 0);
}

TEST_F(VectorRawMemory, ReserveMovesWhenMoveIsNoexcept) {
  vector<Item> v;
  v.reserve(4);
  for (int i = 0; i < 4; i++) {
    v.push_back(Item(i));
  }
  Item::moves = 0;
  v.reserve(100);
  EXPECT_EQ(Item::moves, 4);
  EXPECT_EQ(Item::copies, 0);
}

TEST_F(VectorRawMemory, ReserveKeepsOldElementsWhenACopyThrows) {
  vector<Fragile> v;
  v.reserve(4);
  for (int i = 0; i < 4; i++) {
    v.push_back(Fragile(i));
  }
  Fragile::copies_left = 2;
  EXPECT_THROW(v.reserve(100), std::runtime_error);
  EXPECT_EQ(v.capacity(), 4u);
  ASSERT_EQ(v.size(), 4u);
  for (int i = 0; i < 4; i++) {
    EXPECT_EQ(v[static_cast<std::size_t>(i)].value, i);
  }
  EXPECT_EQ(Fragile::alive, 4);
}

TEST_F(VectorRawMemory, ReserveSmallerDoesNothing) {
  vector<int> v;
  v.reserve(10);
  v.reserve(5);
  EXPECT_EQ(v.capacity(), 10u);
}

TEST_F(VectorRawMemory, CopyCleansUpWhenACopyThrows) {
  vector<Fragile> a;
  for (int i = 0; i < 5; i++) {
    a.push_back(Fragile(i));
  }

  Fragile::copies_left = 3;
  EXPECT_THROW({ vector<Fragile> b(a); }, std::runtime_error);
  EXPECT_EQ(Fragile::alive, 5);

  Fragile::copies_left = -1;
  vector<Fragile> c;
  c.push_back(Fragile(9));
  Fragile::copies_left = 3;
  EXPECT_THROW(c = a, std::runtime_error);
  ASSERT_EQ(c.size(), 1u);
  EXPECT_EQ(c[0].value, 9);
}

TEST_F(VectorRawMemory, MoveStealsTheBuffer) {
  vector<Item> a;
  for (int i = 0; i < 3; i++) {
    a.push_back(Item(i));
  }
  Item::moves = Item::copies = 0;

  vector<Item> b(std::move(a));
  EXPECT_EQ(b.size(), 3u);
  EXPECT_EQ(a.size(), 0u);
  EXPECT_EQ(a.capacity(), 0u);

  vector<Item> c;
  c.push_back(Item(7));
  Item::moves = 0;
  c = std::move(b);
  EXPECT_EQ(c.size(), 3u);
  EXPECT_EQ(c[2].value, 2);
  EXPECT_TRUE(b.empty());
  EXPECT_EQ(Item::moves, 0); // no element moves, just pointers
  EXPECT_EQ(Item::copies, 0);
}

TEST_F(VectorRawMemory, PushBackOwnElementWhileGrowing) {
  std::string s = "this string is too long for small string optimization";
  vector<std::string> v;
  v.push_back(s);
  ASSERT_EQ(v.size(), v.capacity());
  v.push_back(v[0]);
  EXPECT_EQ(v[1], s);

  ASSERT_EQ(v.size(), v.capacity());
  v.push_back(std::move(v[0]));
  EXPECT_EQ(v[2], s);
}

TEST_F(VectorRawMemory, ResizeValueInitializes) {
  vector<int> nums;
  nums.resize(3);
  EXPECT_EQ(nums[0], 0);
  EXPECT_EQ(nums[2], 0);

  vector<std::string> words;
  words.resize(2);
  EXPECT_TRUE(words[1].empty());
}

TEST_F(VectorRawMemory, ResizeKeepsExistingElements) {
  vector<int> v;
  v.push_back(1);
  v.push_back(2);
  v.resize(5, 9);
  ASSERT_EQ(v.size(), 5u);
  EXPECT_EQ(v[0], 1);
  EXPECT_EQ(v[1], 2);
  EXPECT_EQ(v[4], 9);
}

TEST_F(VectorRawMemory, WorksWithStandardAlgorithms) {
  vector<int> v;
  for (int i = 5; i > 0; i--) {
    v.push_back(i);
  }
  std::sort(v.begin(), v.end());
  EXPECT_TRUE(std::is_sorted(v.cbegin(), v.cend()));
  EXPECT_EQ(std::accumulate(v.begin(), v.end(), 0), 15);
  EXPECT_EQ(v[0], 1);
}
