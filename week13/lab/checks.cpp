// checks.cpp
// Lab 11: The Train Yard. PROVIDED. Do not edit.
//
// The grader. Switch on each group of checks once the functions it uses
// exist: delete the group's [GROUP n START] and [GROUP n END] lines, and
// un-comment its call in main.
//
// Build:  g++ -std=c++20 -Wall checks.cpp Train.cpp -o checks
// Run:    ./checks        (Windows: .\checks.exe)

#include "Car.hpp"
#include "Train.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

// =================================================================
// PROVIDED: check utilities.
// =================================================================

const char* running{""};    // the check that is running right now
const char* tip{""};        // a question to ask yourself if that check crashes
std::atomic<int> progress{0};      // counts the checks started, for the watchdog

// Runs when the program is stopped for touching memory it does not own
// (a nullptr, or a car that was already deleted), or when the system stops
// it for deleting the same car twice.
void crashed(int)
{
    std::cout << "\n[CRASH] The program was stopped during this check: " << running << "\n"
                 "        One of your functions followed a nullptr, or used a car that was already\n"
                 "        deleted (or deleted a car twice). A train with no cars has front and back\n"
                 "        equal to nullptr, and a pointer left pointing at a deleted car is just as\n"
                 "        dangerous. "
              << tip << "\n"
                 "        The tallies are not printed after a crash. To see them, comment out\n"
                 "        the call of the group that crashed in main again, and rebuild.\n";
    std::_Exit(1);
}

// Says which check is about to run, so that a crash can name it.
void now(const char* what, const char* question = "")
{
    running = what;
    tip = question;
    ++progress;
}

// Runs beside the checks. If one check takes more than two seconds, a loop of yours
// never reaches nullptr: a car whose next leads back to a car before it.
void watchdog()
{
    int seen{-1};
    int quiet{0};
    while (true)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds{100});
        int current{progress};
        quiet = (current == seen) ? quiet + 1 : 0;
        seen = current;
        if (quiet >= 20)
        {
            std::cout << "\n[HANG] This check has run for more than two seconds: " << running << "\n"
                         "       A loop of yours never reached nullptr. Somewhere a car's next leads back\n"
                         "       to a car before it, so walking the train goes round and round.\n"
                         "       Draw the pointers your function changes, in the order it changes them.\n";
            std::_Exit(1);
        }
    }
}

// True when detachFront accepts a temporary string, which a std::string&
// parameter never does: then detachFront fills in a copy, and the caller's
// string never changes.
template <typename T>
concept DetachesACopy = requires(T train) { train.detachFront(std::declval<std::string>()); };

// Prints one PASS or FAIL line for something that should be true. Returns 1 or 0.
int checkYes(std::string label, bool ok)
{
    if (ok)
    {
        std::cout << "[PASS] " << label << " -> yes\n";
        return 1;
    }
    std::cout << "[FAIL] " << label << ": no\n";
    return 0;
}

// Prints one PASS or FAIL line for a string. Returns 1 or 0.
int checkText(std::string label, std::string got, std::string expected)
{
    if (got == expected)
    {
        std::cout << "[PASS] " << label << " -> " << got << '\n';
        return 1;
    }
    std::cout << "[FAIL] " << label << ": got " << got << ", expected " << expected << '\n';
    return 0;
}

// Prints one PASS or FAIL line for a number. Returns 1 or 0.
int checkNumber(std::string label, int got, int expected)
{
    return checkText(label, std::to_string(got), std::to_string(expected));
}

// A list of cargo in words: "coal > grain > mail", or "(no cars)".
std::string listText(const std::vector<std::string>& cargos)
{
    if (cargos.empty())
    {
        return "(no cars)";
    }
    std::string text{};
    for (std::size_t i{0}; i < cargos.size(); ++i)
    {
        text += (i == 0 ? "" : " > ") + cargos.at(i);
    }
    return text;
}

std::string yesNo(bool yes)
{
    return yes ? "yes" : "no";
}

// What a train says about itself: "empty: no, size: 3, cars: coal > grain > mail".
template <typename T>
std::string lookAt(T& train)
{
    bool isEmpty{train.empty()};
    int count{train.size()};
    return "empty: " + yesNo(isEmpty) + ", size: " + std::to_string(count) + ", cars: " + listText(train.manifest());
}

// Takes over the memory of cars that were just deleted. A train that still
// holds an address of a deleted car (back, after the last car has left)
// then points into one of these, instead of silently into the next new car.
class Junk
{
public:
    static const int COUNT{12};     // how many cars it makes: not yours, and not counted below

