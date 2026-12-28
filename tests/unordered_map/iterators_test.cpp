#include "ministl/unordered_map/iterators.hpp"

#include <gtest/gtest.h>

#include <iterator>
#include <set>
#include <string>
#include <type_traits>
#include <utility>

using ministl::step2::unordered_map;

static_assert(std::forward_iterator<unordered_map<int, int>::iterator>);
static_assert(std::forward_iterator<unordered_map<int, int>::const_iterator>);

TEST(UnorderedMapIterators, EmptyMapBeginIsEnd) {
  unordered_map<int, int> m;
  EXPECT_EQ(m.begin(), m.end());
  const auto &cm = m;
  EXPECT_EQ(cm.begin(), cm.end());
}

TEST(UnorderedMapIterators, VisitsEveryElementOnce) {
  unordered_map<int, int> m;
  for (int i = 0; i < 500; i++) {
    m.insert(i, i * 10);
  }
  std::set<int> seen;
  for (const auto &kv : m) {
    EXPECT_EQ(kv.second, kv.first * 10);
    EXPECT_TRUE(seen.insert(kv.first).second) << "visited twice: " << kv.first;
  }
  EXPECT_EQ(seen.size(), 500u);
  EXPECT_EQ(std::distance(m.begin(), m.end()), 500);
}

// everything goes in one bucket
struct SameBucketHash {
  std::size_t operator()(int) const { return 0; }
};

TEST(UnorderedMapIterators, WalksWholeChainInOneBucket) {
  unordered_map<int, int, SameBucketHash> m;
  for (int i = 0; i < 10; i++) {
    m.insert(i, i);
  }
  EXPECT_EQ(std::distance(m.begin(), m.end()), 10);
}

TEST(UnorderedMapIterators, FindsElementInLastBucket) {
  unordered_map<int, int> m(64);
  m.insert(63, 1); // std::hash<int> is identity, so this is bucket 63
  auto it = m.begin();
  ASSERT_NE(it, m.end());
  EXPECT_EQ(it->first, 63);
  ++it;
  EXPECT_EQ(it, m.end());
}

TEST(UnorderedMapIterators, SkipsEmptyBucketsBetweenElements) {
  unordered_map<int, int> m(64);
  m.insert(0, 0);
  m.insert(30, 30);
  m.insert(63, 63);
  std::set<int> seen;
  for (const auto &kv : m) {
    seen.insert(kv.first);
  }
  EXPECT_EQ(seen, (std::set<int>{0, 30, 63}));
}

TEST(UnorderedMapIterators, CanModifyValues) {
  unordered_map<std::string, int> m;
  m.insert("a", 1);
  m.insert("b", 2);
  for (auto &kv : m) {
    kv.second *= 100;
  }
  EXPECT_EQ(m.at("a"), 100);
  EXPECT_EQ(m.at("b"), 200);
}

TEST(UnorderedMapIterators, ConstMapUsesConstIterator) {
  unordered_map<int, int> m;
  m.insert(1, 1);
  m.insert(2, 2);
  const auto &cm = m;
  static_assert(std::is_same_v<decltype(cm.begin()),
                               unordered_map<int, int>::const_iterator>);
  static_assert(
      std::is_same_v<decltype(*cm.begin()), const std::pair<const int, int> &>);
  int sum = 0;
  for (auto it = cm.cbegin(); it != cm.cend(); ++it) {
    sum += it->second;
  }
  EXPECT_EQ(sum, 3);
}

TEST(UnorderedMapIterators, IteratorConvertsToConstIterator) {
  using map = unordered_map<int, int>;
  static_assert(std::is_convertible_v<map::iterator, map::const_iterator>);
  static_assert(!std::is_convertible_v<map::const_iterator, map::iterator>);

  map m;
  m.insert(1, 1);
  map::const_iterator c = m.begin();
  EXPECT_EQ(c, m.begin()); // mixed comparison works both ways
  EXPECT_EQ(m.begin(), c);
  EXPECT_EQ(c->second, 1);
}

TEST(UnorderedMapIterators, PostIncrementReturnsOldPosition) {
  unordered_map<int, int> m;
  m.insert(1, 1);
  m.insert(2, 2);
  auto it = m.begin();
  auto old = it++;
  EXPECT_EQ(old, m.begin());
  EXPECT_NE(it, old);
}

