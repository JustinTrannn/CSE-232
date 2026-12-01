#include <iostream>

int main() {
    int val {5};
    int *ptr = &val;
    int *ptrToptr = ptr;

    std::cout << "Before val: " << val << "\n";
    (*ptrToptr) = 10;
    std::cout << "After val: " << val;


    return 0;
}
