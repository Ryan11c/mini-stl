#include "ministl/vector/modifiers.hpp"
#include "vector/item.hpp"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using ministl::step3::vector;
using VectorModifiers = VectorTest;

namespace {
std::vector<int> contents(const vector<int> &v) {
  return std::vector<int>(v.begin(), v.end());
}

vector<int> make(int n) {
  vector<int> v;
  for (int i = 0; i < n; i++) {
    v.push_back(i);
  }
  return v;
}
} // namespace

TEST_F(VectorModifiers, EmplaceBackBuildsInPlace) {
  vector<Item> v;
  v.reserve(1);
  v.emplace_back(3, 4);
  EXPECT_EQ(v[0].value, 12);
  EXPECT_EQ(Item::copies, 0);
  EXPECT_EQ(Item::moves, 0);
}

TEST_F(VectorModifiers, EmplaceBackReturnsTheNewElement) {
  vector<std::string> v;
  std::string &s = v.emplace_back(3, 'x');
  EXPECT_EQ(s, "xxx");
  s += "y";
  EXPECT_EQ(v.back(), "xxxy");
}

TEST_F(VectorModifiers, EmplaceBackForwardsLvaluesAndRvalues) {
  vector<Item> v;
  v.reserve(2);
  Item a(1);
  v.emplace_back(a);
  EXPECT_EQ(Item::copies, 1);
  v.emplace_back(std::move(a));
  EXPECT_EQ(Item::moves, 1);
}

TEST_F(VectorModifiers, EmplaceBackOwnElementWhileGrowing) {
  std::string s = "this string is too long for small string optimization";
  vector<std::string> v;
  v.emplace_back(s);
  while (v.size() < v.capacity()) {
    v.emplace_back("filler");
  }
  v.emplace_back(v[0]);
  EXPECT_EQ(v.back(), s);
  EXPECT_EQ(v[0], s);
}

TEST_F(VectorModifiers, EmplaceBackLeavesVectorUnchangedWhenGrowingThrows) {
  vector<Fragile> v;
  v.reserve(4);
  for (int i = 0; i < 4; i++) {
    v.emplace_back(i);
  }
  Fragile::copies_left = 2;
  EXPECT_THROW(v.emplace_back(99), std::runtime_error);
  EXPECT_EQ(v.capacity(), 4u);
  ASSERT_EQ(v.size(), 4u);
  EXPECT_EQ(v[3].value, 3);
  EXPECT_EQ(Fragile::alive, 4);
}

TEST_F(VectorModifiers, InsertAtFrontMiddleAndEnd) {
  vector<int> v = make(3);
  v.insert(v.begin(), 10);
  EXPECT_EQ(contents(v), (std::vector<int>{10, 0, 1, 2}));
  v.insert(v.begin() + 2, 20);
  EXPECT_EQ(contents(v), (std::vector<int>{10, 0, 20, 1, 2}));
  v.insert(v.end(), 30);
  EXPECT_EQ(contents(v), (std::vector<int>{10, 0, 20, 1, 2, 30}));
}

TEST_F(VectorModifiers, InsertReturnsIteratorToNewElement) {
  vector<int> v = make(4);
  auto it = v.insert(v.begin() + 1, 7);
  EXPECT_EQ(it, v.begin() + 1);
  EXPECT_EQ(*it, 7);
}

TEST_F(VectorModifiers, InsertIntoEmpty) {
  vector<int> v;
  auto it = v.insert(v.begin(), 5);
  EXPECT_EQ(*it, 5);
  EXPECT_EQ(v.size(), 1u);
}

TEST_F(VectorModifiers, InsertOwnElement) {
  vector<std::string> full;
  full.reserve(3);
  full.push_back("a");
  full.push_back("b");
  full.push_back("c");
  full.insert(full.begin(), full.back());
  EXPECT_EQ(full[0], "c");
  EXPECT_EQ(full[3], "c");

  vector<std::string> roomy;
  roomy.reserve(10);
  roomy.push_back("a");
  roomy.push_back("b");
  roomy.insert(roomy.begin(), roomy[1]);
  EXPECT_EQ(roomy[0], "b");
  EXPECT_EQ(roomy[1], "a");
  EXPECT_EQ(roomy[2], "b");
}

