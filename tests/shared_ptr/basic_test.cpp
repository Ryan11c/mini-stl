#include "ministl/shared_ptr/basic.hpp"

#include <type_traits>
#include <utility>

#include "tracked.hpp"

using ministl::step1::shared_ptr;

static_assert(std::is_copy_constructible_v<shared_ptr<int>>);
static_assert(std::is_nothrow_move_constructible_v<shared_ptr<int>>);
static_assert(std::is_nothrow_move_assignable_v<shared_ptr<int>>);
static_assert(!std::is_convertible_v<int *, shared_ptr<int>>,
              "constructor should be explicit");

using SharedStep1 = TrackedTest;

TEST_F(SharedStep1, StartsEmpty) {
  shared_ptr<Tracked> p;
  EXPECT_EQ(p.get(), nullptr);
  EXPECT_FALSE(p);
  EXPECT_EQ(p.use_count(), 0u);
}

TEST_F(SharedStep1, OwnsAndDeletesWhenItGoesOutOfScope) {
  {
    shared_ptr<Tracked> p(new Tracked(7));
    EXPECT_EQ(Tracked::alive, 1);
    EXPECT_EQ(p.use_count(), 1u);
    EXPECT_EQ(p->value, 7);
    EXPECT_EQ((*p).value, 7);
  }
  EXPECT_EQ(Tracked::alive, 0);
}

TEST_F(SharedStep1, CopyIncrementsCountAndSharesObject) {
  shared_ptr<Tracked> a(new Tracked);
  {
    shared_ptr<Tracked> b(a);
    EXPECT_EQ(a.get(), b.get());
    EXPECT_EQ(a.use_count(), 2u);
    EXPECT_EQ(b.use_count(), 2u);
  }
  EXPECT_EQ(a.use_count(), 1u);
  EXPECT_EQ(Tracked::alive, 1);
}

TEST_F(SharedStep1, LastOwnerDeletesObject) {
  auto *a = new shared_ptr<Tracked>(new Tracked);
  shared_ptr<Tracked> b(*a);
  delete a;
  EXPECT_EQ(Tracked::alive, 1);
  EXPECT_EQ(b.use_count(), 1u);
  b.reset();
  EXPECT_EQ(Tracked::alive, 0);
}

TEST_F(SharedStep1, CopyAssignReleasesOldValue) {
  shared_ptr<Tracked> a(new Tracked(1));
  shared_ptr<Tracked> b(new Tracked(2));
  b = a;
  EXPECT_EQ(Tracked::alive, 1);
  EXPECT_EQ(b->value, 1);
  EXPECT_EQ(a.use_count(), 2u);
}

TEST_F(SharedStep1, CopyAssignFromEmpty) {
  shared_ptr<Tracked> a;
  shared_ptr<Tracked> b(new Tracked);
  b = a;
  EXPECT_FALSE(b);
  EXPECT_EQ(b.use_count(), 0u);
  EXPECT_EQ(Tracked::alive, 0);
}

TEST_F(SharedStep1, CopyAssignBetweenSharedOwners) {
  shared_ptr<Tracked> a(new Tracked);
  shared_ptr<Tracked> b(a);
  b = a;
  EXPECT_EQ(a.use_count(), 2u);
  EXPECT_EQ(Tracked::alive, 1);
}

TEST_F(SharedStep1, SelfCopyAssign) {
  shared_ptr<Tracked> a(new Tracked(3));
  auto &alias = a;
  a = alias;
  EXPECT_EQ(a.use_count(), 1u);
  EXPECT_EQ(a->value, 3);
}

TEST_F(SharedStep1, MoveConstructLeavesSourceEmpty) {
  shared_ptr<Tracked> a(new Tracked);
  Tracked *raw = a.get();
  shared_ptr<Tracked> b(std::move(a));
  EXPECT_EQ(b.get(), raw);
  EXPECT_EQ(b.use_count(), 1u);
  EXPECT_FALSE(a); // NOLINT(bugprone-use-after-move)
  EXPECT_EQ(a.use_count(), 0u);
}

TEST_F(SharedStep1, MoveAssignReleasesOldValue) {
  shared_ptr<Tracked> a(new Tracked(1));
  shared_ptr<Tracked> b(new Tracked(2));
  b = std::move(a);
  EXPECT_EQ(Tracked::alive, 1);
  EXPECT_EQ(b->value, 1);
  EXPECT_FALSE(a); // NOLINT(bugprone-use-after-move)
}

TEST_F(SharedStep1, SelfMoveAssign) {
  shared_ptr<Tracked> a(new Tracked(4));
  auto &alias = a;
  a = std::move(alias);
  EXPECT_EQ(Tracked::alive, 1);
}

TEST_F(SharedStep1, ResetWithNewPointer) {
  shared_ptr<Tracked> a(new Tracked(1));
  shared_ptr<Tracked> b(a);
  a.reset(new Tracked(2));
  EXPECT_EQ(Tracked::alive, 2);
  EXPECT_EQ(a->value, 2);
  EXPECT_EQ(a.use_count(), 1u);
  EXPECT_EQ(b.use_count(), 1u);
}

TEST_F(SharedStep1, Swap) {
  shared_ptr<Tracked> a(new Tracked(1));
  shared_ptr<Tracked> b;
  a.swap(b);
  EXPECT_FALSE(a);
  EXPECT_EQ(b->value, 1);
}

struct Node {
  shared_ptr<Node> next;
};

TEST(SharedStep1Node, AssignFromObjectOwnedByThis) {
  shared_ptr<Node> head(new Node);
  head->next = shared_ptr<Node>(new Node);
  head = head->next;
  EXPECT_TRUE(head);
  EXPECT_EQ(head.use_count(), 1u);
}