    Junk()
    {
        for (int i{0}; i < COUNT; ++i)
        {
            cars.push_back(new Car{"junk", nullptr});
        }
    }
    Junk(const Junk&) = delete;
    Junk& operator=(const Junk&) = delete;
    ~Junk()
    {
        for (Car* car : cars)
        {
            delete car;
        }
    }

private:
    std::vector<Car*> cars{};
};

// =================================================================
// CHECKS. Once a group's functions exist, delete its [GROUP n START]
// and [GROUP n END] lines and un-comment its call in main.
// =================================================================

// [GROUP 1 START] delete this line and the [GROUP 1 END] line below to enable
int group_1()
{
    std::cout << "== Group 1: empty, size, addToBack and manifest ==\n";
    int passed{0};

    {
        now("a new train: empty(), size() and manifest()");
        Train train{};
        passed += checkText("a new train", lookAt(train), "empty: yes, size: 0, cars: (no cars)");
    }
    {
        now("addToBack three times, then manifest()");
        Train train{};
        train.addToBack("coal");
        train.addToBack("grain");
        train.addToBack("mail");
        passed += checkText("after addToBack coal, grain, mail: manifest()", listText(train.manifest()), "coal > grain > mail");
    }
    {
        now("addToBack three times, then size() and empty()");
        Train train{};
        train.addToBack("coal");
        train.addToBack("grain");
        train.addToBack("mail");
        bool isEmpty{train.empty()};
        int count{train.size()};
        passed += checkText("after three addToBack: size() and empty()", "size: " + std::to_string(count) + ", empty: " + yesNo(isEmpty), "size: 3, empty: no");
    }
    {
        now("addToBack three times: how many cars were made");
        int before{CarCount::alive};
        Train train{};
        train.addToBack("coal");
        train.addToBack("grain");
        train.addToBack("mail");
        passed += checkNumber("cars made with new by three addToBack calls", CarCount::alive - before, 3);
    }
    {
        now("addToBack on a train with no cars, then on a train with one car");
        Train train{};
        train.addToBack("coal");
        std::string first{listText(train.manifest())};
        train.addToBack("grain");
        std::string second{listText(train.manifest())};
        passed += checkText("manifest() after the first car, then after the second", first + " | " + second, "coal | coal > grain");
    }
    std::cout << "Group 1: " << passed << " / 5\n\n";
    return passed;
}
// [GROUP 1 END] */

// [GROUP 2 START] delete this line and the [GROUP 2 END] line below to enable
int group_2()
{
    std::cout << "== Group 2: addToFront ==\n";
    int passed{0};

    {
        now("addToFront three times, then manifest()");
        Train train{};
        train.addToFront("coal");
        train.addToFront("grain");
        train.addToFront("mail");
        passed += checkText("after addToFront coal, grain, mail: manifest()", listText(train.manifest()), "mail > grain > coal");
    }
    {
        now("addToFront on a train with no cars");
        Train train{};
        train.addToFront("coal");
        passed += checkText("addToFront coal on a new train", lookAt(train), "empty: no, size: 1, cars: coal");
    }
    {
        now("addToBack and addToFront mixed, then manifest()");
        Train train{};
        train.addToBack("coal");
        train.addToFront("post");
        train.addToBack("mail");
        train.addToFront("hay");
        passed += checkText("addToBack coal, addToFront post, addToBack mail, addToFront hay: manifest()", listText(train.manifest()), "hay > post > coal > mail");
    }
    {
        now("addToFront on a train with no cars, then four mixed adds: manifest(), size() and the number of cars made",
            "Did addToFront on a train with no cars set back too?");
        int before{CarCount::alive};
        Train train{};
        train.addToFront("coal");
        train.addToBack("post");
        train.addToFront("hay");
        train.addToBack("mail");
        int count{train.size()};
        int made{CarCount::alive - before};
        passed += checkText("addToFront coal, addToBack post, addToFront hay, addToBack mail: cars, size() and cars made",
                            listText(train.manifest()) + ", size: " + std::to_string(count) + ", made: " + std::to_string(made), "hay > coal > post > mail, size: 4, made: 4");
    }
    {
        now("addToFront on a train with no cars, then addToBack twice",
            "Did addToFront on a train with no cars set back too?");
        Train train{};
        train.addToFront("coal");
        train.addToBack("grain");
        train.addToBack("mail");
        passed += checkText("addToFront coal on a new train, then addToBack grain, mail: manifest()", listText(train.manifest()), "coal > grain > mail");
    }
    std::cout << "Group 2: " << passed << " / 5\n\n";
    return passed;
}
// [GROUP 2 END] */

