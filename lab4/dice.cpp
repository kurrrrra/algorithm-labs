#include "dice.h"

#include <cctype>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>

//читаем куб + модификатор
DiceGroup readCube(const std::string& text) {
    std::istringstream input(text);
    DiceGroup group{0, 0, 0};
    char separator = '\0';

    if (!(input >> group.count >> separator >> group.cube) || separator != 'd') {
        throw std::invalid_argument("Expected a group like 2d6+2 or 3d10.");
    }

    input >> std::ws;
    if (!input.eof()) {
        char sign = '\0';
        int value = 0;
        input >> sign;

        // After the sign there must be digits, not another sign.
        int next = input.peek();
        if ((sign != '+' && sign != '-') || next < '0' || next > '9' ||
            !(input >> value)) {
            throw std::invalid_argument("Expected a modifier like +2 or -1.");
        }

        if (sign == '-') {
            value = -value;
        }
        group.modifier = value;

        if (input.peek() != std::char_traits<char>::eof()) {
            throw std::invalid_argument("Unexpected characters after a group.");
        }
    }

    if (group.count <= 0 || group.cube <= 0) {
        throw std::invalid_argument("Count and cube must be positive.");
    }

    return group;
}

//читаем строку
std::vector<DiceGroup> readInput(const std::string& text) {
    std::string cleaned;
    for (unsigned char symbol : text) {
        if (!std::isspace(symbol)) {
            cleaned += static_cast<char>(symbol);
        }
    }

    if (cleaned.empty() || cleaned.back() == ',') {
        throw std::invalid_argument("Expected a nonempty list of dice groups.");
    }

    std::istringstream input(cleaned);
    std::string part;
    std::vector<DiceGroup> groups;

    while (std::getline(input, part, ',')) {
        DiceGroup group = readCube(part);
        groups.push_back(group);
    }

    return groups;
}

//из своей шаманской системы обратно в string
std::string toString(const std::vector<DiceGroup>& groups) {
    std::ostringstream output;

    for (std::size_t i = 0; i < groups.size(); ++i) {
        if (i != 0) {
            output << ',';
        }

        const DiceGroup& group = groups[i];
        output << group.count << 'd' << group.cube;

        if (group.modifier > 0) {
            output << '+' << group.modifier;
        } else if (group.modifier < 0) {
            output << group.modifier;
        }
    }

    return output.str();
}

//
int dice(const std::vector<DiceGroup>& groups) {
    // Initialized once, not before every roll.
    static std::mt19937 generator(std::random_device{}());
    long long total = 0;

    for (const DiceGroup& group : groups) {
        if (group.count <= 0 || group.cube <= 0) {
            throw std::invalid_argument("Count and cube must be positive.");
        }

        std::uniform_int_distribution<int> distribution(1, group.cube);
        for (int i = 0; i < group.count; ++i) {
            int roll = distribution(generator);
            total += roll;
        }
        total += group.modifier;
    }

    if (total < std::numeric_limits<int>::min() ||
        total > std::numeric_limits<int>::max()) {
        throw std::overflow_error("The result does not fit in int.");
    }

    return static_cast<int>(total);
}

int dice(const std::string& text) {
    std::vector<DiceGroup> groups = readInput(text);
    int result = dice(groups);
    return result;
}
