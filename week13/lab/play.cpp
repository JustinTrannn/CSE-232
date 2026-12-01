// play.cpp
// Lab 11: The Train Yard. PROVIDED. Do not edit.
//
// The yard. It runs before you have written anything, and it does more as
// your Train class grows: every function the yard finds in Train.hpp makes
// another command work, and the screen counts how many it has found. The
// yard also counts how many cars exist in memory, so a car that nobody
// deleted shows up on the screen.
//
// Build:  g++ -std=c++20 -Wall play.cpp -o play              (no Train.hpp yet)
//         g++ -std=c++20 -Wall play.cpp Train.cpp -o play    (Train.hpp + Train.cpp)
// Run:    ./play          (Windows: .\play.exe)

#include "Car.hpp"

class Train;    // yours, in Train.hpp

#if __has_include("Train.hpp")
#include "Train.hpp"
const bool TRAIN_FILE{true};
#else
const bool TRAIN_FILE{false};
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <concepts>
#include <cctype>
#include <csignal>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

const int SCREEN_WIDTH{78};     // characters across the picture
const int FUNCTION_COUNT{9};    // the functions the yard looks for (the destructor counts as one)
const int ENGINE_WIDTH{11};     // the engine and its coupling
const int CAR_WIDTH{11};        // one car and its coupling
const int MAX_DRAWN{6};         // cars that fit on the screen

// =================================================================
// Finding your class and functions.
// The yard asks the compiler whether each function it needs exists, with
// the right parameters and return type. If it does, the yard calls it. If
// not, the command says what is missing. You do not need to understand how
// this part works; it is well beyond this course.
// =================================================================

template <typename T>
concept TrainReady = requires { T{}; };

struct NoTrain
{
};

// Your class once it is ready, and a stand-in until then.
const bool TRAIN_READY{TrainReady<Train>};
using Yard = std::conditional_t<TrainReady<Train>, Train, NoTrain>;

template <typename T>
concept HasEmpty = requires(T t) { { t.empty() } -> std::convertible_to<bool>; };
template <typename T>
concept HasSize = requires(T t) { { t.size() } -> std::convertible_to<int>; };
template <typename T>
concept CanAddBack = requires(T t, std::string cargo) { t.addToBack(cargo); };
template <typename T>
concept CanAddFront = requires(T t, std::string cargo) { t.addToFront(cargo); };
template <typename T>
concept CanManifest = requires(T t) { { t.manifest() } -> std::convertible_to<std::vector<std::string>>; };
template <typename T>
concept DetachesACopy = requires(T t) { t.detachFront(std::declval<std::string>()); };
template <typename T>
concept CanDetach = requires(T t, std::string& out) { { t.detachFront(out) } -> std::convertible_to<bool>; } && !DetachesACopy<T>;
template <typename T>
concept CanHas = requires(T t, std::string cargo) { { t.has(cargo) } -> std::convertible_to<bool>; };
template <typename T>
concept CanRemoveAll = requires(T t, std::string cargo) { { t.removeAll(cargo) } -> std::convertible_to<int>; };
template <typename T>
concept HasDestructor = TrainReady<T> && !std::is_trivially_destructible_v<T>;

const char* running{""};    // the function of yours that the yard is calling right now

// Runs when the program is stopped for touching memory it does not own, or
// for deleting a car twice.
void crashed(int)
{
    std::cout << "\n\n  CRASH! The yard was stopped while your " << running << " was running.\n"
                 "  The bug is there or in a function of yours that it calls. It followed a\n"
                 "  nullptr, or a car that was already deleted, or deleted a car twice.\n"
                 "  Remember: a train with no cars has front and back equal to nullptr, and\n"
                 "  a pointer left pointing at a deleted car is as dangerous as nullptr.\n\n"
              << std::flush;
    std::_Exit(1);
}