// /* [GROUP 3 START] delete this line and the [GROUP 3 END] line below to enable
int group_3()
{
    std::cout << "== Group 3: detachFront and the destructor ==\n";
    int passed{0};

    {
        now("detachFront on a train with no cars");
        Train train{};
        std::string out{"untouched"};
        bool result{train.detachFront(out)};
        passed += checkText("detachFront on a train with no cars: result, and out", (result ? "true" : "false") + std::string{", out is "} + out, "false, out is untouched");
    }
    {
        now("detachFront on a train of coal, grain, mail");
        Train train{};
        train.addToBack("coal");
        train.addToBack("grain");
        train.addToBack("mail");
        std::string out{"untouched"};
        bool result{train.detachFront(out)};
        std::string cars{listText(train.manifest())};
        int count{train.size()};
        if (DetachesACopy<Train>)
        {
            std::cout << "  detachFront takes its parameter as a copy: out is still \"" << out << "\".\n"
                         "  A std::string& is another name for the caller's string; a std::string is a copy.\n";
        }
        passed += checkText("detachFront on coal, grain, mail: result, out, the rest and size()",
                            (result ? "true" : "false") + std::string{", out is "} + out + ", the rest is " + cars + ", size " + std::to_string(count),
                            "true, out is coal, the rest is grain > mail, size 2");
    }
    {
        now("detachFront: is the car deleted?");
        Train train{};
        train.addToBack("coal");
        train.addToBack("grain");
        train.addToBack("mail");
        int before{CarCount::alive};
        std::string out{};
        train.detachFront(out);
        passed += checkNumber("cars that left memory when detachFront unloaded one car", before - CarCount::alive, 1);
    }
    {
        now("detachFront takes the only car, then addToBack twice",
            "When the last car leaves, back must become nullptr too.");
        int before{CarCount::alive};
        Train train{};
        train.addToBack("coal");
        std::string out{};
        train.detachFront(out);
        Junk junk{};
        train.addToBack("mail");
        train.addToBack("post");
        passed += checkText("detachFront took the only car, then addToBack mail, post: manifest() and cars in memory",
                            listText(train.manifest()) + ", cars in memory: " + std::to_string(CarCount::alive - before - Junk::COUNT),
                            "mail > post, cars in memory: 2");
    }
    {
        now("detachFront takes the only car, then addToFront and addToBack",
            "When the last car leaves, back must become nullptr too.");
        Train train{};
        train.addToFront("coal");
        std::string out{};
        train.detachFront(out);
        Junk junk{};
        train.addToFront("mail");
        train.addToBack("post");
        passed += checkText("detachFront took the only car, then addToFront mail and addToBack post: manifest()", listText(train.manifest()), "mail > post");
    }
    if (!std::is_trivially_destructible_v<Train>)
    {
        {
            now("a Train of 3 cars goes out of scope");
            int before{CarCount::alive};
            {
                Train train{};
                train.addToBack("coal");
                train.addToBack("grain");
                train.addToBack("mail");
            }
            passed += checkNumber("cars still in memory after a Train of 3 cars went out of scope", CarCount::alive - before, 0);
        }
        {
            now("a Train built with addToFront, one car unloaded, goes out of scope");
            int before{CarCount::alive};
            {
                Train train{};
                train.addToFront("mail");
                train.addToFront("grain");
                train.addToFront("coal");
                std::string out{};
                train.detachFront(out);
            }
            passed += checkNumber("cars still in memory after a Train of grain, mail went out of scope", CarCount::alive - before, 0);
        }
    }
    else
    {
        std::cout << "[FAIL] Train has a destructor: no. Without one, the cars of a Train that goes out of scope\n"
                     "       are never deleted. Nobody can reach them, and they stay in memory for good.\n"
                     "       Declare ~Train() in the class and write it: it deletes every car.\n";
        std::cout << "[FAIL] (the second destructor check, for the same reason)\n";
    }
    std::cout << "Group 3: " << passed << " / 7\n\n";
    return passed;
}
// [GROUP 3 END] */

