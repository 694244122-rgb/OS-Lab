#include <iostream>
#include <thread>
#include <mutex>
#include <chrono>
using namespace std;

int balance = 100; // shared bank account
mutex mtx;         // mutex to protect shared resource

// Function to deposit money
void deposit(int amount) {
    for (int i = 0; i < 5; i++) {
        mtx.lock(); // lock before accessing balance
        balance += amount; // critical section
        cout << "Deposited " << amount << " | Balance = " << balance << "\n";
        mtx.unlock(); // unlock after modification
        this_thread::sleep_for(chrono::milliseconds(100)); // simulate work
    }
}

// Function to withdraw money
void withdraw(int amount) {
    for (int i = 0; i < 5; i++) {
        mtx.lock(); // lock to prevent race condition
        if (balance >= amount) {
            balance -= amount; // safe modification
            cout << "Withdrew " << amount << " | Balance = " << balance << "\n";
        } else {
            cout << "Withdrawal failed: insufficient funds!\n";
        }
        mtx.unlock(); // release lock
        this_thread::sleep_for(chrono::milliseconds(120)); // simulate work
    }
}

int main() {
    thread t1(deposit, 50); // deposit thread
    thread t2(withdraw, 30); // withdraw thread

    t1.join(); // wait for deposit thread
    t2.join(); // wait for withdraw thread

    cout << "Final balance = " << balance << "\n"; // check final result
    return 0;
}
