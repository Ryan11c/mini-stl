#include "ministl/shared_ptr/deleter.hpp"

#include <utility>

#include "tracked.hpp"

using ministl::step3::get_deleter;
using ministl::step3::shared_ptr;

static_assert(sizeof(shared_ptr<int>) == 2 * sizeof(void *),
              "deleter lives in the block, not in shared_ptr");

namespace {
struct CountingDeleter {
  int *calls;
  void operator()(Tracked *p) const {
    ++*calls;
    delete p;
  }
};

struct OtherDeleter {
  void operator()(Tracked *p) const { delete p; }
};
} // namespace

using SharedStep3 = TrackedTest;

TEST_F(SharedStep3, DeleterRunsOnceAfterLastCopy) {
  int calls = 0;
  {
    shared_ptr<Tracked> a(new Tracked, CountingDeleter{&calls});
    shared_ptr<Tracked> b(a);
    shared_ptr<Tracked> c(std::move(a));
    b.reset();
    EXPECT_EQ(calls, 0);
  }
  EXPECT_EQ(calls, 1);
}

TEST_F(SharedStep3, DeleterIsNotPartOfTheType) {
  int first = 0;
  int second = 0;
  shared_ptr<Tracked> a(new Tracked(1), CountingDeleter{&first});
  shared_ptr<Tracked> b(new Tracked(2), [&second](Tracked *p) {
    ++second;
    delete p;
  });

  // same type, so assignable even with different deleters
  b = a;
  EXPECT_EQ(second, 1);
  EXPECT_EQ(first, 0);
  a.reset();
  b.reset();
  EXPECT_EQ(first, 1);
}

TEST_F(SharedStep3, ArrayDeleter) {
  shared_ptr<Tracked> p(new Tracked[3], [](Tracked *q) { delete[] q; });
  EXPECT_EQ(Tracked::alive, 3);
  p.reset();
  EXPECT_EQ(Tracked::alive, 0);
}

TEST_F(SharedStep3, DeleterGetsTheRealType) {
  bool called = false;
  shared_ptr<Tracked> p(new DerivedTracked, [&called](DerivedTracked *q) {
    called = true;
    delete q;
  });
  p.reset();
  EXPECT_TRUE(called);
}

TEST_F(SharedStep3, ResetWithDeleter) {
  int calls = 0;
  shared_ptr<Tracked> p(new Tracked(1));
  p.reset(new Tracked(2), CountingDeleter{&calls});
  EXPECT_EQ(Tracked::alive, 1);
  EXPECT_EQ(p->value, 2);
  p.reset();
  EXPECT_EQ(calls, 1);
}

TEST_F(SharedStep3, GetDeleterFindsTheRightType) {
  int calls = 0;
  shared_ptr<Tracked> p(new Tracked, CountingDeleter{&calls});
  shared_ptr<Tracked> empty;

  CountingDeleter *d = get_deleter<CountingDeleter>(p);
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->calls, &calls);
  EXPECT_EQ(get_deleter<OtherDeleter>(p), nullptr);
  EXPECT_EQ(get_deleter<CountingDeleter>(empty), nullptr);
}
