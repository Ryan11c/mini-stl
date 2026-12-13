#include "ministl/unique_ptr/basic.hpp"

#include <type_traits>
#include <utility>

#include "tracked.hpp"

using ministl::step1::unique_ptr;

static_assert(!std::is_copy_constructible_v<unique_ptr<int>>);
static_assert(!std::is_copy_assignable_v<unique_ptr<int>>);
static_assert(!std::is_convertible_v<int *, unique_ptr<int>>,
              "constructor should be explicit");

using Step1 = TrackedTest;

TEST_F(Step1, StartsEmpty) {
  unique_ptr<Tracked> p;
  EXPECT_EQ(p.get(), nullptr);
  EXPECT_FALSE(p);
}

TEST_F(Step1, DeletesWhenItGoesOutOfScope) {
  {
    unique_ptr<Tracked> p(new Tracked(7));
    EXPECT_EQ(Tracked::alive, 1);
    EXPECT_EQ(p->value, 7);
    EXPECT_EQ((*p).value, 7);
  }
  EXPECT_EQ(Tracked::alive, 0);
}

TEST_F(Step1, MoveConstructLeavesSourceEmpty) {
  unique_ptr<Tracked> a(new Tracked);
  Tracked *raw = a.get();
  unique_ptr<Tracked> b(std::move(a));
  EXPECT_EQ(b.get(), raw);
  EXPECT_FALSE(a); // NOLINT(bugprone-use-after-move)
}

TEST_F(Step1, MoveAssignDeletesOldObject) {
  unique_ptr<Tracked> a(new Tracked(1));
  unique_ptr<Tracked> b(new Tracked(2));
  b = std::move(a);
  EXPECT_EQ(Tracked::alive, 1);
  EXPECT_EQ(b->value, 1);
}

TEST_F(Step1, SelfMoveIsSafe) {
  unique_ptr<Tracked> a(new Tracked);
  auto &same = a;
  a = std::move(same);
  EXPECT_TRUE(a);
}
