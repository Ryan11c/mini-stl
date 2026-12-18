#include "ministl/shared_ptr/weak.hpp"

#include <gtest/gtest.h>

#include "tracked.hpp"

using ministl::step4::shared_ptr;
using ministl::step4::weak_ptr;

namespace {
struct Child;

struct Parent : Tracked {
  shared_ptr<Child> child;
};

struct Child : Tracked {
  weak_ptr<Parent> parent;
};
} // namespace

using WeakStep4 = TrackedTest;

TEST_F(WeakStep4, EmptyIsExpired) {
  weak_ptr<Tracked> w;
  EXPECT_EQ(w.use_count(), 0u);
  EXPECT_TRUE(w.expired());
  EXPECT_FALSE(w.lock());

  // empty shared_ptr and copies of empty weak_ptr are fine too
  weak_ptr<Tracked> from_empty = shared_ptr<Tracked>();
  weak_ptr<Tracked> copy(w);
  EXPECT_TRUE(from_empty.expired());
  EXPECT_TRUE(copy.expired());
}

TEST_F(WeakStep4, DoesNotChangeStrongCount) {
  shared_ptr<Tracked> s(new Tracked);
  weak_ptr<Tracked> w(s);
  weak_ptr<Tracked> w2(w);
  EXPECT_EQ(s.use_count(), 1u);
  EXPECT_EQ(w.use_count(), 1u);
  EXPECT_FALSE(w2.expired());
}

TEST_F(WeakStep4, OutlivesTheObject) {
  weak_ptr<Tracked> w;
  {
    shared_ptr<Tracked> s(new Tracked);
    w = s;
    EXPECT_EQ(Tracked::alive, 1);
  }
  // object is gone but the block is still around for w
  EXPECT_EQ(Tracked::alive, 0);
  EXPECT_TRUE(w.expired());
  EXPECT_FALSE(w.lock());
}

TEST_F(WeakStep4, LockSharesOwnership) {
  shared_ptr<Tracked> s(new Tracked(7));
  weak_ptr<Tracked> w(s);

  shared_ptr<Tracked> locked = w.lock();
  ASSERT_TRUE(locked);
  EXPECT_EQ(locked.get(), s.get());
  EXPECT_EQ(locked->value, 7);
  EXPECT_EQ(s.use_count(), 2u);

  // locked keeps the object alive after s lets go
  s.reset();
  EXPECT_FALSE(w.expired());
  EXPECT_EQ(Tracked::alive, 1);
  locked.reset();
  EXPECT_TRUE(w.expired());
}

TEST_F(WeakStep4, DeleterRunsOnceOnLastStrong) {
  int calls = 0;
  weak_ptr<Tracked> w;
  {
    shared_ptr<Tracked> s(new Tracked, [&calls](Tracked *p) {
      ++calls;
      delete p;
    });
    w = s;
  }
  EXPECT_EQ(calls, 1);
  w.reset();
  EXPECT_EQ(calls, 1);
}

TEST_F(WeakStep4, CopyMoveAssignKeepCounts) {
  shared_ptr<Tracked> s(new Tracked);
  weak_ptr<Tracked> a(s);
  weak_ptr<Tracked> b;
  b = a;
  weak_ptr<Tracked> c(std::move(a));
  EXPECT_TRUE(a.expired());
  weak_ptr<Tracked> d;
  d = std::move(b);
  EXPECT_TRUE(b.expired());

  c.swap(d);
  EXPECT_EQ(c.use_count(), 1u);
  EXPECT_EQ(d.use_count(), 1u);
  EXPECT_EQ(s.use_count(), 1u);

  // self assignment shouldn't free anything
  weak_ptr<Tracked> &alias = c;
  c = alias;
  EXPECT_EQ(c.use_count(), 1u);
}

TEST_F(WeakStep4, BreaksCycle) {
  {
    shared_ptr<Parent> p(new Parent);
    shared_ptr<Child> c(new Child);
    p->child = c;
    c->parent = p;
    EXPECT_EQ(Tracked::alive, 2);
    EXPECT_EQ(c->parent.lock().get(), p.get());
  }
  EXPECT_EQ(Tracked::alive, 0);
}
