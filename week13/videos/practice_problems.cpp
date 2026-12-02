#include <algorithm>
#include <vector>
#include <iostream>


int main() {
    std::vector<int> x {0, 1, 3, 5, 6, 0, 5, 4, 3, 0, 7, 8, 9, 5, 5, 0, 0, 0};
    int number_of_fives {};
    number_of_fives = std::count(x.begin(), x.end(), 5);
    std::cout << "USE STD::COUNT" << "\n";
    std::cout << "Number of fives: " << number_of_fives << "\n" << "\n";

    std::cout << "Smallest number: " << std::min(1, 10) << "\n";
    std::cout << "Largest number: " << std::max(1, 10) << "\n" << "\n";

    std::reverse(x.begin(), x.end());
    for (int num : x) {
        std::cout << num << " ";
    }
    std::cout << "\n"<< "\n";

    std::replace(x.begin(), x.end(), 0, -1);
    for (int num : x) {
        std::cout << num << " ";
    }





    return 0;
}