TEST(UnorderedMapIterators, ErasingEverythingLeavesNothingToVisit) {
  unordered_map<int, int> m;
  for (int i = 0; i < 20; i++) {
    m.insert(i, i);
  }
  for (int i = 0; i < 20; i++) {
    m.erase(i);
  }
  EXPECT_EQ(m.begin(), m.end());
}

TEST(UnorderedMapIterators, FindReturnsIteratorOrEnd) {
  unordered_map<std::string, int> m;
  m.insert("apple", 3);
  auto it = m.find("apple");
  ASSERT_NE(it, m.end());
  EXPECT_EQ(it->first, "apple");
  EXPECT_EQ(it->second, 3);
  EXPECT_EQ(m.find("pear"), m.end());

  it->second = 10;
  EXPECT_EQ(m.at("apple"), 10);
}

TEST(UnorderedMapIterators, FindOnConstMap) {
  unordered_map<int, int> m;
  m.insert(1, 100);
  const auto &cm = m;
  auto it = cm.find(1);
  static_assert(
      std::is_same_v<decltype(it), unordered_map<int, int>::const_iterator>);
  ASSERT_NE(it, cm.end());
  EXPECT_EQ(it->second, 100);
  EXPECT_EQ(cm.find(2), cm.end());
}

TEST(UnorderedMapIterators, InsertReturnsWhereTheElementIs) {
  unordered_map<int, int> m;
  auto [it, inserted] = m.insert(1, 10);
  EXPECT_TRUE(inserted);
  EXPECT_EQ(it->first, 1);
  EXPECT_EQ(it->second, 10);

  auto [same, again] = m.insert(1, 99);
  EXPECT_FALSE(again);
  EXPECT_EQ(same, it);
  EXPECT_EQ(same->second, 10); // old value kept
}

TEST(UnorderedMapIterators, InsertIteratorSurvivesRehash) {
  unordered_map<int, int> m(1);
  m.insert(0, 0);
  // this insert triggers a rehash, so the bucket has to be worked out after it
  auto [it, inserted] = m.insert(1, 1);
  ASSERT_TRUE(inserted);
  EXPECT_EQ(it->first, 1);
  EXPECT_EQ(std::distance(it, m.end()) + std::distance(m.begin(), it), 2);
}

TEST(UnorderedMapIterators, EraseReturnsNextElement) {
  unordered_map<int, int> m;
  m.insert(1, 1);
  m.insert(2, 2);
  m.insert(3, 3);
  auto it = m.begin();
  auto after = std::next(it);
  EXPECT_EQ(m.erase(it), after);
  EXPECT_EQ(m.size(), 2u);
}

TEST(UnorderedMapIterators, EraseLastElementReturnsEnd) {
  unordered_map<int, int> m;
  m.insert(1, 1);
  EXPECT_EQ(m.erase(m.begin()), m.end());
  EXPECT_TRUE(m.empty());
}

TEST(UnorderedMapIterators, EraseWhileLooping) {
  unordered_map<int, int> m;
  for (int i = 0; i < 100; i++) {
    m.insert(i, i);
  }
  for (auto it = m.begin(); it != m.end();) {
    if (it->first % 2 == 1) {
      it = m.erase(it);
    } else {
      ++it;
    }
  }
  EXPECT_EQ(m.size(), 50u);
  for (const auto &kv : m) {
    EXPECT_EQ(kv.first % 2, 0);
  }
}

TEST(UnorderedMapIterators, EraseHeadMiddleAndTailOfChain) {
  unordered_map<int, int, SameBucketHash> m;
  for (int i = 0; i < 5; i++) {
    m.insert(i, i);
  }
  m.erase(m.begin()); // head
  m.erase(m.find(2)); // somewhere in the middle
  auto last = m.begin();
  while (std::next(last) != m.end()) {
    ++last;
  }
  m.erase(last); // tail
  EXPECT_EQ(m.size(), 2u);
  EXPECT_EQ(std::distance(m.begin(), m.end()), 2);
}

TEST(UnorderedMapIterators, EraseTakesConstIterator) {
  unordered_map<int, int> m;
  m.insert(1, 1);
  m.insert(2, 2);
  unordered_map<int, int>::const_iterator c = m.find(1);
  auto it = m.erase(c);
  static_assert(
      std::is_same_v<decltype(it), unordered_map<int, int>::iterator>);
  EXPECT_FALSE(m.contains(1));
  EXPECT_EQ(m.size(), 1u);
}
