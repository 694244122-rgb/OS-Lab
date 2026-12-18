#include <iostream>
#include <thread>
#include <queue>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <chrono>
using namespace std;

queue<function<void()>> tasks; // task queue
mutex mtx;                      // mutex for queue
condition_variable cv;          // condition variable
atomic<bool> done(false);       // flag to stop threads

// Worker thread function
void worker(int id) {
    while (!done) {
        function<void()> task;
        {
            unique_lock<mutex> lockObj(mtx);
            cv.wait(lockObj, [] { return !tasks.empty() || done; }); // wait for task
            if (done && tasks.empty()) {
                break;
            }
            task = tasks.front();
            tasks.pop();
        }
        cout << "Worker " << id << " executing task\n";
        task();
    }
}

int main() {
    const int THREADS = 3;
    vector<thread> pool;

    // create worker threads
    for (int i = 0; i < THREADS; i++) {
        pool.emplace_back(worker, i + 1);
    }

    // add tasks to the queue
    for (int i = 1; i <= 6; i++) {
        lock_guard<mutex> lockObj(mtx);
        tasks.push([i] { cout << "Task " << i << " done\n"; });
        cv.notify_one(); // wake a worker
    }

    this_thread::sleep_for(chrono::seconds(1));
    done = true; // signal threads to exit
    cv.notify_all(); // wake all workers

    for (auto& t : pool) {
        t.join();
    }
    return 0;
}
