#include <iostream>

int main() {
    int a = 10;
    int b = 20;
    int *p = &a;

    std::cout << *p << "\n";
    p = &b;
    std::cout << *p << "\n";

    return 0;
}