template <typename T>
bool callEmpty(T& t)
{
    if constexpr (HasEmpty<T>)
    {
        running = "empty()";
        return t.empty();
    }
    else
    {
        return false;
    }
}

template <typename T>
int callSize(T& t)
{
    if constexpr (HasSize<T>)
    {
        running = "size()";
        return static_cast<int>(t.size());
    }
    else
    {
        return -1;
    }
}

template <typename T>
void callAddToBack(T& t, std::string cargo)
{
    if constexpr (CanAddBack<T>)
    {
        running = "addToBack()";
        t.addToBack(cargo);
    }
}

template <typename T>
void callAddToFront(T& t, std::string cargo)
{
    if constexpr (CanAddFront<T>)
    {
        running = "addToFront()";
        t.addToFront(cargo);
    }
}

template <typename T>
std::vector<std::string> callManifest(T& t)
{
    if constexpr (CanManifest<T>)
    {
        running = "manifest()";
        return t.manifest();
    }
    else
    {
        return {};
    }
}

template <typename T>
bool callDetachFront(T& t, std::string& out)
{
    if constexpr (CanDetach<T>)
    {
        running = "detachFront()";
        return t.detachFront(out);
    }
    else
    {
        return false;
    }
}

template <typename T>
bool callHas(T& t, std::string cargo)
{
    if constexpr (CanHas<T>)
    {
        running = "has()";
        return t.has(cargo);
    }
    else
    {
        return false;
    }
}

template <typename T>
int callRemoveAll(T& t, std::string cargo)
{
    if constexpr (CanRemoveAll<T>)
    {
        running = "removeAll()";
        return static_cast<int>(t.removeAll(cargo));
    }
    else
    {
        return 0;
    }
}

int functionsFound()
{
    std::array<bool, FUNCTION_COUNT> found{HasEmpty<Yard>, HasSize<Yard>,    CanAddBack<Yard>,   CanAddFront<Yard>, CanManifest<Yard>,
                                           CanDetach<Yard>, CanHas<Yard>,    CanRemoveAll<Yard>, HasDestructor<Yard>};
    return static_cast<int>(std::count(found.begin(), found.end(), true));
}

// =================================================================
// The yard: one Train, and what the yard expects of it.
// =================================================================

std::optional<Yard> train{};            // yours, once it exists; it can be destroyed and built again
std::vector<std::string> mirror{};      // what the train should hold, by the yard's own reckoning (used while manifest() is missing)

struct Order
{
    std::string text;
    std::string hint;
};

const std::array<Order, 5> ORDERS{{
    {"build the train  coal > grain > mail", "back coal,  back grain,  back mail"},
    {"put the post car in front:  post > coal > grain > mail", "front post"},
    {"unload two cars, and watch the cars in memory drop", "unload,  unload"},
    {"a bad batch: fish, coal, fish, fish, oil. Scrap the fish: coal > oil", "reset,  back fish,  back coal,  back fish,  back fish,  back oil,  scrap fish"},
    {"send the train off and leave zero cars in memory", "go"}}};

int ordersDone{0};
int lostIgnored{0};     // cars already lost in memory when the current order began

// What the yard sees after your functions have run.
struct Snapshot
{
    bool hasTrain{false};
    bool canSee{false};                 // manifest() exists
    std::vector<std::string> cargos{};  // manifest()
    int inMemory{0};                    // cars that exist right now
    int onTrack{-1};                    // cars on the track: from manifest(), else size(); -1 when unknown
    int reportedSize{-1};               // what size() says; -1 when it is missing
    int reportedEmpty{-1};              // what empty() says: 1 yes, 0 no; -1 when it is missing
};

