#include "ministl/unique_ptr/array.hpp"

#include <type_traits>

#include "tracked.hpp"

using ministl::step4::make_unique;
using ministl::step4::unique_ptr;

static_assert(!std::is_constructible_v<unique_ptr<Tracked[]>, DerivedTracked *>,
              "Derived[] into Base[] must not compile");

using Step4 = TrackedTest;

TEST_F(Step4, ArrayDeletesEveryElement) {
  {
    unique_ptr<Tracked[]> arr(new Tracked[3]);
    EXPECT_EQ(Tracked::alive, 3);
    arr[1].value = 9;
    EXPECT_EQ(arr[1].value, 9);
  }
  // plain delete would only destroy one
  EXPECT_EQ(Tracked::alive, 0);
}

TEST_F(Step4, ArrayReset) {
  unique_ptr<Tracked[]> arr(new Tracked[2]);
  arr.reset(new Tracked[4]);
  EXPECT_EQ(Tracked::alive, 4);
  arr.reset();
}

TEST(Step4MakeUnique, ArrayIsZeroed) {
  auto arr = make_unique<int[]>(5);
  for (std::size_t i = 0; i < 5; ++i) {
    EXPECT_EQ(arr[i], 0);
  }
}

TEST(Step4MakeUnique, SingleObjectStillWorks) {
  auto p = make_unique<int>(4);
  EXPECT_EQ(*p, 4);
}
