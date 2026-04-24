#include <iostream>
#include <thread>
#include <mutex>
#include <string>
#include <vector>
#include <chrono>

class Data
{
private:
    std::string name;
    int value;
    double price;
    mutable std::mutex mtx;

public:
    Data() : name("Default"), value(0), price(0.0) {}

    Data(const std::string& n, int v, double p)
        : name(n), value(v), price(p) {
    }

    std::string getName() const
    {
        std::lock_guard<std::mutex> lock(mtx);
        return name;
    }

    int getValue() const
    {
        std::lock_guard<std::mutex> lock(mtx);
        return value;
    }

    double getPrice() const
    {
        std::lock_guard<std::mutex> lock(mtx);
        return price;
    }

    void setName(const std::string& n)
    {
        std::lock_guard<std::mutex> lock(mtx);
        name = n;
    }

    void setValue(int v)
    {
        std::lock_guard<std::mutex> lock(mtx);
        value = v;
    }

    void setPrice(double p)
    {
        std::lock_guard<std::mutex> lock(mtx);
        price = p;
    }

    friend void swap_lock(Data& a, Data& b);
    friend void swap_scoped_lock(Data& a, Data& b);
    friend void swap_unique_lock(Data& a, Data& b);

    void print(const std::string& prefix = "") const
    {
        std::lock_guard<std::mutex> lock(mtx);
        std::cout << prefix << "Data{name: " << name
            << ", value: " << value
            << ", price: " << price << "}" << std::endl;
    }
};

// Variant 1: std::lock + std::lock_guard
void swap_lock(Data& a, Data& b)
{
    std::lock(a.mtx, b.mtx);
    std::lock_guard<std::mutex> lock_a(a.mtx, std::adopt_lock);
    std::lock_guard<std::mutex> lock_b(b.mtx, std::adopt_lock);

    std::swap(a.name, b.name);
    std::swap(a.value, b.value);
    std::swap(a.price, b.price);
}

// Variant 2: scoped_lock equivalent
void swap_scoped_lock(Data& a, Data& b)
{
    std::lock(a.mtx, b.mtx);
    std::lock_guard<std::mutex> lock_a(a.mtx, std::adopt_lock);
    std::lock_guard<std::mutex> lock_b(b.mtx, std::adopt_lock);

    std::swap(a.name, b.name);
    std::swap(a.value, b.value);
    std::swap(a.price, b.price);
}

// Variant 3: std::unique_lock
void swap_unique_lock(Data& a, Data& b)
{
    std::unique_lock<std::mutex> lock_a(a.mtx, std::defer_lock);
    std::unique_lock<std::mutex> lock_b(b.mtx, std::defer_lock);
    std::lock(lock_a, lock_b);

    std::swap(a.name, b.name);
    std::swap(a.value, b.value);
    std::swap(a.price, b.price);
}

int main()
{
    Data obj1("Alpha", 100, 25.50);
    Data obj2("Beta", 200, 50.75);

    std::cout << "Initial state:" << std::endl;
    obj1.print("  obj1: ");
    obj2.print("  obj2: ");

    swap_lock(obj1, obj2);
    obj1.print("  After swap_lock: obj1: ");
    obj2.print("  After swap_lock: obj2: ");

    swap_scoped_lock(obj1, obj2);
    obj1.print("  After swap_scoped_lock: obj1: ");
    obj2.print("  After swap_scoped_lock: obj2: ");

    swap_unique_lock(obj1, obj2);
    obj1.print("  After swap_unique_lock: obj1: ");
    obj2.print("  After swap_unique_lock: obj2: ");

    return 0;
}