Snapshot takeSnapshot()
{
    Snapshot s{};
    s.inMemory = CarCount::alive;
    s.hasTrain = train.has_value();
    if (!s.hasTrain)
    {
        return s;
    }
    s.canSee = CanManifest<Yard>;
    if (s.canSee)
    {
        s.cargos = callManifest(*train);
    }
    if (HasSize<Yard>)
    {
        s.reportedSize = callSize(*train);
    }
    if (HasEmpty<Yard>)
    {
        s.reportedEmpty = callEmpty(*train) ? 1 : 0;
    }
    s.onTrack = s.canSee ? static_cast<int>(s.cargos.size()) : s.reportedSize;
    return s;
}

// Cars that exist in memory but are not on the track.
int lostCars(const Snapshot& s)
{
    return s.onTrack >= 0 ? std::max(0, s.inMemory - s.onTrack) : 0;
}

// The train as the yard knows it: manifest() when it exists, else the yard's own list.
std::vector<std::string> viewNow()
{
    if (train.has_value() && CanManifest<Yard>)
    {
        return callManifest(*train);
    }
    return mirror;
}

std::string chain(const std::vector<std::string>& list)
{
    if (list.empty())
    {
        return "(no cars)";
    }
    std::string text{};
    for (std::size_t i{0}; i < list.size(); ++i)
    {
        text += (i == 0 ? "" : " > ") + list.at(i);
    }
    return text;
}

std::string plural(int count, std::string one, std::string many)
{
    return std::to_string(count) + " " + (count == 1 ? one : many);
}

void buildTrain()
{
    if (TRAIN_READY)
    {
        running = "the Train constructor";
        train.emplace();
    }
    mirror.clear();
}

void destroyTrain()
{
    if (train.has_value())
    {
        running = "~Train(), the destructor,";
        train.reset();
    }
}

// =================================================================
// Drawing
// =================================================================

// Lets older Windows consoles understand the screen-clearing codes.
void enableAnsi()
{
#ifdef _WIN32
    HANDLE out{GetStdHandle(STD_OUTPUT_HANDLE)};
    DWORD mode{0};
    if (GetConsoleMode(out, &mode))
    {
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

void frameDelay()
{
    if (std::getenv("TRAIN_NO_DELAY") == nullptr)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(110));
    }
}

// Writes text into the picture at (row, col), ignoring anything outside it.
void put(std::vector<std::string>& rows, int row, int col, std::string text)
{
    if (row < 0 || row >= static_cast<int>(rows.size()))
    {
        return;
    }
    for (std::size_t i{0}; i < text.size(); ++i)
    {
        int c{col + static_cast<int>(i)};
        if (c >= 0 && c < SCREEN_WIDTH)
        {
            rows.at(row).at(c) = text.at(i);
        }
    }
}

// Breaks a long caption into lines that fit the screen.
std::string wrap(std::string text)
{
    std::string result{};
    std::string line{"  "};
    std::string word{};
    text += ' ';
    for (char c : text)
    {
        if (c == ' ' || c == '\n')
        {
            if (line.size() + word.size() > static_cast<std::size_t>(SCREEN_WIDTH) && line.size() > 2)
            {
                result += line + "\n";
                line = "  ";
            }
            line += word + ' ';
            word = "";
            if (c == '\n')
            {
                result += line + "\n";
                line = "  ";
            }
        }
        else
        {
            word += c;
        }
    }
    return result + line + "\n";
}

std::string padded(std::string cargo)
{
    std::string text{cargo.substr(0, 6)};
    while (text.size() < 6)
    {
        text += ' ';
    }
    return text;
}

