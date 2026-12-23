#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <stdexcept>
#include <climits>
#include <utility>
#include <string>

template <class T> class GymList {
  private:
    T *data;
    int capacity;
    int current_size;

    // Cấp phát riêng để hai danh sách không dùng chung con trỏ.
    static T *copyArray(const T *source, int count, int capacity) {
        T *temp = new T[capacity];
        try {
            for (int i = 0; i < count; i++)
                temp[i] = source[i];
        } catch (...) {
            delete[] temp;
            throw;
        }
        return temp;
    }

    // Khi hết chỗ, tạo mảng gấp đôi rồi chép các phần tử cũ sang.
    void resize() {
        if (capacity > INT_MAX / 2)
            throw std::length_error("GymList");
        T *temp = copyArray(data, current_size, capacity * 2);
        delete[] data;
        data = temp;
        capacity *= 2;
    }

  public:
    GymList() : data(new T[10]), capacity(10), current_size(0) {}

    GymList(const GymList &other) {
        capacity = other.capacity;
        current_size = other.current_size;
        data = copyArray(other.data, current_size, capacity);
    }

    // Đổi hai danh sách bằng cách đổi con trỏ, sức chứa và số phần tử.
    void swap(GymList &other) noexcept {
        std::swap(data, other.data);
        std::swap(capacity, other.capacity);
        std::swap(current_size, other.current_size);
    }
    // Tham số truyền theo giá trị nên other là bản sao độc lập.
    GymList &operator=(GymList other) {
        swap(other);
        return *this;
    }
    ~GymList() { delete[] data; }

    void push_back(T element) {
        if (current_size == capacity)
            resize();
        data[current_size] = element;
        ++current_size;
    }

    // Thuật toán dịch phải các phần tử khi chèn (Element Shifting Right)
    void insert(int index, T element) {
        if (index < 0 || index > current_size)
            return;
        if (current_size == capacity)
            resize();
        for (int i = current_size; i > index; i--) {
            data[i] = data[i - 1];
        }
        data[index] = element;
        current_size++;
    }

    // Thuật toán dịch trái các phần tử khi xóa (Element Shifting Left)
    void erase(int index) {
        if (index < 0 || index >= current_size)
            return;
        for (int i = index; i < current_size - 1; i++) {
            data[i] = data[i + 1];
        }
        current_size--;
    }

    int size() const { return current_size; }
    bool empty() const { return current_size == 0; }
    void clear() { current_size = 0; }

    T &operator[](int index) {
        if (index < 0 || index >= current_size)
            throw std::out_of_range("Index error");
        return data[index];
    }

    const T &operator[](int index) const {
        if (index < 0 || index >= current_size)
            throw std::out_of_range("Index error");
        return data[index];
    }

    T *begin() { return data; }
    T *end() { return data + current_size; }
    const T *begin() const { return data; }
    const T *end() const { return data + current_size; }
};
#endif
