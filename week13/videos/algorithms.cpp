#include <string>
#include <vector>
#include <algorithm>

// sorting with std::sort
std::vector<int> nums{4, 1, 3, 9, 7};
std::sort(nums.begin(), nums.end());
// nums → 1 3 4 7 9


// searching with std::find
std::vector<int> nums{10, 20, 30, 40};
auto it{std::find(nums.begin(), nums.end(), 30)};
// *it → 30 (found)

// counting with std::count
std::vector<int> nums{1, 2, 3, 2, 4, 2};
int twos{std::count(nums.begin(), nums.end(), 2)};
// twos → 3

// reversing with std::reverse
std::vector<int> nums{1, 2, 3, 4, 5};
std::reverse(nums.begin(), nums.end());
// nums → 5 4 3 2 1

// erasing and replacing elements
std::vector<int> nums{1, 2, 3, 2, 4, 2};
// remove the second element (value 2 at index 1)
nums.erase(nums.begin() + 1);
// nums → 1 3 2 4 2

std::replace(nums.begin(), nums.end(), 3, 9);
// nums → 1 9 2 4 2