// Draws the whole screen. shift moves the train to the left (for the go
// animation); frame picks the smoke (-1 for none).
void drawScreen(const Snapshot& s, int shift, int frame, std::string caption)
{
    std::cout << "\x1b[2J\x1b[H";
    std::cout << "  THE TRAIN YARD" << std::string(8, ' ') << "your Train.hpp: " << functionsFound() << " / " << FUNCTION_COUNT << " functions found\n\n";
    if (ordersDone < static_cast<int>(ORDERS.size()))
    {
        std::cout << "  order " << (ordersDone + 1) << " of " << ORDERS.size() << ":   " << ORDERS.at(static_cast<std::size_t>(ordersDone)).text << "\n";
        std::cout << "  try:   " << ORDERS.at(static_cast<std::size_t>(ordersDone)).hint << "\n";
    }
    else
    {
        std::cout << "  every order is delivered. The yard is yours: build any train you like.\n\n";
    }

    std::vector<std::string> rows(5, std::string(SCREEN_WIDTH, ' '));
    int x{2 - shift};
    int drawn{std::min(static_cast<int>(s.cargos.size()), MAX_DRAWN)};
    if (frame >= 0)
    {
        const std::vector<std::string> puffs{"o", "O", "o"};
        put(rows, 1, x + 5, puffs.at(static_cast<std::size_t>(frame % 3)));
        put(rows, 0, x + 8 + (frame % 2), (frame % 2 == 0) ? "o" : "O");
    }
    put(rows, 2, x, " __||____ ");
    put(rows, 3, x, "/  232   |");
    put(rows, 4, x, "'-OO--OO-'");
    if (drawn > 0)
    {
        put(rows, 3, x + ENGINE_WIDTH - 1, "=");
    }
    for (int i{0}; i < drawn; ++i)
    {
        int col{x + ENGINE_WIDTH + CAR_WIDTH * i};
        put(rows, 2, col, " ________ ");
        put(rows, 3, col, "| " + padded(s.cargos.at(static_cast<std::size_t>(i))) + " |");
        put(rows, 4, col, "'-o----o-'");
        if (i + 1 < static_cast<int>(s.cargos.size()))
        {
            put(rows, 3, col + CAR_WIDTH - 1, "=");
        }
    }
    for (const std::string& row : rows)
    {
        std::cout << row << "\n";
    }
    std::cout << " " << std::string(SCREEN_WIDTH, '=') << "\n";

    // The same train, the way your functions see it.
    if (!s.hasTrain)
    {
        std::cout << "  The yard has no train yet: a class Train in Train.hpp comes in Milestone 1.\n";
    }
    else if (!s.canSee)
    {
        std::cout << "  The yard cannot see the train: manifest() is not written yet.\n";
    }
    else
    {
        std::cout << "  manifest():  " << chain(s.cargos) << (static_cast<int>(s.cargos.size()) > MAX_DRAWN ? "   (the picture shows the first 6 cars)" : "") << "\n";
    }
    std::cout << "  size(): " << (s.reportedSize >= 0 ? std::to_string(s.reportedSize) : std::string{"?"});
    std::cout << "      empty(): " << (s.reportedEmpty < 0 ? std::string{"?"} : (s.reportedEmpty == 1 ? std::string{"yes"} : std::string{"no"})) << "\n";
    std::cout << "  cars in memory: " << s.inMemory << "      on the track: " << (s.onTrack >= 0 ? std::to_string(s.onTrack) : std::string{"?"}) << "\n";
    if (s.onTrack >= 0 && s.inMemory > s.onTrack)
    {
        int lost{s.inMemory - s.onTrack};
        std::cout << "  " << plural(lost, "car is", "cars are") << " lost in memory: nobody deleted " << (lost == 1 ? "it" : "them") << " (a memory leak)\n";
    }
    else if (s.onTrack >= 0 && s.inMemory < s.onTrack)
    {
        std::cout << "  the track shows more cars than memory holds: a car was deleted while still on the train\n";
    }
    else
    {
        std::cout << "\n";
    }
    std::cout << " " << std::string(SCREEN_WIDTH, '-') << "\n";
    std::cout << wrap(caption) << "\n";
}

// The train leaves to the left, then rolls back in from the right.
void depart(const Snapshot& s)
{
    int length{ENGINE_WIDTH + CAR_WIDTH * std::min(static_cast<int>(s.cargos.size()), MAX_DRAWN)};
    int frame{0};
    for (int shift{0}; shift < length + 6; shift += 5)
    {
        drawScreen(s, shift, frame, "The train pulls out...");
        frameDelay();
        ++frame;
    }
}

