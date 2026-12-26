#ifndef PAIR_H
#define PAIR_H

using namespace std;

template <typename T1, typename T2>
class Pair {
public:
    T1 first;
    T2 second;

    Pair() : first(), second() {}

    Pair(const T1& firstValue, const T2& secondValue)
        : first(firstValue), second(secondValue) {}

    bool operator==(const Pair& other) const {
        return first == other.first && second == other.second;
    }

    bool operator!=(const Pair& other) const {
        return !(*this == other);
    }
};

#endif
