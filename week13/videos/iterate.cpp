#include <iostream>
#include <vector>

int main()
{
    std::vector<int> nums{10, 20, 30, 40};

    for (auto it{nums.begin()}; it != nums.end(); ++it)
    {
        std::cout << *it << ' ';
    }
    std::cout << '\n';
}