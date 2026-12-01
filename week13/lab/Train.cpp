// Train.cpp
#include "Train.hpp"

bool Train::empty() {
    if (n == 0) {
        return true;
    }
    return false;
}

int Train::size() {
    return n;
}

std::vector<std::string> Train::manifest() {
    std::vector<std::string> return_vec {};
    Car* current {front};

    if (empty()) { return return_vec; }

    while (current != nullptr) {
        return_vec.push_back(current->cargo);
        current = current->next;
    }

    return return_vec;
}

void Train::addToBack(std::string cargo_name) {
    Car* car = new Car(cargo_name);
    
    if (empty()) {
        front = car;
        back = car;
    } else {
        back->next = car;
        back = back->next;
    }

    n += 1;
}

void Train::addToFront(std::string cargo_name) {
    Car* car = new Car(cargo_name);

    if (empty()) {
        front = car;
        back = car;
    } else {
        car->next = front;
        front = car;
    }

    n += 1;
}

bool Train::detachFront(std::string &out) {
    if (empty()) {
        return false;
    } else {
        // take the first car off the train
        Car* temp = front;
        front = front->next;
        out = temp->cargo;
        delete temp;

        n -= 1;

        return true;
    }
}

bool Train::has(std::string cargo) {
    Car* current {front};

    while (current != nullptr) {
        if (current->cargo == cargo) {
            return true;
        }
        current = current->next;
    }
    return false;
}

int Train::removeAll(std::string cargo) {
    int cars_carrying {0};

    while (front != nullptr && front->cargo == cargo) {
        std::string _ {};
        detachFront(_);
        cars_carrying += 1;
    }

    if (front == nullptr) {
        back = nullptr;
    } else {
        Car* p {front};
        while (p->next != nullptr) {
            if(p->next->cargo == cargo) {
                Car* temp = p->next;
                p->next = p->next->next;
                if (temp == back) {
                    back = p;
                }
                delete temp;
                cars_carrying += 1;
                n -= 1;
            } else {
                p = p->next;
            }
        }
    }
    
    return cars_carrying;
}

Train::~Train() {
    Car* current {front};

    while (current != nullptr) {
        Car* temp = current;
        current = current->next;
        delete temp;
    }
}