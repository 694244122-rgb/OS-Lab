#include <iostream>
#include <thread>
#include <shared_mutex>
#include <chrono>
using namespace std;

shared_mutex rwLock; // allows multiple readers or single writer
int sharedData = 0;  // shared data

// Reader function
void reader(int id) {
    for (int i = 0; i < 3; i++) {
        rwLock.lock_shared(); // shared lock allows multiple readers
        cout << "Reader " << id << " read data = " << sharedData << "\n";
        rwLock.unlock_shared();
        this_thread::sleep_for(chrono::milliseconds(200));
    }
}

// Writer function
void writer(int id) {
    for (int i = 0; i < 3; i++) {
        rwLock.lock(); // exclusive lock for writing
        sharedData += 10;
        cout << "Writer " << id << " updated data = " << sharedData << "\n";
        rwLock.unlock();
        this_thread::sleep_for(chrono::milliseconds(300));
    }
}

int main() {
    thread r1(reader, 1), r2(reader, 2), w1(writer, 1);
    r1.join();
    r2.join();
    w1.join();
    return 0;
}
