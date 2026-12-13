#include "ministl/unique_ptr/complete.hpp"

#include <string>
#include <type_traits>
#include <unordered_set>
#include <utility>

#include "tracked.hpp"

using ministl::make_unique;
using ministl::make_unique_for_overwrite;
using ministl::unique_ptr;

namespace {
struct CountingDeleter {
  int *calls;
  void operator()(Tracked *p) const {
    ++*calls;
    delete p;
  }
};
} // namespace

// compile time checks

static_assert(sizeof(unique_ptr<int>) == sizeof(int *));
static_assert(!std::is_copy_constructible_v<unique_ptr<int>>);
static_assert(!std::is_copy_assignable_v<unique_ptr<int>>);
static_assert(std::is_nothrow_move_constructible_v<unique_ptr<int>>);
static_assert(std::is_nothrow_move_assignable_v<unique_ptr<int>>);
static_assert(!std::is_convertible_v<int *, unique_ptr<int>>);
static_assert(std::is_constructible_v<unique_ptr<Tracked>,
                                      unique_ptr<DerivedTracked> &&>);
static_assert(!std::is_constructible_v<unique_ptr<DerivedTracked>,
                                       unique_ptr<Tracked> &&>);
static_assert(
    !std::is_constructible_v<unique_ptr<Tracked[]>, DerivedTracked *>);
static_assert(!std::is_constructible_v<unique_ptr<Tracked[]>,
                                       unique_ptr<DerivedTracked[]> &&>);
static_assert(std::is_constructible_v<unique_ptr<const int[]>, int *>);
static_assert(
    !std::is_default_constructible_v<unique_ptr<int, void (*)(int *)>>);
static_assert(!std::is_constructible_v<unique_ptr<Tracked, CountingDeleter &>,
                                       Tracked *, CountingDeleter &&>);

// single object

using Step5 = TrackedTest;

TEST_F(Step5, DefaultIsEmpty) {
  unique_ptr<Tracked> p;
  EXPECT_FALSE(p);
  unique_ptr<Tracked> q = nullptr;
  EXPECT_FALSE(q);
}

TEST_F(Step5, DestructorDeletes) {
  {
    unique_ptr<Tracked> p(new Tracked(7));
    EXPECT_EQ(Tracked::alive, 1);
    EXPECT_EQ(p->value, 7);
  }
  EXPECT_EQ(Tracked::alive, 0);
}

TEST_F(Step5, ReleaseAndReset) {
  unique_ptr<Tracked> p(new Tracked(1));
  p.reset(new Tracked(2));
  EXPECT_EQ(Tracked::alive, 1);
  Tracked *raw = p.release();
  EXPECT_FALSE(p);
  delete raw;
}

TEST_F(Step5, MoveAssignDeletesOld) {
  unique_ptr<Tracked> a(new Tracked(1));
  unique_ptr<Tracked> b(new Tracked(2));
  b = std::move(a);
  EXPECT_EQ(Tracked::alive, 1);
  EXPECT_EQ(b->value, 1);
}

TEST_F(Step5, SelfMoveIsSafe) {
  unique_ptr<Tracked> a(new Tracked);
  auto &same = a;
  a = std::move(same);
}

TEST_F(Step5, DerivedToBase) {
  unique_ptr<Tracked> b(make_unique<DerivedTracked>(5));
  EXPECT_EQ(b->value, 5);
  b = make_unique<DerivedTracked>(6);
  EXPECT_EQ(b->value, 6);
}

TEST_F(Step5, FreeSwapFoundByAdl) {
  unique_ptr<Tracked> a(new Tracked(1));
  unique_ptr<Tracked> b(new Tracked(2));
  swap(a, b);
  EXPECT_EQ(a->value, 2);
}

// deleters

TEST_F(Step5, DeleterByReference) {
  int calls = 0;
  CountingDeleter d{&calls};
  {
    unique_ptr<Tracked, CountingDeleter &> p(new Tracked, d);
    EXPECT_EQ(&p.get_deleter(), &d);
  }
  EXPECT_EQ(calls, 1);
}

namespace {
void free_tracked(Tracked *p) { delete p; }
} // namespace

TEST_F(Step5, FunctionPointerDeleter) {
  unique_ptr<Tracked, void (*)(Tracked *)> p(new Tracked, &free_tracked);
  EXPECT_TRUE(p);
}

namespace {
// fake file handle instead of a pointer
int closed_fd = -1;
struct Handle {
  int fd = -1;
  Handle() = default;
  Handle(std::nullptr_t) {}
  explicit Handle(int f) : fd(f) {}
  friend bool operator==(Handle, Handle) = default;
};
struct HandleCloser {
  using pointer = Handle;
  void operator()(Handle h) const { closed_fd = h.fd; }
};
} // namespace

TEST(Step5Handle, UsesDeletersPointerType) {
  static_assert(std::is_same_v<unique_ptr<int, HandleCloser>::pointer, Handle>);
  {
    unique_ptr<int, HandleCloser> h(Handle{42});
    EXPECT_EQ(h.get().fd, 42);
  }
  EXPECT_EQ(closed_fd, 42);
}

// arrays

TEST_F(Step5, ArrayDeletesEveryElement) {
  {
    unique_ptr<Tracked[]> arr(new Tracked[3]);
    EXPECT_EQ(Tracked::alive, 3);
  }
  EXPECT_EQ(Tracked::alive, 0);
}

TEST(Step5Array, IntoConstElements) {
  auto arr = make_unique<int[]>(2);
  arr[0] = 4;
  unique_ptr<const int[]> c(std::move(arr));
  EXPECT_EQ(c[0], 4);
}

TEST(Step5MakeUnique, ForOverwrite) {
  auto p = make_unique_for_overwrite<int>();
  *p = 1;
  EXPECT_EQ(*p, 1);
  auto arr = make_unique_for_overwrite<int[]>(3);
  arr[2] = 2;
  EXPECT_EQ(arr[2], 2);
}

// comparisons, hash, constexpr

TEST(Step5Compare, Equality) {
  unique_ptr<int> a;
  auto b = make_unique<int>(1);
  EXPECT_TRUE(a == nullptr);
  EXPECT_TRUE(nullptr == a);
  EXPECT_TRUE(b != nullptr);
  EXPECT_TRUE(a != b);
}

TEST(Step5Compare, Ordering) {
  auto a = make_unique<int>(1);
  auto b = make_unique<int>(2);
  bool a_first = std::less<int *>{}(a.get(), b.get());
  EXPECT_EQ(a < b, a_first);
  EXPECT_TRUE(a <= a);
  EXPECT_TRUE(a > nullptr);
}

TEST(Step5Hash, WorksInUnorderedSet) {
  std::unordered_set<unique_ptr<int>> set;
  auto p = make_unique<int>(1);
  int *raw = p.get();
  set.insert(std::move(p));
  EXPECT_EQ(std::hash<unique_ptr<int>>{}(*set.begin()),
            std::hash<int *>{}(raw));
}

consteval int constexpr_roundtrip() {
  auto p = make_unique<int>(41);
  ++*p;
  unique_ptr<int> q(std::move(p));
  return *q;
}
static_assert(constexpr_roundtrip() == 42);
