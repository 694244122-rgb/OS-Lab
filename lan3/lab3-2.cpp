#include <iostream>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <chrono>
using namespace std;

queue<int> buffer;                 // shared buffer
const unsigned int MAX_SIZE = 5;   // max buffer size
mutex mtx;                         // mutex to protect buffer
condition_variable cv;             // condition variable for sync

// Producer function
void producer() {
    for (int i = 1; i <= 10; i++) {
        unique_lock<mutex> lockObj(mtx); // lock buffer
        cv.wait(lockObj, [] { return buffer.size() < MAX_SIZE; }); // wait if buffer full

        buffer.push(i); // produce item
        cout << "Produced: " << i << "\n";

        cv.notify_all(); // notify consumers
        lockObj.unlock();
        this_thread::sleep_for(chrono::milliseconds(100)); // simulate production time
    }
}

// Consumer function
void consumer() {
    for (int i = 1; i <= 10; i++) {
        unique_lock<mutex> lockObj(mtx); // lock buffer
        cv.wait(lockObj, [] { return !buffer.empty(); }); // wait if buffer empty

        int item = buffer.front(); // consume item
        buffer.pop();
        cout << "Consumed: " << item << "\n";

        cv.notify_all(); // notify producer
        lockObj.unlock();
        this_thread::sleep_for(chrono::milliseconds(150)); // simulate consumption time
    }
}

int main() {
    thread t1(producer); // producer thread
    thread t2(consumer); // consumer thread

    t1.join(); // wait for producer to finish
    t2.join(); // wait for consumer to finish
    return 0;
}
