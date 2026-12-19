#ifndef LAB4_DICE_H
#define LAB4_DICE_H

#include <string>
#include <vector>

struct DiceGroup {
    int count;
    int cube;
    int modifier;
};

DiceGroup readCube(const std::string& text);
std::vector<DiceGroup> readInput(const std::string& text);
std::string toString(const std::vector<DiceGroup>& groups);

int dice(const std::vector<DiceGroup>& groups);
int dice(const std::string& text);

#endif
