#include "dice.h"

#include <exception>
#include <iostream>
#include <string>

int main() {
    std::cout << "Enter dice, for example 2d6+2,3d10 (empty line to quit).\n";
    std::string text;

    while (std::cout << "> " && std::getline(std::cin, text)) {
        if (text.empty()) {
            break;
        }

        try {
            std::vector<DiceGroup> groups = readInput(text);
            std::string specification = toString(groups);
            int result = dice(groups);
            std::cout << specification << " = " << result << '\n';
        } catch (const std::exception& error) {
            std::cout << "Error: " << error.what() << '\n';
        }
    }
}