// =================================================================
// Judging: what should have happened, and what did.
// =================================================================

std::string missing(std::string function)
{
    if (!TRAIN_FILE)
    {
        return "Train.hpp was not found. The train comes to life in Milestone 1.";
    }
    if (!train.has_value())
    {
        return "Train.hpp has no class Train with a default constructor yet.";
    }
    if (function == "detachFront" && DetachesACopy<Yard>)
    {
        return "detachFront() takes a copy of the string: its parameter is a std::string, not a std::string&. "
               "It fills in the copy, and the caller's string never changes.";
    }
    return function + "() was not found in Train.hpp (or its parameters or return type differ from the guide).";
}

// Compares the train with what it should hold after function ran. Returns an
// empty string when all is well, otherwise the problems in words.
// carsWanted: how many more cars should exist in memory than before (negative: fewer).
std::string judge(std::string function, const std::vector<std::string>& expected, int carsWanted, int carsChanged, std::string hint)
{
    Snapshot s{takeSnapshot()};
    std::vector<std::string> problems{};
    if (s.canSee && s.cargos != expected)
    {
        problems.push_back(function + "() ran, but the train is now   " + chain(s.cargos) + "   and it should be   " + chain(expected) + ". " + hint);
    }
    if (carsChanged != carsWanted)
    {
        std::string text{function + "() changed the cars in memory by " + std::to_string(carsChanged) + ", and it should be " + std::to_string(carsWanted) + ". "};
        if (carsWanted < 0 && carsChanged > carsWanted)
        {
            text += "A car that leaves the train stays in memory until somebody deletes it: every car made with new needs a delete (a memory leak).";
        }
        else if (carsWanted <= 0 && carsChanged < carsWanted)
        {
            text += "More cars were deleted than left the train: a car was deleted while still coupled, or deleted twice.";
        }
        else if (carsWanted == 0)
        {
            text += "Nothing should be made or deleted here.";
        }
        else if (carsChanged > carsWanted)
        {
            text += "Each car is made once, with one new. Do not copy a Car.";
        }
        else
        {
            text += "Is every new car made with new?";
        }
        problems.push_back(text);
    }
    int truth{s.canSee ? static_cast<int>(s.cargos.size()) : static_cast<int>(expected.size())};
    if (s.reportedSize >= 0 && s.reportedSize != truth)
    {
        problems.push_back("size() says " + std::to_string(s.reportedSize) + ", but the train has " + plural(truth, "car", "cars") +
                           ". Is n updated in every function that adds or removes cars?");
    }
    if (s.reportedEmpty >= 0 && (s.reportedEmpty == 1) != (truth == 0))
    {
        problems.push_back(std::string{"empty() says "} + (s.reportedEmpty == 1 ? "yes" : "no") + ", but the train has " + plural(truth, "car", "cars") + ".");
    }
    std::string text{};
    for (const std::string& problem : problems)
    {
        text += (text.empty() ? "" : "\n") + problem;
    }
    return text;
}

// =================================================================
// The commands
// =================================================================

const std::string HELP_TEXT{
    "back CARGO: couple a new car behind the last car (addToBack)\n"
    "front CARGO: couple a new car in front of the first car (addToFront)\n"
    "unload: take the first car off, and delete it (detachFront)\n"
    "has CARGO: is there a car with that cargo? (has)\n"
    "scrap CARGO: remove every car with that cargo (removeAll)\n"
    "go: the train departs; then it is destroyed and a new empty one is made (the destructor)\n"
    "reset: destroy the train and make a new empty one          quit: leave\n"
    "CARGO is any word of 1 to 6 lowercase letters, for example coal."};

