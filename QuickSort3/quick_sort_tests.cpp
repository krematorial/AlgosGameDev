#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <functional>
#include <numeric>
#include <random>
#include <string>
#include <vector>

#include "quick_sort.h"

namespace {

// при совпадении границ не сортируем
TEST(QuickSortTest, HandlesEmptyRange) {
  int* empty = nullptr;
  EXPECT_NO_THROW(::sort(empty, empty, std::less<int>{}));

  int value = 8;
  ::sort(&value, &value, std::less<int>{});
  EXPECT_EQ(value, 8);
}

// одно число остаётся как есть
TEST(QuickSortTest, KeepsOneElement) {
  int value = 42;
  ::sort(&value, &value + 1, std::less<int>{});
  EXPECT_EQ(value, 42);
}

// сортируем числа с повторами
TEST(QuickSortTest, SortsNumbersWithDuplicates) {
  std::array values{5, -2, 5, 0, -9};
  const std::array expected{-9, -2, 0, 5, 5};

  ::sort(values.data(), values.data() + values.size(), std::less<int>{});

  EXPECT_EQ(values, expected);
}

// проверяем отсротированный массив
TEST(QuickSortTest, KeepsSortedArray) {
  std::vector<int> values(100);
  std::iota(values.begin(), values.end(), 0);
  const auto expected = values;

  ::sort(values.data(), values.data() + values.size(), std::less<int>{});

  EXPECT_EQ(values, expected);
}

// сортируем только середину и проверяем края
TEST(QuickSortTest, SortsReverseSubrange) {
  std::vector<int> expected(102);
  std::iota(expected.begin(), expected.end(), 0);
  expected.front() = 999;
  expected.back() = -999;
  auto values = expected;
  std::reverse(values.begin() + 1, values.end() - 1);

  ::sort(values.data() + 1, values.data() + values.size() - 1,
         std::less<int>{});

  EXPECT_EQ(values, expected);
}

// все числа в массиве одинаковые
TEST(QuickSortTest, HandlesAllEqualElements) {
  const std::vector<int> expected(100, 7);
  auto values = expected;

  ::sort(values.data(), values.data() + values.size(), std::less<int>{});

  EXPECT_EQ(values, expected);
}

// сортируем слова по алфавиту
TEST(QuickSortTest, SortsStrings) {
  std::array<std::string, 5> values{"pear", "apple", "", "banana", "apple"};
  const std::array<std::string, 5> expected{"", "apple", "apple", "banana",
                                            "pear"};

  ::sort(values.data(), values.data() + values.size(),
         std::less<std::string>{});

  EXPECT_EQ(values, expected);
}

// сортируем от большего к меньшему
TEST(QuickSortTest, SortsInDescendingOrder) {
  std::vector<int> values(100);
  std::iota(values.begin(), values.end(), 0);
  const std::vector<int> expected(values.rbegin(), values.rend());

  ::sort(values.data(), values.data() + values.size(), std::greater<int>{});

  EXPECT_EQ(values, expected);
}

// проверяем размер на пороге и два соседних
TEST(QuickSortTest, SortsAroundCutoff) {
  constexpr auto cutoff = quick_sort_detail::kInsertionThreshold;
  for (const auto size : {cutoff - 1, cutoff, cutoff + 1}) {
    std::vector<int> expected(size);
    std::iota(expected.begin(), expected.end(), 0);
    std::vector<int> values(expected.rbegin(), expected.rend());

    ::sort(values.data(), values.data() + values.size(), std::less<int>{});

    EXPECT_EQ(values, expected) << "Size: " << size;
  }
}

// сортируем миллион чисел и сравниваем со std::sort
TEST(QuickSortTest, SortsOneMillionIntegers) {
  std::mt19937 rng(42);
  std::uniform_int_distribution<int> random_value(-10'000, 10'000);
  std::vector<int> values(1'000'000);
  for (int& value : values) {
    value = random_value(rng);
  }

  auto expected = values;
  std::sort(expected.begin(), expected.end());
  ::sort(values.data(), values.data() + values.size(), std::less<int>{});

  EXPECT_EQ(values, expected);
}

}
