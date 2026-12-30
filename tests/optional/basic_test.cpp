#include "ministl/optional/basic.hpp"
#include "vector/item.hpp"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

using ministl::step1::bad_optional_access;
using ministl::step1::nullopt;
using ministl::step1::optional;
using OptionalBasic = VectorTest; // checks for leaks after each test

static_assert(!std::is_convertible_v<optional<int>, bool>);
static_assert(std::is_nothrow_move_constructible_v<optional<std::string>>);
static_assert(std::is_nothrow_move_assignable_v<optional<std::string>>);

TEST_F(OptionalBasic, EmptyBuildsNoValue) {
  optional<Item> a;
  optional<Item> b = nullopt;
  EXPECT_FALSE(a.has_value());
  EXPECT_FALSE(b);
  EXPECT_EQ(Item::alive, 0);
}

TEST_F(OptionalBasic, ConstructFromValue) {
  Item item(5);
  optional<Item> copied(item);
  EXPECT_TRUE(copied.has_value());
  EXPECT_EQ(copied->value, 5);
  EXPECT_EQ(Item::copies, 1);
  EXPECT_EQ(Item::moves, 0);

  optional<Item> moved(std::move(item));
  EXPECT_EQ((*moved).value, 5);
  EXPECT_EQ(Item::copies, 1);
  EXPECT_EQ(Item::moves, 1);
}

TEST_F(OptionalBasic, Reset) {
  optional<Item> o(Item(1));
  EXPECT_EQ(Item::alive, 1);
  o.reset();
  EXPECT_FALSE(o);
  EXPECT_EQ(Item::alive, 0);
  o.reset();
  EXPECT_EQ(Item::alive, 0);
}

TEST_F(OptionalBasic, AssignNullopt) {
  optional<Item> o(Item(1));
  o = nullopt;
  EXPECT_FALSE(o);
  EXPECT_EQ(Item::alive, 0);
}

TEST_F(OptionalBasic, CopyConstructor) {
  optional<std::string> a(std::string("hi"));
  optional<std::string> b = a;
  *b += "!";
  EXPECT_EQ(*a, "hi");
  EXPECT_EQ(*b, "hi!");

  optional<std::string> empty;
  optional<std::string> c = empty;
  EXPECT_FALSE(c);
}

TEST_F(OptionalBasic, MoveConstructor) {
  optional<std::unique_ptr<int>> a(std::make_unique<int>(3));
  optional<std::unique_ptr<int>> b = std::move(a);
  ASSERT_TRUE(b);
  EXPECT_EQ(**b, 3);
  // still has a value, it's just been moved from
  ASSERT_TRUE(a);
  EXPECT_EQ(*a, nullptr);
}

TEST_F(OptionalBasic, CopyAssignmentAllFourCases) {
  const optional<Item> full(Item(7));
  const optional<Item> empty;

  optional<Item> a(Item(1));
  a = full;
  ASSERT_TRUE(a);
  EXPECT_EQ(a->value, 7);
  a = empty;
  EXPECT_FALSE(a);
  a = empty;
  EXPECT_FALSE(a);
  a = full;
  ASSERT_TRUE(a);
  EXPECT_EQ(a->value, 7);
  EXPECT_EQ(Item::alive, 2);
}

TEST_F(OptionalBasic, MoveAssignmentAllFourCases) {
  optional<Item> a(Item(1));
  a = optional<Item>(Item(7));
  ASSERT_TRUE(a);
  EXPECT_EQ(a->value, 7);
  a = optional<Item>();
  EXPECT_FALSE(a);
  a = optional<Item>();
  EXPECT_FALSE(a);
  a = optional<Item>(Item(8));
  ASSERT_TRUE(a);
  EXPECT_EQ(a->value, 8);
  EXPECT_EQ(Item::alive, 1);
}

TEST_F(OptionalBasic, SelfAssignment) {
  optional<std::string> a(std::string("hi"));
  auto &same = a;
  a = same;
  ASSERT_TRUE(a);
  EXPECT_EQ(*a, "hi");
}

TEST_F(OptionalBasic, CopyAssignmentStaysEmptyWhenCopyThrows) {
  optional<Fragile> full;
  full.emplace(1);
  optional<Fragile> a;
  Fragile::copies_left = 0;
  EXPECT_THROW(a = full, std::runtime_error);
  EXPECT_FALSE(a);
}

TEST_F(OptionalBasic, EmplaceBuildsInPlace) {
  optional<Item> o;
  Item &item = o.emplace(3, 4);
  EXPECT_EQ(&item, &*o);
  EXPECT_EQ(o->value, 12);
  EXPECT_EQ(Item::copies + Item::moves, 0);

  o.emplace(5);
  EXPECT_EQ(o->value, 5);
  EXPECT_EQ(Item::alive, 1);
}

TEST_F(OptionalBasic, EmplaceEndsUpEmptyWhenConstructorThrows) {
  Fragile source(1);
  optional<Fragile> o;
  o.emplace(2);
  Fragile::copies_left = 0;
  EXPECT_THROW(o.emplace(source), std::runtime_error);
  EXPECT_FALSE(o);
  EXPECT_EQ(Fragile::alive, 1);
}

TEST_F(OptionalBasic, Value) {
  optional<int> o(1);
  o.value() = 2;
  const optional<int> &co = o;
  EXPECT_EQ(co.value(), 2);

  optional<int> empty;
  const optional<int> &cempty = empty;
  EXPECT_THROW(empty.value(), bad_optional_access);
  EXPECT_THROW(cempty.value(), bad_optional_access);
  EXPECT_THROW(std::move(empty).value(), bad_optional_access);
}

TEST_F(OptionalBasic, ValueMovesOutOfRvalue) {
  optional<std::unique_ptr<int>> o(std::make_unique<int>(4));
  std::unique_ptr<int> p = std::move(o).value();
  EXPECT_EQ(*p, 4);
}

TEST_F(OptionalBasic, ValueOr) {
  optional<std::string> full(std::string("hi"));
  optional<std::string> empty;
  EXPECT_EQ(full.value_or("fallback"), "hi");
  EXPECT_EQ(empty.value_or("fallback"), "fallback");
  EXPECT_EQ(*full, "hi");

  optional<std::unique_ptr<int>> o(std::make_unique<int>(4));
  std::unique_ptr<int> p = std::move(o).value_or(nullptr);
  ASSERT_TRUE(p);
  EXPECT_EQ(*p, 4);
}

TEST_F(OptionalBasic, Swap) {
  optional<Item> a(Item(1));
  optional<Item> b(Item(2));
  swap(a, b);
  EXPECT_EQ(a->value, 2);
  EXPECT_EQ(b->value, 1);

  optional<Item> empty;
  swap(a, empty);
  EXPECT_FALSE(a);
  ASSERT_TRUE(empty);
  EXPECT_EQ(empty->value, 2);
  swap(a, empty);
  EXPECT_FALSE(empty);
  ASSERT_TRUE(a);
  EXPECT_EQ(a->value, 2);
  EXPECT_EQ(Item::alive, 2);
}
