#include "ministl/unique_ptr/release_reset.hpp"

#include <string>
#include <utility>

#include "tracked.hpp"

using ministl::step2::make_unique;
using ministl::step2::unique_ptr;

using Step2 = TrackedTest;

TEST_F(Step2, NullptrWorks) {
  unique_ptr<Tracked> p = nullptr;
  EXPECT_FALSE(p);
  p = unique_ptr<Tracked>(new Tracked);
  p = nullptr;
  EXPECT_EQ(Tracked::alive, 0);
}

TEST_F(Step2, ReleaseHandsBackOwnership) {
  unique_ptr<Tracked> p(new Tracked);
  Tracked *raw = p.release();
  EXPECT_FALSE(p);
  EXPECT_EQ(Tracked::alive, 1);
  delete raw;
}

TEST_F(Step2, ResetReplacesAndDeletes) {
  unique_ptr<Tracked> p(new Tracked(1));
  p.reset(new Tracked(2));
  EXPECT_EQ(Tracked::alive, 1);
  EXPECT_EQ(p->value, 2);
  p.reset();
  EXPECT_FALSE(p);
}

TEST_F(Step2, Swap) {
  unique_ptr<Tracked> a(new Tracked(1));
  unique_ptr<Tracked> b(new Tracked(2));
  a.swap(b);
  EXPECT_EQ(a->value, 2);
  EXPECT_EQ(b->value, 1);
}

TEST_F(Step2, SelfMoveIsSafe) {
  unique_ptr<Tracked> a(new Tracked);
  auto &same = a;
  a = std::move(same);
}

TEST(Step2MakeUnique, ForwardsArguments) {
  auto s = make_unique<std::string>(std::size_t{3}, 'x');
  EXPECT_EQ(*s, "xxx");
}
