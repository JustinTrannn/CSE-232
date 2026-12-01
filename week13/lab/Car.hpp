// Car.hpp
// Lab 11: The Train Yard. PROVIDED. Do not edit.
//
// One train car. A train is a chain of cars: every car holds the address of
// the car coupled behind it, and the last car's next is nullptr. The Train
// class you write owns its cars: it makes each one with new and deletes it.

#pragma once

#include <string>

// Bookkeeping for the yard and the grader: counts how many Cars exist right now. You never use it.
struct CarCount
{
    inline static int alive{0};
    CarCount() { ++alive; }
    CarCount(const CarCount&) { ++alive; }
    CarCount& operator=(const CarCount&) = default;
    ~CarCount() { --alive; }
};

struct Car
{
    std::string cargo{};    // for example "coal"
    Car* next{nullptr};     // the car coupled behind this one; nullptr for the last car
    CarCount counted{};     // ignore: lets the yard count cars in memory

    ~Car() { next = nullptr; }  // ignore: a deleted car forgets its next, so reading it after delete is caught
};
