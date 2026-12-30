#include "ministl/string/basic.hpp"

#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

using ministl::step1::string;

namespace {
// also checks the '\0', so use this instead of comparing directly
std::string_view view(const string &s) {
  EXPECT_EQ(s.c_str()[s.size()], '\0');
  EXPECT_LE(s.size(), s.capacity());
  return {s.c_str(), s.size()};
}
} // namespace

static_assert(std::is_nothrow_move_constructible_v<string>);
static_assert(std::is_nothrow_move_assignable_v<string>);

TEST(StringBasic, DefaultIsEmpty) {
  string s;
  EXPECT_TRUE(s.empty());
  EXPECT_STREQ(s.c_str(), "");
}

TEST(StringBasic, Constructors) {
  EXPECT_EQ(view(string("hello")), "hello");
  EXPECT_EQ(view(string("")), "");
  EXPECT_EQ(view(string("hello", 2)), "he");
  EXPECT_EQ(view(string(3, 'x')), "xxx");
}

TEST(StringBasic, KeepsNullCharsInTheMiddle) {
  string s("a\0b", 3);
  EXPECT_EQ(s.size(), 3u);
  string copy = s;
  EXPECT_EQ(view(copy), std::string_view("a\0b", 3));
}

TEST(StringBasic, Copy) {
  string a("hello");
  string b = a;
  b[0] = 'j';
  EXPECT_EQ(view(a), "hello");
  EXPECT_EQ(view(b), "jello");

  string c("old");
  c = a;
  EXPECT_EQ(view(c), "hello");
  auto &same = c;
  c = same;
  EXPECT_EQ(view(c), "hello");

  string empty;
  c = empty;
  EXPECT_EQ(view(c), "");
}

TEST(StringBasic, MoveStealsTheBuffer) {
  string a("hello");
  const char *buffer = a.c_str();
  string b = std::move(a);
  EXPECT_EQ(b.c_str(), buffer);
  EXPECT_EQ(view(a), "");

  string c("old");
  c = std::move(b);
  EXPECT_EQ(c.c_str(), buffer);
  EXPECT_EQ(view(c), "hello");

  a = "reused";
  EXPECT_EQ(view(a), "reused");
}

TEST(StringBasic, SelfMoveAssignment) {
  string s("hello");
  auto &same = s;
  s = std::move(same);
  EXPECT_EQ(view(s), "hello");
}

TEST(StringBasic, At) {
  string s("abc");
  s.at(1) = 'x';
  const string &cs = s;
  EXPECT_EQ(cs.at(1), 'x');
  EXPECT_THROW(s.at(3), std::out_of_range);
  EXPECT_THROW(cs.at(3), std::out_of_range);
}

TEST(StringBasic, Reserve) {
  string s("abc");
  s.reserve(50);
  EXPECT_GE(s.capacity(), 50u);
  EXPECT_EQ(view(s), "abc");
  std::size_t cap = s.capacity();
  s.reserve(1);
  EXPECT_EQ(s.capacity(), cap);

  string empty;
  empty.reserve(10);
  EXPECT_EQ(view(empty), "");
}

TEST(StringBasic, Resize) {
  string s("abc");
  s.resize(5, 'x');
  EXPECT_EQ(view(s), "abcxx");
  s.resize(2);
  EXPECT_EQ(view(s), "ab");
  s.resize(3);
  EXPECT_EQ(view(s), std::string_view("ab\0", 3));

  string empty;
  empty.resize(0);
  EXPECT_EQ(view(empty), "");
}

TEST(StringBasic, ClearKeepsCapacity) {
  string s("abc");
  std::size_t cap = s.capacity();
  s.clear();
  EXPECT_EQ(view(s), "");
  EXPECT_EQ(s.capacity(), cap);

  string empty;
  empty.clear();
  EXPECT_EQ(view(empty), "");
}

TEST(StringBasic, PushBackAndPopBack) {
  string s;
  s.push_back('a');
  s.push_back('b');
  EXPECT_EQ(view(s), "ab");
  s.pop_back();
  EXPECT_EQ(view(s), "a");
  s.pop_back();
  EXPECT_THROW(s.pop_back(), std::out_of_range);
}

TEST(StringBasic, PushBackRarelyReallocates) {
  string s;
  int growths = 0;
  std::size_t cap = s.capacity();
  for (int i = 0; i < 1000; i++) {
    s.push_back('x');
    if (s.capacity() != cap) {
      cap = s.capacity();
      growths++;
    }
  }
  EXPECT_EQ(s.size(), 1000u);
  EXPECT_LE(growths, 12);
}

TEST(StringBasic, Append) {
  string s;
  s.append("hello").append(" world!!", 6);
  EXPECT_EQ(view(s), "hello world");
  s += string(" a");
  s += "b";
  s += 'c';
  EXPECT_EQ(view(s), "hello world abc");
  s.append("");
  EXPECT_EQ(view(s), "hello world abc");
}

TEST(StringBasic, AppendItself) {
  string s("abc");
  s.append(s);
  EXPECT_EQ(view(s), "abcabc");
  s.append(s.c_str() + 1, 2);
  EXPECT_EQ(view(s), "abcabcbc");

  s.reserve(100);
  s += s;
  EXPECT_EQ(view(s), "abcabcbcabcabcbc");
}

TEST(StringBasic, Plus) {
  string a("a");
  EXPECT_EQ(view(a + "b" + string("c")), "abc");
  EXPECT_EQ(view("x" + a), "xa");
  EXPECT_EQ(view(a), "a");
}

TEST(StringBasic, Equality) {
  EXPECT_TRUE(string("abc") == string("abc"));
  EXPECT_TRUE(string("abc") == "abc");
  EXPECT_TRUE(string() == "");
  EXPECT_TRUE(string("abc") != "abd");
  EXPECT_TRUE(string("abc") != "ab");
  EXPECT_FALSE(string("a\0b", 3) == string("a\0c", 3));
}

TEST(StringBasic, Ordering) {
  EXPECT_TRUE(string("abc") < string("abd"));
  EXPECT_TRUE(string("ab") < string("abc"));
  EXPECT_TRUE(string("b") > string("abc"));
  EXPECT_TRUE(string() < string("a"));
  EXPECT_TRUE(string("abc") <= string("abc"));
  EXPECT_TRUE(string("a") < string("\x80"));
}

TEST(StringBasic, IterateAndPrint) {
  string s("abc");
  for (char &c : s) {
    c = static_cast<char>(c + 1);
  }
  std::ostringstream out;
  out << s;
  EXPECT_EQ(out.str(), "bcd");
}
