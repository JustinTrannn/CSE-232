#include <iostream>


int main() {
    int val {50};
    int &ref = val;


    std::cout << &val << "\n" << &ref;

    return 0;

}