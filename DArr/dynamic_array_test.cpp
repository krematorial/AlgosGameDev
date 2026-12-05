#include "dynamic_array.h"

#include <string>
#include <utility>

#include <gtest/gtest.h>

namespace {

// Рост массива строк проверка всех значений после расширения
TEST(ArrayTest, GrowsWithStrings) {
  Array<std::string> a(2);
  a.insert("one");
  a.insert("two");
  a.insert(0, a[1]);

  ASSERT_EQ(a.size(), 3);
  EXPECT_EQ(a[0], "two");
  EXPECT_EQ(a[1], "one");
  EXPECT_EQ(a[2], "two");
}

// Вставка в начало середину и конец
TEST(ArrayTest, InsertsAtStartMiddleAndEnd) {
  Array<int> a(0);
  EXPECT_EQ(a.insert(20), 0);
  EXPECT_EQ(a.insert(0, 10), 0);
  EXPECT_EQ(a.insert(2, 40), 2);
  EXPECT_EQ(a.insert(2, 30), 2);

  ASSERT_EQ(a.size(), 4);
  const Array<int>& result = a;
  EXPECT_EQ(result[0], 10);
  EXPECT_EQ(result[1], 20);
  EXPECT_EQ(result[2], 30);
  EXPECT_EQ(result[3], 40);
}

// Удаление в начале середине и конце
TEST(ArrayTest, RemovesAtStartMiddleAndEnd) {
  Array<int> a;
  for (int i = 1; i <= 5; ++i) {
    a.insert(i);
  }

  a.remove(0);
  ASSERT_EQ(a.size(), 4);
  EXPECT_EQ(a[0], 2);

  a.remove(1);
  ASSERT_EQ(a.size(), 3);
  EXPECT_EQ(a[1], 4);
  EXPECT_EQ(a[2], 5);

  a.remove(a.size() - 1);
  ASSERT_EQ(a.size(), 2);
  EXPECT_EQ(a[0], 2);
  EXPECT_EQ(a[1], 4);
}

// Проверка оригинала после изменения копии.
TEST(ArrayTest, CopiesArray) {
  Array<int> original;
  original.insert(10);

  Array<int> copy(original);
  ASSERT_EQ(copy.size(), 1);
  EXPECT_EQ(copy[0], 10);
  copy[0] = 20;
  EXPECT_EQ(original[0], 10);

  copy = original;
  ASSERT_EQ(copy.size(), 1);
  EXPECT_EQ(copy[0], 10);
  copy[0] = 30;
  EXPECT_EQ(original[0], 10);
}

// Проверка передачм содержимого и состояние источника
TEST(ArrayTest, MovesArray) {
  Array<int> original;
  original.insert(10);

  Array<int> moved(std::move(original));
  ASSERT_EQ(moved.size(), 1);
  EXPECT_EQ(moved[0], 10);
  EXPECT_EQ(original.size(), 0);
  EXPECT_EQ(original.insert(20), 0);

  Array<int> assigned;
  assigned.insert(99);
  assigned = std::move(moved);
  ASSERT_EQ(assigned.size(), 1);
  EXPECT_EQ(assigned[0], 10);
  EXPECT_EQ(moved.size(), 0);
}

// Прямой и обратный обход
TEST(ArrayTest, IteratesInBothDirections) {
  Array<int> a;
  EXPECT_FALSE(a.iterator().hasNext());
  EXPECT_FALSE(a.reverseIterator().hasNext());
  a.insert(0);
  a.insert(2);
  a.insert(3);
  a.iterator().set(1);

  int count = 0;
  for (auto it = a.iterator(); it.hasNext(); it.next()) {
    ASSERT_LT(count, 3);
    EXPECT_EQ(it.get(), count + 1);
    ++count;
  }
  EXPECT_EQ(count, 3);

  const Array<int>& view = a;
  int expected = 3;
  for (auto it = view.reverseIterator(); it.hasNext(); it.next()) {
    ASSERT_GT(expected, 0);
    EXPECT_EQ(it.get(), expected);
    --expected;
  }
  EXPECT_EQ(expected, 0);
}

struct Element {
  static inline int alive = 0;
  static inline int moves = 0;

  explicit Element(int value) : value(value) { ++alive; }
  Element(const Element& other) : Element(other.value) {}
  Element(Element&& other) noexcept : Element(other.value) { ++moves; }
  ~Element() { --alive; }

  int value;
};

// Сдвиг перемещением
TEST(ArrayTest, MovesAndDestroysElements) {
  {
    Array<Element> a(1);
    EXPECT_EQ(Element::alive, 0);
    a.insert(Element(7));
    a.insert(Element(8));
    EXPECT_EQ(Element::alive, 2);

    Element::moves = 0;
    a.remove(0);
    ASSERT_EQ(a.size(), 1);
    EXPECT_EQ(a[0].value, 8);
    EXPECT_EQ(Element::moves, 1);
    EXPECT_EQ(Element::alive, 1);
  }
  EXPECT_EQ(Element::alive, 0);
}

struct CopyOnly {
  explicit CopyOnly(int value) : value(value) {}
  CopyOnly(const CopyOnly&) = default;
  CopyOnly(CopyOnly&&) = delete;

  int value;
};

// Рост и сдвиг элементов которые умеют только копироваться
TEST(ArrayTest, CopiesElementsWithoutMove) {
  Array<CopyOnly> a(1);
  a.insert(CopyOnly(1));
  a.insert(0, CopyOnly(2));
  ASSERT_EQ(a.size(), 2);
  EXPECT_EQ(a[0].value, 2);
  EXPECT_EQ(a[1].value, 1);
}

}