// /* [GROUP 4 START] delete this line and the [GROUP 4 END] line below to enable
int group_4()
{
    std::cout << "== Group 4: has and removeAll ==\n";
    int passed{0};

    {
        now("has");
        Train train{};
        Train nobody{};
        train.addToBack("coal");
        train.addToBack("grain");
        train.addToBack("mail");
        bool grain{train.has("grain")};
        bool fish{train.has("fish")};
        bool onNobody{nobody.has("coal")};
        passed += checkText("has(\"grain\"), has(\"fish\") and has(\"coal\") on a train with no cars",
                            "grain: " + yesNo(grain) + ", fish: " + yesNo(fish) + ", no cars: " + yesNo(onNobody),
                            "grain: yes, fish: no, no cars: no");
    }
    {
        now("removeAll of two cars in the middle");
        Train train{};
        train.addToBack("coal");
        train.addToBack("fish");
        train.addToBack("fish");
        train.addToBack("grain");
        int before{CarCount::alive};
        int removed{train.removeAll("fish")};
        int deleted{before - CarCount::alive};
        int count{train.size()};
        passed += checkText("removeAll(\"fish\") on coal, fish, fish, grain: returned, deleted, the rest, size()",
                            "removed " + std::to_string(removed) + ", deleted " + std::to_string(deleted) + ", " + listText(train.manifest()) + ", size " + std::to_string(count),
                            "removed 2, deleted 2, coal > grain, size 2");
    }
    {
        now("removeAll of a run of cars at the front");
        Train train{};
        for (std::string cargo : {"fish", "fish", "coal", "fish", "fish", "oil", "fish"})
        {
            train.addToBack(cargo);
        }
        int before{CarCount::alive};
        int removed{train.removeAll("fish")};
        int deleted{before - CarCount::alive};
        int count{train.size()};
        std::string rest{listText(train.manifest())};
        Junk junk{};
        train.addToBack("mail");
        passed += checkText("removeAll(\"fish\") on fish, fish, coal, fish, fish, oil, fish: returned, deleted, the rest, size(), then addToBack mail",
                            "removed " + std::to_string(removed) + ", deleted " + std::to_string(deleted) + ", " + rest + ", size " + std::to_string(count) + ", then " + listText(train.manifest()),
                            "removed 5, deleted 5, coal > oil, size 2, then coal > oil > mail");
    }
    {
        now("removeAll of the back car, then addToBack",
            "When the back car is removed, back must point to the new last car.");
        Train train{};
        train.addToBack("coal");
        train.addToBack("grain");
        train.addToBack("fish");
        int removed{train.removeAll("fish")};
        Junk junk{};
        train.addToBack("mail");
        passed += checkText("removeAll(\"fish\") on coal, grain, fish, then addToBack mail: returned and manifest()",
                            "removed " + std::to_string(removed) + ", " + listText(train.manifest()),
                            "removed 1, coal > grain > mail");
    }
    {
        now("removeAll of cargo that is not on the train");
        Train train{};
        Train nobody{};
        train.addToBack("coal");
        train.addToBack("grain");
        int removed{train.removeAll("fish")};
        int onNobody{nobody.removeAll("fish")};
        passed += checkText("removeAll(\"fish\") on coal, grain, and on a train with no cars: returned, the rest, size()",
                            "removed " + std::to_string(removed) + ", " + listText(train.manifest()) + ", size " + std::to_string(train.size()) + "; no cars: removed " + std::to_string(onNobody),
                            "removed 0, coal > grain, size 2; no cars: removed 0");
    }
    {
        now("removeAll of every car, then addToBack",
            "When every car is removed, front and back must both be nullptr.");
        Train train{};
        train.addToBack("fish");
        train.addToBack("fish");
        train.addToBack("fish");
        int before{CarCount::alive};
        int removed{train.removeAll("fish")};
        int deleted{before - CarCount::alive};
        std::string state{lookAt(train)};
        Junk junk{};
        train.addToBack("coal");
        passed += checkText("removeAll(\"fish\") on fish, fish, fish: returned, deleted, the train, then addToBack coal",
                            "removed " + std::to_string(removed) + ", deleted " + std::to_string(deleted) + ", " + state + ", then " + listText(train.manifest()),
                            "removed 3, deleted 3, empty: yes, size: 0, cars: (no cars), then coal");
    }
    std::cout << "Group 4: " << passed << " / 6\n\n";
    return passed;
}
// [GROUP 4 END] */

int main()
{
    std::signal(SIGSEGV, crashed);
    std::signal(SIGABRT, crashed);
    std::thread{watchdog}.detach();     // stops the program if a check never ends
    std::cout << std::unitbuf;      // print every line at once, so nothing is lost in a crash
    int milestone1{0};
    int milestone2{0};
    // Un-comment each call together with its group above.
    milestone1 += group_1();
    milestone1 += group_2();
    milestone2 += group_3();
    milestone2 += group_4();
    std::cout << "Milestone 1: " << milestone1 << " / 10 checks passed\n";
    std::cout << "Milestone 2: " << milestone2 << " / 13 checks passed\n";
    return 0;
}