std::vector<std::string> split(std::string line)
{
    std::vector<std::string> words{};
    std::string word{};
    for (char c : line + " ")
    {
        if (c == ' ' || c == '\t' || c == '\r')
        {
            if (!word.empty())
            {
                words.push_back(word);
                word = "";
            }
        }
        else
        {
            word += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
    }
    return words;
}

bool validCargo(std::string word)
{
    if (word.empty() || word.size() > 6)
    {
        return false;
    }
    for (char c : word)
    {
        if (c < 'a' || c > 'z')
        {
            return false;
        }
    }
    return true;
}

std::string commandBack(std::string cargo)
{
    if (!train.has_value() || !CanAddBack<Yard>)
    {
        return missing("addToBack");
    }
    std::vector<std::string> before{viewNow()};
    std::vector<std::string> expected{before};
    expected.push_back(cargo);
    int aliveBefore{CarCount::alive};
    callAddToBack(*train, cargo);
    int changed{CarCount::alive - aliveBefore};
    mirror = expected;
    std::string hint{before.empty() ? "On a train with no cars, the new car is both the front and the back."
                                    : "addToBack couples the new car behind the car that back points to. Is back up to date? "
                                      "It must change when the first car arrives, when a car is added to the front of a train with no cars, and when the last car leaves."};
    std::string problem{judge("addToBack", expected, 1, changed, hint)};
    if (!problem.empty())
    {
        return problem;
    }
    return "Clank. A " + cargo + " car is made with new and coupled at the back" + (before.empty() ? ": it is the first car, so front and back both hold its address." : ": the old last car's next points to it, and back now holds its address.");
}

std::string commandFront(std::string cargo)
{
    if (!train.has_value() || !CanAddFront<Yard>)
    {
        return missing("addToFront");
    }
    std::vector<std::string> before{viewNow()};
    std::vector<std::string> expected{before};
    expected.insert(expected.begin(), cargo);
    int aliveBefore{CarCount::alive};
    callAddToFront(*train, cargo);
    int changed{CarCount::alive - aliveBefore};
    mirror = expected;
    std::string problem{judge("addToFront", expected, 1, changed, "The new car's next must be the old front, and front must hold the new car.")};
    if (!problem.empty())
    {
        return problem;
    }
    if (before.empty())
    {
        return "Clank. A " + cargo + " car is made with new. It is the first car, so it is the front and also the back: addToFront has to set both.";
    }
    return "Clank. A " + cargo + " car is made with new, its next points to the old front, and front now holds its address.";
}

std::string commandUnload()
{
    if (!train.has_value() || !CanDetach<Yard>)
    {
        return missing("detachFront");
    }
    std::vector<std::string> before{viewNow()};
    std::vector<std::string> expected{before};
    if (!expected.empty())
    {
        expected.erase(expected.begin());
    }
    std::string out{"(nothing)"};
    int aliveBefore{CarCount::alive};
    bool result{callDetachFront(*train, out)};
    int changed{CarCount::alive - aliveBefore};
    mirror = expected;
    std::vector<std::string> problems{};
    if (before.empty())
    {
        if (result)
        {
            problems.push_back("detachFront() returned true, but the train has no cars. It should return false.");
        }
        if (out != "(nothing)")
        {
            problems.push_back("detachFront() changed out for a train with no cars. It should leave it alone.");
        }
    }
    else
    {
        if (!result)
        {
            problems.push_back("detachFront() returned false, but the train has cars. It should return true.");
        }
        else if (out != before.front())
        {
            problems.push_back("detachFront() put \"" + out + "\" in out, but the front car carries " + before.front() + ".");
        }
    }
    std::string rest{judge("detachFront", expected, before.empty() ? 0 : -1, changed,
                           "After the front car is unhooked, front is the car behind it. When it was the last car, back must become nullptr too.")};
    if (!rest.empty())
    {
        problems.push_back(rest);
    }
    if (!problems.empty())
    {
        std::string text{};
        for (const std::string& problem : problems)
        {
            text += (text.empty() ? "" : "\n") + problem;
        }
        return text;
    }
    if (before.empty())
    {
        return "There is nothing to unload: the train has no cars. detachFront() returned false, and nothing changed.";
    }
    return "Hiss. The " + out + " car is unloaded: detachFront() put its cargo in out, unhooked the car and deleted it.";
}

std::string commandHas(std::string cargo)
{
    if (!train.has_value() || !CanHas<Yard>)
    {
        return missing("has");
    }
    std::vector<std::string> before{viewNow()};
    bool truth{std::find(before.begin(), before.end(), cargo) != before.end()};
    int aliveBefore{CarCount::alive};
    bool result{callHas(*train, cargo)};
    int changed{CarCount::alive - aliveBefore};
    std::string problem{judge("has", before, 0, changed, "has only looks at the train; it must not change it.")};
    if (result != truth)
    {
        problem = std::string{"has(\""} + cargo + "\") returned " + (result ? "true" : "false") + ", but " +
                  (truth ? "a car carries " + cargo + "." : "no car carries " + cargo + ".") + (problem.empty() ? "" : "\n" + problem);
    }
    if (!problem.empty())
    {
        return problem;
    }
    return truth ? "has() found a " + cargo + " car: true." : "No car carries " + cargo + ": has() returned false.";
}

std::string commandScrap(std::string cargo)
{
    if (!train.has_value() || !CanRemoveAll<Yard>)
    {
        return missing("removeAll");
    }
    std::vector<std::string> before{viewNow()};
    std::vector<std::string> expected{};
    for (const std::string& each : before)
    {
        if (each != cargo)
        {
            expected.push_back(each);
        }
    }
    int count{static_cast<int>(before.size() - expected.size())};
    int aliveBefore{CarCount::alive};
    int removed{callRemoveAll(*train, cargo)};
    int changed{CarCount::alive - aliveBefore};
    mirror = expected;
    std::string problem{judge("removeAll", expected, -count, changed,
                              "Cars can be at the front (several in a row), in the middle or at the back. When the last car is removed, back must point to the new last car.")};
    if (removed != count)
    {
        problem = "removeAll() returned " + std::to_string(removed) + ", but " + plural(count, "car carries", "cars carry") + " " + cargo + "." +
                  (problem.empty() ? "" : "\n" + problem);
    }
    if (!problem.empty())
    {
        return problem;
    }
    if (count == 0)
    {
        return "No car carries " + cargo + ": removeAll() returned 0, and nothing changed.";
    }
    return "Scrap! removeAll() unhooked and deleted " + plural(count, "car", "cars") + " carrying " + cargo + ", and returned " + std::to_string(count) + ".";
}

// Destroys the train and builds a new empty one, and says how many cars that left in memory.
std::string sendAway(const Snapshot& s)
{
    int lostBefore{lostCars(s)};
    destroyTrain();
    buildTrain();
    int left{CarCount::alive};
    lostIgnored = left;
    int leaked{left - lostBefore};
    if (left == 0)
    {
        return "The train is destroyed and every car was deleted: 0 cars are left in memory.";
    }
    if (leaked <= 0)
    {
        return "Every car of this train was deleted, but " + plural(left, "car", "cars") + " lost earlier " + (left == 1 ? "is" : "are") + " still in memory.";
    }
    std::string text{plural(leaked, "car was", "cars were") + " not deleted when the train was destroyed: " + std::to_string(left) + " in memory, none on the track (a memory leak). "};
    if (!HasDestructor<Yard>)
    {
        text += "Train has no destructor yet: it is the last function of Milestone 2, and it deletes every car.";
    }
    else
    {
        text += "~Train() ran, but it did not delete every car. Does it follow next from front all the way to the end?";
    }
    return text;
}

std::string commandGo(bool& delivered)
{
    delivered = false;
    Snapshot s{takeSnapshot()};
    if (!s.hasTrain)
    {
        return missing("");
    }
    depart(s);
    int departing{s.onTrack >= 0 ? s.onTrack : static_cast<int>(mirror.size())};
    std::string text{sendAway(s)};
    delivered = departing > 0 && CarCount::alive == 0;
    return (departing > 0 ? "The train departs with " + plural(departing, "car", "cars") + ". " : "The engine leaves alone. ") + text;
}

std::string commandReset()
{
    Snapshot s{takeSnapshot()};
    if (!s.hasTrain)
    {
        return missing("");
    }
    return sendAway(s);
}

bool orderDone(const Snapshot& s)
{
    if (!s.canSee)
    {
        return false;
    }
    const std::vector<std::string>& c{s.cargos};
    switch (ordersDone)
    {
    case 0:
        return c == std::vector<std::string>{"coal", "grain", "mail"};
    case 1:
        return c == std::vector<std::string>{"post", "coal", "grain", "mail"};
    case 2:
        return c == std::vector<std::string>{"grain", "mail"} && lostCars(s) <= lostIgnored;
    case 3:
        return c == std::vector<std::string>{"coal", "oil"} && lostCars(s) <= lostIgnored;
    }
    return false;
}

int main()
{
    enableAnsi();
    std::signal(SIGSEGV, crashed);
    std::signal(SIGABRT, crashed);
    buildTrain();
    std::string caption{"The yard is open. Type help for the list of commands."};
    while (true)
    {
        drawScreen(takeSnapshot(), 0, -1, caption);
        std::cout << "  Command: ";
        std::string line{};
        if (!std::getline(std::cin, line))
        {
            break;
        }
        std::vector<std::string> words{split(line)};
        bool delivered{false};
        bool ranOrder{true};
        if (words.empty())
        {
            caption = "Type help for the list of commands.";
            continue;
        }
        if (words.at(0) == "quit")
        {
            break;
        }
        if (words.at(0) == "help")
        {
            caption = HELP_TEXT;
            continue;
        }
        if ((words.at(0) == "back" || words.at(0) == "front" || words.at(0) == "has" || words.at(0) == "scrap") && words.size() == 2 && !validCargo(words.at(1)))
        {
            caption = "A cargo is a word of 1 to 6 lowercase letters, for example coal.";
            continue;
        }
        if (words.at(0) == "back" && words.size() == 2)
        {
            caption = commandBack(words.at(1));
        }
        else if (words.at(0) == "front" && words.size() == 2)
        {
            caption = commandFront(words.at(1));
        }
        else if (words.at(0) == "unload" && words.size() == 1)
        {
            caption = commandUnload();
        }
        else if (words.at(0) == "has" && words.size() == 2)
        {
            caption = commandHas(words.at(1));
        }
        else if (words.at(0) == "scrap" && words.size() == 2)
        {
            caption = commandScrap(words.at(1));
        }
        else if (words.at(0) == "go" && words.size() == 1)
        {
            caption = commandGo(delivered);
            ranOrder = false;
        }
        else if (words.at(0) == "reset" && words.size() == 1)
        {
            caption = commandReset();
            ranOrder = false;
        }
        else
        {
            caption = "That is not a command. Type help for the list of commands.";
            continue;
        }
        bool done{false};
        if (ordersDone < static_cast<int>(ORDERS.size()))
        {
            if (ordersDone == 4)
            {
                done = delivered;
            }
            else if (ranOrder)
            {
                Snapshot s{takeSnapshot()};
                done = orderDone(s);
                if (done)
                {
                    lostIgnored = lostCars(s);
                }
            }
        }
        if (done)
        {
            ++ordersDone;
            caption += ordersDone == static_cast<int>(ORDERS.size()) ? "\nOrder 5 delivered. That was the last order!" : "\nOrder " + std::to_string(ordersDone) + " delivered!";
        }
    }
    std::cout << "\n  The yard closes for the night. Goodbye!\n";
    return 0;
}
