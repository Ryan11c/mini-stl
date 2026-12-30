#include "ministl/vector/complete.hpp"
#include "vector/item.hpp"

#include <gtest/gtest.h>

#include <compare>
#include <iterator>
#include <list>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using ministl::vector;
using VectorComplete = VectorTest;

namespace {
const std::string kLong =
    "this string is too long for small string optimization";

struct NoCompare {};
} // namespace

static_assert(!std::is_convertible_v<std::size_t, vector<int>>);
static_assert(std::is_nothrow_move_constructible_v<vector<int>>);
static_assert(std::is_nothrow_move_assignable_v<vector<int>>);
static_assert(std::is_nothrow_swappable_v<vector<int>>);
static_assert(std::three_way_comparable<vector<int>, std::strong_ordering>);
static_assert(!std::three_way_comparable<vector<NoCompare>>);

TEST_F(VectorComplete, CountConstructor) {
  vector<int> v(3);
  EXPECT_EQ(v, (vector<int>{0, 0, 0}));

  vector<Item> items(4);
  EXPECT_EQ(Item::alive, 4);
  EXPECT_EQ(Item::copies, 0);

  vector<int> none(0);
  EXPECT_TRUE(none.empty());
  EXPECT_EQ(none.data(), nullptr);
}

TEST_F(VectorComplete, CountValueConstructor) {
  vector<int> v(3, 5);
  EXPECT_EQ(v, (vector<int>{5, 5, 5}));
}

TEST_F(VectorComplete, RangeConstructor) {
  std::list<int> list{1, 2, 3};
  vector<int> v(list.begin(), list.end());
  EXPECT_EQ(v, (vector<int>{1, 2, 3}));
  EXPECT_EQ(v.capacity(), 3u);

  vector<int> empty(list.end(), list.end());
  EXPECT_TRUE(empty.empty());
}

TEST_F(VectorComplete, RangeConstructorSinglePassIterator) {
  std::istringstream in("1 2 3 4 5");
  vector<int> v(std::istream_iterator<int>(in), std::istream_iterator<int>{});
  EXPECT_EQ(v, (vector<int>{1, 2, 3, 4, 5}));
}

TEST_F(VectorComplete, InitializerList) {
  vector<int> v{3, 5};
  ASSERT_EQ(v.size(), 2u);
  EXPECT_EQ(v[0], 3);
  EXPECT_EQ(v[1], 5);
}

// the fixture checks that the elements already built get destroyed
TEST_F(VectorComplete, ConstructorsCleanUpWhenCopyThrows) {
  Fragile value(1);
  Fragile::copies_left = 3;
  EXPECT_THROW(vector<Fragile>(5, value), std::runtime_error);
  EXPECT_EQ(Fragile::alive, 1);

  Fragile::copies_left = -1;
  std::list<Fragile> list{1, 2, 3};
  Fragile::copies_left = 2;
  EXPECT_THROW(vector<Fragile>(list.begin(), list.end()), std::runtime_error);
  EXPECT_EQ(Fragile::alive, 4);
}

TEST_F(VectorComplete, EmplaceFrontMiddleAndEnd) {
  vector<std::string> v{"a", "b"};
  auto it = v.emplace(v.begin(), 2u, 'x');
  EXPECT_EQ(it, v.begin());
  it = v.emplace(v.begin() + 2, 2u, 'y');
  EXPECT_EQ(it, v.begin() + 2);
  it = v.emplace(v.end(), 2u, 'z');
  EXPECT_EQ(it, v.end() - 1);
  EXPECT_EQ(v, (vector<std::string>{"xx", "a", "yy", "b", "zz"}));
}

TEST_F(VectorComplete, EmplaceIntoEmpty) {
  vector<int> v;
  EXPECT_EQ(*v.emplace(v.begin(), 7), 7);
  EXPECT_EQ(v.size(), 1u);
}

TEST_F(VectorComplete, EmplaceOwnElement) {
  vector<std::string> v{"a", "b", kLong};
  ASSERT_EQ(v.size(), v.capacity());
  v.emplace(v.begin(), v.back());
  EXPECT_EQ(v, (vector<std::string>{kLong, "a", "b", kLong}));

  v.reserve(10);
  v.emplace(v.begin() + 1, v[2]);
  EXPECT_EQ(v, (vector<std::string>{kLong, "b", "a", "b", kLong}));
}

TEST_F(VectorComplete, InsertRvalueMoves) {
  vector<Item> v(3);
  Item::copies = 0;
  v.insert(v.begin() + 1, Item(9));
  EXPECT_EQ(v[1].value, 9);
  EXPECT_EQ(Item::copies, 0);
}

