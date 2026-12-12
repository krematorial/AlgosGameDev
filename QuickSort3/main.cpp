#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <exception>
#include <functional>
#include <iostream>
#include <random>
#include <string>
#include <string_view>

#include "quick_sort.h"

void RunBenchmark(std::ostream& csv);
void RunLargeBenchmark(std::ostream& csv);
int SaveBenchmarkAndPlot();

namespace {

constexpr int kDebugSize = 20;

void PrintValues(const std::array<int, kDebugSize>& values) {
  for (int value : values) {
    std::cout << ' ' << value;
  }
  std::cout << '\n';
}

void RunDebug() {
  std::array<int, kDebugSize> values{};
  std::mt19937 rng(std::random_device{}());
  std::uniform_int_distribution<int> random_value(-99, 99);
  for (int& value : values) {
    value = random_value(rng);
  }

  std::cout << "Before sorting:";
  PrintValues(values);

  const auto start = std::chrono::steady_clock::now();
  ::sort(values.data(), values.data() + values.size(), std::less<int>{});
  const auto stop = std::chrono::steady_clock::now();

  std::cout << "After sorting:";
  PrintValues(values);
  const double elapsed_us =
      std::chrono::duration<double, std::micro>(stop - start).count();
  std::cout << "Sorting time: " << elapsed_us << " us\n";
}

}

int main(int argc, char** argv) {
  try {
    if (argc == 1) {
      std::cout << "1. Benchmark up to 10,000,000 elements and show plots\n"
                   "2. Run tests (includes 1,000,000 elements)\n"
                   "3. Debug (20 elements)\n"
                   "Select an option: ";
      std::string choice;
      if (!std::getline(std::cin, choice)) {
        return 0;
      }
      if (choice == "1") {
        return SaveBenchmarkAndPlot();
      }
      if (choice == "3") {
        RunDebug();
        return 0;
      }
      if (choice != "2") {
        std::cerr << "Enter 1, 2, or 3.\n";
        return 2;
      }
    } else if (std::string_view(argv[1]) == "--bench") {
      if (argc == 2 || (argc == 3 && std::string_view(argv[2]) == "--open")) {
        return SaveBenchmarkAndPlot();
      }
      if (argc == 3 && std::string_view(argv[2]) == "--no-open") {
        RunBenchmark(std::cout);
        return 0;
      }
      if (argc == 3 && std::string_view(argv[2]) == "--large") {
        RunLargeBenchmark(std::cout);
        return 0;
      }
      std::cerr << "Usage: QuickSort --bench [--no-open | --large]\n";
      return 2;
    }

    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
