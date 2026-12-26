#ifndef VECTOR_H
#define VECTOR_H

#include <stdexcept>

using namespace std;

template <typename T>
class Vector {
private:
    T* data;
    int currentSize;
    int capacity;

    void expand() {
        int newCapacity = (capacity == 0) ? 1 : capacity * 2;
        T* newData = new T[newCapacity];

        try {
            for (int i = 0; i < currentSize; ++i) {
                newData[i] = data[i];
            }
        } catch (...) {
            delete[] newData;
            throw;
        }

        delete[] data;
        data = newData;
        capacity = newCapacity;
    }

public:
    Vector() : data(nullptr), currentSize(0), capacity(0) {}

    ~Vector() {
        delete[] data;
    }

    Vector(const Vector& other)
        : data(other.capacity > 0 ? new T[other.capacity] : nullptr),
          currentSize(other.currentSize),
          capacity(other.capacity) {
        try {
            for (int i = 0; i < currentSize; ++i) {
                data[i] = other.data[i];
            }
        } catch (...) {
            delete[] data;
            throw;
        }
    }

    Vector& operator=(const Vector& other) {
        if (this != &other) {
            T* newData = other.capacity > 0 ? new T[other.capacity] : nullptr;

            try {
                for (int i = 0; i < other.currentSize; ++i) {
                    newData[i] = other.data[i];
                }
            } catch (...) {
                delete[] newData;
                throw;
            }

            delete[] data;
            data = newData;
            currentSize = other.currentSize;
            capacity = other.capacity;
        }
        return *this;
    }

    void push_back(const T& value) {
        T temp = value;

        if (currentSize == capacity) {
            expand();
        }

        data[currentSize++] = temp;
    }

    void pop_back() {
        if (currentSize > 0) {
            --currentSize;
        }
    }

    void clear() {
        currentSize = 0;
    }

    int size() const {
        return currentSize;
    }

    bool empty() const {
        return currentSize == 0;
    }

    T& operator[](int index) {
        if (index < 0 || index >= currentSize) {
            throw out_of_range("Vector index out of range");
        }
        return data[index];
    }

    const T& operator[](int index) const {
        if (index < 0 || index >= currentSize) {
            throw out_of_range("Vector index out of range");
        }
        return data[index];
    }

    T& back() {
        if (empty()) {
            throw out_of_range("Vector is empty");
        }
        return data[currentSize - 1];
    }

    const T& back() const {
        if (empty()) {
            throw out_of_range("Vector is empty");
        }
        return data[currentSize - 1];
    }

    void reserve(int newCapacity) {
        if (newCapacity < 0) {
            throw invalid_argument("Vector capacity cannot be negative");
        }

        if (newCapacity <= capacity) {
            return;
        }

        T* newData = new T[newCapacity];

        try {
            for (int i = 0; i < currentSize; ++i) {
                newData[i] = data[i];
            }
        } catch (...) {
            delete[] newData;
            throw;
        }

        delete[] data;
        data = newData;
        capacity = newCapacity;
    }

    void resize(int newSize) {
        if (newSize < 0) {
            throw invalid_argument("Vector size cannot be negative");
        }

        if (newSize > capacity) {
            reserve(newSize);
        }

        if (newSize > currentSize) {
            for (int i = currentSize; i < newSize; ++i) {
                data[i] = T{};
            }
        }

        currentSize = newSize;
    }

    T* begin() {
        return data;
    }

    T* end() {
        return data == nullptr ? nullptr : data + currentSize;
    }

    const T* begin() const {
        return data;
    }

    const T* end() const {
        return data == nullptr ? nullptr : data + currentSize;
    }
};

#endif
