#include <fstream>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <random>

struct Dice {
    int count;
    int sides;
    int modifier = 0;
};

int dice(std::initializer_list<Dice> groups) {
    static std::mt19937 generator(std::random_device{}());
    int total = 0;

    for (const Dice& group : groups) {
        std::uniform_int_distribution<int> roll(1, group.sides);
        for (int i = 0; i < group.count; ++i) {
            total += roll(generator);
        }
        total += group.modifier;
    }

    return total;
}

int main() {
    constexpr int trials = 1000000000;
    constexpr Dice experiments[] = {
        {1, 6}, {2, 6}, {3, 6},
        {1, 10}, {2, 10}, {3, 10}
    };
    constexpr int maxSum = 30;
    constexpr int experimentCount = std::size(experiments);
    int frequencies[experimentCount][maxSum + 1] = {};

    for (int i = 0; i < experimentCount; ++i) {
        for (int trial = 0; trial < trials; ++trial) {
            ++frequencies[i][dice({experiments[i]})];
        }
    }

    std::ofstream output("results.txt");
    if (!output) {
        std::cerr << "Could not open results.txt\n";
        return 1;
    }

    output << "Sum";
    for (const Dice& experiment : experiments) {
        output << '\t' << experiment.count << 'd' << experiment.sides;
    }
    output << '\n';

    for (int sum = 1; sum <= maxSum; ++sum) {
        output << sum;
        for (const auto& frequency : frequencies) {
            output << '\t' << frequency[sum];
        }
        output << '\n';
    }

    output.close();
    if (!output) {
        std::cerr << "Could not write results.txt\n";
        return 1;
    }
}
