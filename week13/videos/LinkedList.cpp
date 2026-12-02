#include "LinkedList.hpp"

LinkedList::LinkedList(const LinkedList &other) : head(nullptr), n(0) // Copy constructor
{
    if (!other.head)
        return;

    head = new Node{other.head->value, nullptr};
    Node *currThis{head};
    Node *currOther{other.head->next};

    while (currOther)
    {
        currThis->next = new Node{currOther->value, nullptr};
        currThis = currThis->next;
        currOther = currOther->next;
    }

    n = other.n;
}

LinkedList &LinkedList::operator=(const LinkedList &other) // Copy assignment
{
    clear(); // free existing nodes

    if (!other.head)
        return *this;

    head = new Node{other.head->value, nullptr};
    Node *currThis{head};
    Node *currOther{other.head->next};

    while (currOther)
    {
        currThis->next = new Node{currOther->value, nullptr};
        currThis = currThis->next;
        currOther = currOther->next;
    }

    n = other.n;

    return *this;
}