// every position and count against std::vector, with and without room to spare
TEST_F(VectorComplete, InsertCountMatchesStd) {
  for (std::size_t extra : {0u, 20u}) {
    for (std::ptrdiff_t pos = 0; pos <= 5; pos++) {
      for (std::size_t count = 0; count <= 8; count++) {
        SCOPED_TRACE(testing::Message() << "extra " << extra << " pos " << pos
                                        << " count " << count);
        std::vector<std::string> expected{"a", "b", "c", "d", "e"};
        vector<std::string> v(expected.begin(), expected.end());
        v.reserve(v.size() + extra);

        expected.insert(expected.begin() + pos, count, kLong);
        auto it = v.insert(v.begin() + pos, count, kLong);

        EXPECT_EQ(it, v.begin() + pos);
        EXPECT_EQ(std::vector<std::string>(v.begin(), v.end()), expected);
      }
    }
  }
}

TEST_F(VectorComplete, InsertCountOwnElement) {
  vector<std::string> v{"a", kLong};
  v.insert(v.begin(), 2, v[1]);
  EXPECT_EQ(v, (vector<std::string>{kLong, kLong, "a", kLong}));

  v.reserve(20);
  v.insert(v.begin(), 1, v[2]);
  EXPECT_EQ(v, (vector<std::string>{"a", kLong, kLong, "a", kLong}));
}

TEST_F(VectorComplete, InsertCountDoesNotLeakWhenCopyThrows) {
  // 0 is the local copy, 1 and 2 are copies into raw memory, 3 is the shift
  for (int copies = 0; copies <= 3; copies++) {
    SCOPED_TRACE(copies);
    vector<Fragile> v;
    v.reserve(10);
    v.emplace_back(1);
    v.emplace_back(2);
    Fragile value(3);

    Fragile::copies_left = copies;
    EXPECT_THROW(v.insert(v.begin() + 1, 3, value), std::runtime_error);
    Fragile::copies_left = -1;
    EXPECT_EQ(static_cast<std::size_t>(Fragile::alive), v.size() + 1);
  }
}

TEST_F(VectorComplete, ShrinkToFit) {
  vector<Item> v(3);
  v.reserve(10);
  v[2].value = 7;
  v.shrink_to_fit();
  EXPECT_EQ(v.capacity(), 3u);
  EXPECT_EQ(v.size(), 3u);
  EXPECT_EQ(v[2].value, 7);
  EXPECT_EQ(Item::copies, 0);

  const Item *before = v.data();
  v.shrink_to_fit();
  EXPECT_EQ(v.data(), before);
}

TEST_F(VectorComplete, ShrinkToFitEmptyFreesTheBuffer) {
  vector<int> v{1, 2, 3};
  v.clear();
  v.shrink_to_fit();
  EXPECT_EQ(v.capacity(), 0u);
  EXPECT_EQ(v.data(), nullptr);
  v.push_back(1);
  EXPECT_EQ(v[0], 1);
}

TEST_F(VectorComplete, ShrinkToFitLeavesVectorUnchangedWhenCopyThrows) {
  vector<Fragile> v;
  v.reserve(10);
  for (int i = 0; i < 3; i++) {
    v.emplace_back(i);
  }
  Fragile::copies_left = 1;
  EXPECT_THROW(v.shrink_to_fit(), std::runtime_error);
  EXPECT_EQ(v.capacity(), 10u);
  ASSERT_EQ(v.size(), 3u);
  EXPECT_EQ(v[2].value, 2);
}

TEST_F(VectorComplete, ResizeWithOwnElement) {
  vector<std::string> v{kLong};
  v.resize(5, v[0]);
  EXPECT_EQ(v, vector<std::string>(5, kLong));
}

TEST_F(VectorComplete, Equality) {
  vector<int> v{1, 2, 3};
  EXPECT_EQ(v, (vector<int>{1, 2, 3}));
  EXPECT_NE(v, (vector<int>{1, 2, 4}));
  EXPECT_NE(v, (vector<int>{1, 2}));
  EXPECT_EQ(vector<int>(), vector<int>());

  vector<int> roomy = v;
  roomy.reserve(50);
  EXPECT_EQ(v, roomy);
}

TEST_F(VectorComplete, Ordering) {
  EXPECT_LT((vector<int>{1, 2}), (vector<int>{1, 3}));
  EXPECT_LT((vector<int>{1, 3}), (vector<int>{2}));
  EXPECT_LT((vector<int>{1, 2}), (vector<int>{1, 2, 0}));
  EXPECT_LT(vector<int>(), (vector<int>{0}));
  EXPECT_GE((vector<int>{1, 2}), (vector<int>{1, 2}));
}

TEST_F(VectorComplete, Swap) {
  vector<int> a{1, 2};
  vector<int> b{3};
  const int *a_data = a.data();
  swap(a, b);
  EXPECT_EQ(a, (vector<int>{3}));
  EXPECT_EQ(b, (vector<int>{1, 2}));
  EXPECT_EQ(b.data(), a_data);
}
