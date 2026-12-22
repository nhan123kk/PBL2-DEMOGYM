#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <stdexcept>
#include <fstream>
#include <string>

template <class T>
class GymList {
private:
    T* data;
    int capacity;
    int current_size;

    // Thuật toán nới rộng mảng động gấp đôi (Dynamic Array Doubling)
    void resize() {
        capacity *= 2;
        T* temp = new T[capacity];
        for (int i = 0; i < current_size; i++) {
            temp[i] = data[i];
        }
        delete[] data;
        data = temp;
    }

public:
    GymList() : capacity(10), current_size(0) {
        data = new T[capacity];
    }

    GymList(const GymList& other) : capacity(other.capacity), current_size(other.current_size) {
        data = new T[capacity];
        for (int i = 0; i < current_size; i++) {
            data[i] = other.data[i];
        }
    }

    GymList& operator=(const GymList& other) {
        if (this != &other) {
            delete[] data;
            capacity = other.capacity;
            current_size = other.current_size;
            data = new T[capacity];
            for (int i = 0; i < current_size; i++) {
                data[i] = other.data[i];
            }
        }
        return *this;
    }

    ~GymList() {
        delete[] data;
    }

    void push_back(T element) {
        if (current_size == capacity) resize();
        data[current_size++] = element;
    }

    // Thuật toán dịch phải các phần tử khi chèn (Element Shifting Right)
    void insert(int index, T element) {
        if (index < 0 || index > current_size) return;
        if (current_size == capacity) resize();
        for (int i = current_size; i > index; i--) {
            data[i] = data[i - 1];
        }
        data[index] = element;
        current_size++;
    }

    // Thuật toán dịch trái các phần tử khi xóa (Element Shifting Left)
    void erase(int index) {
        if (index < 0 || index >= current_size) return;
        for (int i = index; i < current_size - 1; i++) {
            data[i] = data[i + 1];
        }
        current_size--;
    }

    void erase(T* it) { erase(it - data); }
    int size() const { return current_size; }
    bool empty() const { return current_size == 0; }
    void clear() { current_size = 0; }

    T& operator[](int index) {
        if (index < 0 || index >= current_size) throw std::out_of_range("Index error");
        return data[index];
    }

    const T& operator[](int index) const {
        if (index < 0 || index >= current_size) throw std::out_of_range("Index error");
        return data[index];
    }

    T* begin() { return data; }
    T* end() { return data + current_size; }
    const T* begin() const { return data; }
    const T* end() const { return data + current_size; }

    void saveToFile(const std::string& filename) const {
        std::ofstream file(filename);
        for (int i = 0; i < current_size; i++) {
            file << data[i].toFileString() << "\n";
        }
    }
};

#endif