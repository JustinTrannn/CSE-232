// Train.hpp
#pragma once
#include "Car.hpp"
#include <string>
#include <vector>

class Train
{
public:
    Train() = default;
    Train(const Train&) = delete;
    Train& operator=(const Train&) = delete;
    // the member functions of this milestone
    bool empty();
    int size();
    std::vector<std::string> manifest();
    void addToBack(std::string cargo);
    void addToFront(std::string cargo);
    bool detachFront(std::string &out);
    bool has(std::string cargo);
    int removeAll(std::string cargo);
    ~Train();
private:
    Car* front{nullptr};
    Car* back{nullptr};
    int n{0};
};