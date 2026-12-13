#include "ministl/unique_ptr/deleter.hpp"

#include <utility>

#include "tracked.hpp"

using ministl::step3::make_unique;
using ministl::step3::unique_ptr;

static_assert(sizeof(unique_ptr<int>) == sizeof(int *),
              "default deleter should cost nothing");

namespace {
struct CountingDeleter {
  int *calls;
  void operator()(Tracked *p) const {
    ++*calls;
    delete p;
  }
};
} // namespace

using Step3 = TrackedTest;

TEST_F(Step3, CustomDeleterRunsOnce) {
  int calls = 0;
  {
    unique_ptr<Tracked, CountingDeleter> p(new Tracked,
                                           CountingDeleter{&calls});
    unique_ptr<Tracked, CountingDeleter> q(std::move(p)); // deleter moves too
  }
  EXPECT_EQ(calls, 1);
}

TEST_F(Step3, LambdaDeleterTakesNoSpace) {
  auto del = [](Tracked *p) { delete p; };
  unique_ptr<Tracked, decltype(del)> p(new Tracked, del);
  static_assert(sizeof(p) == sizeof(Tracked *));
}

TEST_F(Step3, DerivedToBase) {
  unique_ptr<DerivedTracked> d(new DerivedTracked(5));
  unique_ptr<Tracked> b(std::move(d));
  EXPECT_EQ(b->value, 5);

  b = make_unique<DerivedTracked>(6);
  EXPECT_EQ(b->value, 6);
}

TEST_F(Step3, ResetUsesDeleter) {
  int calls = 0;
  unique_ptr<Tracked, CountingDeleter> p(new Tracked, CountingDeleter{&calls});
  p.reset();
  EXPECT_EQ(calls, 1);
}