TEST_F(VectorModifiers, InsertKeepsElementCountRight) {
  {
    vector<Item> v;
    for (int i = 0; i < 5; i++) {
      v.push_back(Item(i));
    }
    v.insert(v.begin() + 2, Item(42));
    EXPECT_EQ(Item::alive, 6);
    EXPECT_EQ(v[2].value, 42);
    EXPECT_EQ(v[5].value, 4);
  }
  EXPECT_EQ(Item::alive, 0);
}

TEST_F(VectorModifiers, EraseFrontMiddleAndLast) {
  vector<int> v = make(5);
  v.erase(v.begin());
  EXPECT_EQ(contents(v), (std::vector<int>{1, 2, 3, 4}));
  v.erase(v.begin() + 1);
  EXPECT_EQ(contents(v), (std::vector<int>{1, 3, 4}));
  v.erase(v.end() - 1);
  EXPECT_EQ(contents(v), (std::vector<int>{1, 3}));
}

TEST_F(VectorModifiers, EraseReturnsNextOrEnd) {
  vector<int> v = make(3);
  auto it = v.erase(v.begin());
  EXPECT_EQ(*it, 1);
  it = v.erase(v.end() - 1);
  EXPECT_EQ(it, v.end());
}

TEST_F(VectorModifiers, EraseDestroysOneElement) {
  vector<Item> v;
  for (int i = 0; i < 5; i++) {
    v.push_back(Item(i));
  }
  v.erase(v.begin() + 1);
  EXPECT_EQ(Item::alive, 4);
  EXPECT_EQ(v[1].value, 2);
}

TEST_F(VectorModifiers, EraseRange) {
  vector<int> v = make(10);
  auto it = v.erase(v.begin() + 2, v.begin() + 5);
  EXPECT_EQ(contents(v), (std::vector<int>{0, 1, 5, 6, 7, 8, 9}));
  EXPECT_EQ(*it, 5);
}

TEST_F(VectorModifiers, EraseEmptyRangeDoesNothing) {
  vector<int> v = make(3);
  auto it = v.erase(v.begin() + 1, v.begin() + 1);
  EXPECT_EQ(contents(v), (std::vector<int>{0, 1, 2}));
  EXPECT_EQ(it, v.begin() + 1);
}

TEST_F(VectorModifiers, EraseEverything) {
  vector<Item> v;
  for (int i = 0; i < 5; i++) {
    v.push_back(Item(i));
  }
  auto it = v.erase(v.begin(), v.end());
  EXPECT_EQ(it, v.end());
  EXPECT_TRUE(v.empty());
  EXPECT_EQ(Item::alive, 0);
}

TEST_F(VectorModifiers, EraseWhileLooping) {
  vector<int> v = make(10);
  for (auto it = v.begin(); it != v.end();) {
    if (*it % 2 == 0) {
      it = v.erase(it);
    } else {
      ++it;
    }
  }
  EXPECT_EQ(contents(v), (std::vector<int>{1, 3, 5, 7, 9}));
}

TEST_F(VectorModifiers, ClearKeepsCapacity) {
  vector<Item> v;
  for (int i = 0; i < 5; i++) {
    v.push_back(Item(i));
  }
  std::size_t cap = v.capacity();
  v.clear();
  EXPECT_TRUE(v.empty());
  EXPECT_EQ(v.capacity(), cap);
  EXPECT_EQ(Item::alive, 0);
}

TEST_F(VectorModifiers, FrontBackAndData) {
  vector<int> v = make(3);
  EXPECT_EQ(v.front(), 0);
  EXPECT_EQ(v.back(), 2);
  v.front() = 10;
  EXPECT_EQ(v.data()[0], 10);
  EXPECT_EQ(v.data(), &v[0]);

  const vector<int> &cv = v;
  EXPECT_EQ(cv.front(), 10);
  EXPECT_EQ(cv.back(), 2);
}
