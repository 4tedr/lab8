#include <processing.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <vector>

TEST(CustomTest, FilterAllOutEmptyStream) {
  std::vector<int> data = {1, 2, 3, 4, 5};

  auto result =
      AsDataFlow(data) | Filter([](int x) { return x > 100; }) | AsVector();

  ASSERT_TRUE(result.empty());
}

TEST(CustomTest, FilterEmptyAfterTransform) {
  std::vector<int> data = {1, 2, 3};

  auto result = AsDataFlow(data) | Transform([](int x) { return x * 2; })
                | Filter([](int x) { return x < 0; }) | AsVector();

  ASSERT_TRUE(result.empty());
}

TEST(CustomTest, TransformMultiplyByThree) {
  std::vector<int> data = {1, 2, 3, 4};

  auto result =
      AsDataFlow(data) | Transform([](int x) { return x * 3; }) | AsVector();

  ASSERT_THAT(result, testing::ElementsAre(3, 6, 9, 12));
}

TEST(CustomTest, FilterEvenNumbers) {
  std::vector<int> data = {1, 2, 3, 4, 5, 6};

  auto result =
      AsDataFlow(data) | Filter([](int x) { return x % 2 == 0; }) | AsVector();

  ASSERT_THAT(result, testing::ElementsAre(2, 4, 6));
}

TEST(CustomTest, WriteStringsWithDivider) {
  std::vector<std::string> data = {"foo", "bar", "baz"};
  std::stringstream out;

  AsDataFlow(data) | Write(out, ',');

  ASSERT_EQ(out.str(), "foo,bar,baz,");
}

TEST(CustomTest, TransformThenFilter) {
  std::vector<int> data = {1, 2, 3, 4, 5};

  auto result = AsDataFlow(data) | Transform([](int x) { return x + 10; })
                | Filter([](int x) { return x > 12; }) | AsVector();

  ASSERT_THAT(result, testing::ElementsAre(13, 14, 15));
}