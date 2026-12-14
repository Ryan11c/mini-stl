#include "ministl/vector/basic.hpp"

#include <gtest/gtest.h>

#include <string>
#include <utility>

using ministl::step1::vector;

TEST(Vector, PushBack) {
  vector<int> v;
  for (int i = 0; i < 10; i++) {
    v.push_back(i);
  }
  EXPECT_EQ(v.size(), 10u);
  EXPECT_EQ(v[9], 9);
}

TEST(Vector, PushBackOwnElement) {
  // long string so it lives on the heap
  std::string s = "this string is too long for small string optimization";
  vector<std::string> v;
  v.push_back(s);
  v.push_back(v[0]);
  EXPECT_EQ(v[1], s);
}

TEST(Vector, PopBack) {
  vector<int> v;
  v.push_back(1);
  v.pop_back();
  EXPECT_TRUE(v.empty());
  EXPECT_THROW(v.pop_back(), std::out_of_range);
}

TEST(Vector, At) {
  vector<int> v;
  v.push_back(1);
  v.at(0) = 2;
  EXPECT_EQ(v[0], 2);
  EXPECT_THROW(v.at(1), std::out_of_range);
}

TEST(Vector, Copy) {
  vector<int> a;
  a.push_back(1);
  vector<int> b = a;
  b[0] = 2;
  EXPECT_EQ(a[0], 1);

  vector<int> c;
  c = a;
  EXPECT_EQ(c[0], 1);
}

TEST(Vector, Move) {
  vector<int> a;
  a.push_back(1);
  vector<int> b = std::move(a);
  EXPECT_EQ(b[0], 1);
  EXPECT_TRUE(a.empty());

  vector<int> c;
  c = std::move(b);
  EXPECT_EQ(c[0], 1);
  EXPECT_TRUE(b.empty());
}

TEST(Vector, Reserve) {
  vector<int> v;
  v.push_back(1);
  v.reserve(10);
  EXPECT_EQ(v.capacity(), 10u);
  EXPECT_EQ(v[0], 1);
}

TEST(Vector, Resize) {
  vector<int> v;
  v.resize(3, 7);
  EXPECT_EQ(v.size(), 3u);
  EXPECT_EQ(v[2], 7);
  v.resize(1);
  EXPECT_EQ(v.size(), 1u);
}

TEST(Vector, RangeFor) {
  vector<int> v;
  v.push_back(1);
  v.push_back(2);
  const vector<int> &cv = v;
  int sum = 0;
  for (int x : cv) {
    sum += x;
  }
  EXPECT_EQ(sum, 3);
}
