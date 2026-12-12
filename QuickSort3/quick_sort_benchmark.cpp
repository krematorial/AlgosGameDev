#include "quick_sort.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr int kBatchSize = 128;
constexpr int kRepeats = 9;
constexpr int kMinSize = 2;
constexpr int kMaxSize = 256;

template <typename Sorter>
double Measure(const std::vector<int>& source, const std::vector<int>& expected,
               int size, Sorter sorter) {
  auto values = source;
  int* end = values.data() + values.size();
  const auto start = std::chrono::steady_clock::now();
  for (int* first = values.data(); first != end; first += size) {
    sorter(first, first + size);
  }
  const auto stop = std::chrono::steady_clock::now();

  if (values != expected) {
    throw std::runtime_error("Benchmark: incorrect result");
  }
  return std::chrono::duration<double, std::nano>(stop - start).count() /
         (values.size() / size);
}

std::string CompilerName() {
#if defined(__clang__)
  return "Clang " __clang_version__;
#elif defined(__GNUC__)
  return "GCC " __VERSION__;
#elif defined(_MSC_VER)
  return "MSVC " + std::to_string(_MSC_VER / 100) + '.' +
         std::to_string(_MSC_VER % 100);
#else
  return "C++ compiler";
#endif
}

std::string ProcessorName() {
#ifdef _WIN32
  std::array<char, 256> name{};
  DWORD bytes = static_cast<DWORD>(name.size());
  if (RegGetValueA(HKEY_LOCAL_MACHINE,
                   R"(HARDWARE\DESCRIPTION\System\CentralProcessor\0)",
                   "ProcessorNameString", RRF_RT_REG_SZ, nullptr, name.data(),
                   &bytes) == ERROR_SUCCESS) {
    return name.data();
  }
#endif
  return "Unknown CPU";
}

struct Timing {
  double quicksort_ns;
  double insertion_ns;
};

std::string BenchmarkContext() {
  return ProcessorName() + " | " + CompilerName() + " | " +
         QUICKSORT_BUILD_CONFIG;
}

void WriteThresholdRows(std::ostream& csv, const std::string& context) {
  std::cerr << context << '\n'
            << "threshold=" << quick_sort_detail::kInsertionThreshold << '\n';
  std::mt19937 rng(42);
  std::less<int> less;
  auto quicksort = [&](int* first, int* last) {
    quick_sort_detail::QuickSort(first, last, 1, less);
  };
  auto insertion = [&](int* first, int* last) {
    quick_sort_detail::InsertionSort(first, last, less);
  };

  constexpr int kSizeCount = kMaxSize - kMinSize + 1;
  std::array<int, kSizeCount> indices{};
  std::iota(indices.begin(), indices.end(), 0);
  std::shuffle(indices.begin(), indices.end(), rng);
  std::array<Timing, kSizeCount> timings{};

  for (int index : indices) {
    const int size = kMinSize + index;
    std::vector<int> source(kBatchSize * size);
    for (int offset = 0; offset < kBatchSize * size; offset += size) {
      for (int i = 0; i < size; ++i) {
        source[offset + i] = size - i;
      }
    }

    auto expected = source;
    for (auto it = expected.begin(); it != expected.end(); it += size) {
      std::sort(it, it + size);
    }

    std::array<double, kRepeats> quick_times{};
    std::array<double, kRepeats> insertion_times{};
    for (int i = 0; i < kRepeats; ++i) {
      if (i % 2 == 0) {
        quick_times[i] = Measure(source, expected, size, quicksort);
        insertion_times[i] = Measure(source, expected, size, insertion);
      } else {
        insertion_times[i] = Measure(source, expected, size, insertion);
        quick_times[i] = Measure(source, expected, size, quicksort);
      }
    }
    std::sort(quick_times.begin(), quick_times.end());
    std::sort(insertion_times.begin(), insertion_times.end());
    timings[index] = {quick_times[kRepeats / 2], insertion_times[kRepeats / 2]};
  }

  for (int size = kMinSize; size <= kMaxSize; ++size) {
    const auto& time = timings[size - kMinSize];
    csv << size << ',' << time.quicksort_ns << ',' << time.insertion_ns << ','
        << quick_sort_detail::kInsertionThreshold << ','
        << std::quoted(context, '"', '"') << ",,\n";
  }
}

