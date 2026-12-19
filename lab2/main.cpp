#include "myArray.h"

#include <iostream>

int main() {
    Array<int> numbers;
    numbers.insert(10);
    numbers.insert(20);
    numbers.insert(30);

    numbers.insert(1, 15);
    numbers.remove(2);
    numbers[0] = 5;

    std::cout << "Size: " << numbers.size() << '\n';
    std::cout << "Elements: ";
    for (int value : numbers) { std::cout << value << ' '; }
    std::cout << '\n';
}
