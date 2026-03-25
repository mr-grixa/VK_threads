#include <iostream>
#include "ApplyFunction.h"

int main() {
    std::vector<int> data = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

    std::function<void(int&)> square =[](int& x) {
        x = x * x;
    };

    std::cout << "До: ";
    for (int x : data) std::cout << x << " ";
    std::cout << "\n";

    ApplyFunction(data, square, 3);

    std::cout << "После: ";
    for (int x : data) std::cout << x << " ";
    std::cout << "\n";

    return 0;
}