void WriteMillionComparison(std::ostream& csv, const std::vector<int>& source,
                            const std::string& context) {
  constexpr int kSize = 1'000'000;
  constexpr int kRuns = 5;
  using Sorter = void (*)(int*, int*);
  const std::array<Sorter, 3> sorters{
      [](int* first, int* last) { std::sort(first, last); },
      [](int* first, int* last) {
        std::less<int> less;
        quick_sort_detail::QuickSort(first, last, 1, less);
      },
      [](int* first, int* last) { ::sort(first, last, std::less<int>{}); },
  };

  auto expected = source;
  std::sort(expected.begin(), expected.end());
  std::array<std::array<double, kRuns>, sorters.size()> times{};
  for (int run = 0; run < kRuns; ++run) {
    // Меняем порядок
    for (std::size_t i = 0; i < sorters.size(); ++i) {
      const auto index = (run + i) % sorters.size();
      times[index][run] = Measure(source, expected, kSize, sorters[index]);
    }
  }
  for (auto& samples : times) {
    std::sort(samples.begin(), samples.end());
  }

  const double std_ns = times[0][kRuns / 2];
  const double basic_ns = times[1][kRuns / 2];
  const double modified_ns = times[2][kRuns / 2];
  csv << kSize << ',' << modified_ns << ",,"
      << quick_sort_detail::kInsertionThreshold << ','
      << std::quoted(context, '"', '"') << ',' << std_ns << ',' << basic_ns
      << '\n';
  std::cerr << "Median on 1,000,000 integers (ms): "
            << "std::sort " << std_ns / 1'000'000 << ", QuickSort "
            << basic_ns / 1'000'000 << ", modified QuickSort "
            << modified_ns / 1'000'000 << '\n';
}

void WriteLargeRows(std::ostream& csv, const std::string& context) {
  constexpr std::array kSizes{1'000,     10'000,    100'000,
                              1'000'000, 5'000'000, 10'000'000};
  std::mt19937 rng(42);
  std::uniform_int_distribution<int> random_value(-1'000'000, 1'000'000);

  for (int size : kSizes) {
    std::vector<int> values(size);
    for (int& value : values) {
      value = random_value(rng);
    }

    if (size == 1'000'000) {
      WriteMillionComparison(csv, values, context);
      continue;
    }

    const auto start = std::chrono::steady_clock::now();
    ::sort(values.data(), values.data() + values.size(), std::less<int>{});
    const auto stop = std::chrono::steady_clock::now();

    if (!std::is_sorted(values.begin(), values.end())) {
      throw std::runtime_error("Benchmark: incorrect result");
    }
    const double ns =
        std::chrono::duration<double, std::nano>(stop - start).count();
    csv << size << ',' << ns << ",,," << std::quoted(context, '"', '"')
        << ",,\n";
    std::cerr << "QuickSort n=" << size << ": " << ns / 1'000'000 << " ms\n";
  }
}

constexpr char kCsvHeader[] =
    "size,quicksort_ns,insertion_ns,threshold,context,std_sort_ns,basic_"
    "quicksort_ns\n";

}

void RunBenchmark(std::ostream& csv) {
  csv << kCsvHeader;
  const auto context = BenchmarkContext();
  WriteThresholdRows(csv, context);
  WriteLargeRows(csv, context);
}

void RunLargeBenchmark(std::ostream& csv) {
  csv << kCsvHeader;
  WriteLargeRows(csv, BenchmarkContext());
}

int SaveBenchmarkAndPlot() {
  const auto data_file = std::filesystem::absolute("benchmark.csv");
  std::ofstream csv(data_file);
  if (!csv) {
    throw std::runtime_error("Could not write benchmark.csv");
  }

  std::cout << "Benchmarking QuickSort up to 10,000,000 elements.\n"
            << std::flush;
  RunBenchmark(csv);
  csv.close();
  if (!csv) {
    throw std::runtime_error(
        "Could not save all measurements to benchmark.csv");
  }
  std::cout << "CSV: " << data_file << '\n' << std::flush;

#ifdef _WIN32
  const std::filesystem::path script(QUICKSORT_PLOT_SCRIPT);
  const auto local_python = script.parent_path() / L".venv/Scripts/python.exe";
  const std::wstring python = std::filesystem::exists(local_python)
                                  ? local_python.wstring()
                                  : L"python.exe";
  std::wstring command = L"\"" + python + L"\" \"" + script.wstring() +
                         L"\" \"" + data_file.wstring() + L"\"";
  STARTUPINFOW startup{};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION process{};
  if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0,
                      nullptr, nullptr, &startup, &process)) {
    std::cerr << "Could not start Python for the plot.\n";
    return 1;
  }
  CloseHandle(process.hThread);
  DWORD exit_code = 1;
  if (WaitForSingleObject(process.hProcess, INFINITE) == WAIT_OBJECT_0) {
    GetExitCodeProcess(process.hProcess, &exit_code);
  }
  CloseHandle(process.hProcess);
  return exit_code == 0 ? 0 : 1;
#else
  std::cout << "Plot: python plot_benchmark.py benchmark.csv\n";
  return 0;
#endif
}
