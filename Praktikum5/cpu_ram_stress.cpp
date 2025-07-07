#include <iostream>
#include <cmath>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>

using namespace std;

atomic<bool> running(true);

void burn() {
    volatile double x = 1.0;
    while (running) {
        x +=sin(x);
    }
}

int main() {
    cout << "Stress test started! (CPU + RAM)" << endl;

    size_t size = 1024 * 1024 * 1024; // 1 Go
    char* buffer = new char[size];
    for (size_t i = 0; i < size; ++i) {
        buffer[i] = i % 256;
    }
    cout << "Allocated 1 GB of RAM." << endl;

    int num_threads=4;

    vector<thread> threads;
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(burn);
    }

    this_thread::sleep_for(chrono::seconds(30));

    running = false;

    for (auto& t : threads) {
        t.join();
    }

    delete[] buffer;

    cout << "Stress test finished after 30 seconds." << endl;
    return 0;
}

