#ifndef QUICKSORT_QUICK_SORT_H_
#define QUICKSORT_QUICK_SORT_H_

#include <cstddef>
#include <utility>

namespace quick_sort_detail {

inline constexpr std::ptrdiff_t kInsertionThreshold = 16;

template <typename T>
void MoveSwap(T* left, T* right) {
  if (left == right) {
    return;
  }
  T saved(std::move(*left));
  *left = std::move(*right);
  *right = std::move(saved);
}

template <typename T, typename Compare>
T* MedianOfThree(T* first, T* middle, T* last, Compare& comp) {
  if (comp(*middle, *first)) {
    T* saved = first;
    first = middle;
    middle = saved;
  }
  if (comp(*last, *first)) {
    return first;
  }
  if (comp(*middle, *last)) {
    return middle;
  }
  return last;
}

template <typename T, typename Compare>
T* Partition(T* first, T* last, Compare& comp) {
  T* middle = first + (last - first) / 2;
  quick_sort_detail::MoveSwap(
      first, quick_sort_detail::MedianOfThree(first, middle, last - 1, comp));

  T* left = first;
  T* right = last;
  for (;;) {
    do {
      ++left;
    } while (left != last && comp(*left, *first));

    do {
      --right;
    } while (comp(*first, *right));

    if (left >= right) {
      break;
    }
    quick_sort_detail::MoveSwap(left, right);
  }
  quick_sort_detail::MoveSwap(first, right);
  return right;
}

template <typename T, typename Compare>
void InsertionSort(T* first, T* last, Compare& comp) {
  if (first == last) {
    return;
  }

  for (T* current = first + 1; current != last; ++current) {
    if (!comp(*current, *(current - 1))) {
      continue;
    }

    T saved(std::move(*current));
    T* hole = current;
    do {
      *hole = std::move(*(hole - 1));
      --hole;
    } while (hole != first && comp(saved, *(hole - 1)));
    *hole = std::move(saved);
  }
}

template <typename T, typename Compare>
void QuickSort(T* first, T* last, std::ptrdiff_t threshold, Compare& comp) {
  while (first != last) {
    const auto size = last - first;
    if (size == 1) {
      return;
    }
    if (size <= threshold) {
      quick_sort_detail::InsertionSort(first, last, comp);
      return;
    }

    T* pivot = quick_sort_detail::Partition(first, last, comp);
    T* right_first = pivot + 1;

    if (pivot - first < last - right_first) {
      quick_sort_detail::QuickSort(first, pivot, threshold, comp);
      first = right_first;
    } else {
      quick_sort_detail::QuickSort(right_first, last, threshold, comp);
      last = pivot;
    }
  }
}

}


template <typename T, typename Compare>
void sort(T* first, T* last, Compare comp) {
  quick_sort_detail::QuickSort(first, last, quick_sort_detail::kInsertionThreshold, comp);
}

#endif
