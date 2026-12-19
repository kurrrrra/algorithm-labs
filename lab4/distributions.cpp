#include "dice.h"

#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

int main() {
    constexpr int experiments = 100000;
    // The same horizontal scale for all six charts: one # = 0.5 percentage points.
    constexpr double percentPerMark = 0.5;
    const std::string specifications[] = {
        "1d6", "2d6", "3d6", "1d10", "2d10", "3d10"
    };

    std::cout << "Experimental distributions; " << experiments << " rolls each.\n"
              << "Bar scale: one # = " << percentPerMark << " percentage points.\n";

    for (const std::string& specification : specifications) {
        std::vector<DiceGroup> groups = readInput(specification);
        const DiceGroup& group = groups[0];
        int minimum = group.count;
        int maximum = group.count * group.cube;
        std::vector<int> frequencies(maximum + 1, 0);

        for (int i = 0; i < experiments; ++i) {
            int result = dice(groups);
            ++frequencies[result];
        }

        std::cout << '\n' << specification << "\nSum   Count   Probability (%)\n";
        for (int sum = minimum; sum <= maximum; ++sum) {
            double percent = 100.0 * frequencies[sum] / experiments;
            int length = static_cast<int>(percent / percentPerMark + 0.5);
            std::string bar(length, '#');

            std::cout << std::setw(3) << sum << "  "
                      << std::setw(6) << frequencies[sum] << "  "
                      << std::fixed << std::setprecision(2)
                      << std::setw(6) << percent << "  " << bar << '\n';
        }
    }
}
