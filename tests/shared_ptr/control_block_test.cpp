#include "ministl/shared_ptr/control_block.hpp"

#include <type_traits>
#include <utility>

#include "tracked.hpp"

using ministl::step2::shared_ptr;

static_assert(sizeof(shared_ptr<int>) == 2 * sizeof(void *),
              "object pointer + control block pointer");
static_assert(std::is_nothrow_move_constructible_v<shared_ptr<int>>);
static_assert(!std::is_convertible_v<int *, shared_ptr<int>>,
              "constructor should be explicit");

namespace {
// no virtual destructor, so deleting through Plain* would skip ~PlainDerived
struct Plain {
  int value = 0;
};

struct PlainDerived : Plain {
  static inline int destroyed = 0;
  ~PlainDerived() { ++destroyed; }
};
} // namespace

using SharedStep2 = TrackedTest;

TEST_F(SharedStep2, StartsEmpty) {
  shared_ptr<Tracked> p;
  shared_ptr<Tracked> q(nullptr);
  EXPECT_FALSE(p);
  EXPECT_FALSE(q);
  EXPECT_EQ(p.use_count(), 0u);
}

TEST_F(SharedStep2, CopiesShareOneBlock) {
  shared_ptr<Tracked> a(new Tracked(5));
  {
    shared_ptr<Tracked> b(a);
    shared_ptr<Tracked> c;
    c = b;
    EXPECT_EQ(a.use_count(), 3u);
    EXPECT_EQ(c->value, 5);
  }
  EXPECT_EQ(a.use_count(), 1u);
  EXPECT_EQ(Tracked::alive, 1);
}

TEST_F(SharedStep2, LastOwnerDisposes) {
  shared_ptr<Tracked> a(new Tracked);
  shared_ptr<Tracked> b(std::move(a));
  EXPECT_FALSE(a); // NOLINT(bugprone-use-after-move)
  EXPECT_EQ(b.use_count(), 1u);
  b.reset();
  EXPECT_EQ(Tracked::alive, 0);
}

TEST_F(SharedStep2, BasePointerToDerived) {
  shared_ptr<Tracked> p(new DerivedTracked(2));
  EXPECT_EQ(p->value, 2);
}

TEST(SharedStep2Plain, DeletesRealTypeWithoutVirtualDestructor) {
  PlainDerived::destroyed = 0;
  {
    shared_ptr<Plain> p(new PlainDerived);
    shared_ptr<Plain> q(p);
  }
  EXPECT_EQ(PlainDerived::destroyed, 1);
}

TEST(SharedStep2Plain, ResetRemembersRealType) {
  PlainDerived::destroyed = 0;
  shared_ptr<Plain> p;
  p.reset(new PlainDerived);
  p.reset();
  EXPECT_EQ(PlainDerived::destroyed, 1);
}
