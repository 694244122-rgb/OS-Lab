#include <cerrno>
#include <cstring>
#include <ctime>
#include <iostream>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace std;

// Sleep for the given number of milliseconds (POSIX nanosleep).
// EINTR is retried so the delay is not cut short by a signal.
void sleepMilliseconds(long milliseconds) {
    struct timespec request;
    request.tv_sec = milliseconds / 1000;
    request.tv_nsec = (milliseconds % 1000) * 1000000L;

    while (nanosleep(&request, &request) == -1 && errno == EINTR) {
        // Interrupted by a signal; nanosleep already updated "request".
    }
}

// Simulating child process behavior
void childProcess() {
    cout << "\n=== CHILD PROCESS ===" << endl;
    cout << "Child PID: " << getpid() << endl;
    cout << "Child PPID: " << getppid() << endl;
    cout << "Child is executing..." << endl;

    // Simulate some work
    for (int i = 1; i <= 3; i++) {
        cout << "Child: Working... " << i << "/3" << endl;
        sleepMilliseconds(500);
    }

    cout << "Child: Completed execution" << endl;
    cout << "Child: Exiting with status 0" << endl;
}

// Simulating parent process behavior
void parentProcess(pid_t childPid) {
    cout << "\n=== PARENT PROCESS ===" << endl;
    cout << "Parent PID: " << getpid() << endl;
    cout << "Created child with PID: " << childPid << endl;

    // Demonstrate parent can continue executing
    cout << "\nParent: Continuing execution while child runs..." << endl;
    for (int i = 1; i <= 3; i++) {
        cout << "Parent: Doing work... " << i << "/3" << endl;
        sleepMilliseconds(700);
    }

    // Wait for child process to complete (like WaitForSingleObject in Windows)
    cout << "\nParent: Waiting for child process to finish..." << endl;
    int status = 0;
    if (waitpid(childPid, &status, 0) == -1) {
        cerr << "waitpid failed: " << strerror(errno) << endl;
        return;
    }

    // Get child's exit status
    if (WIFEXITED(status)) {
        cout << "Parent: Child exited with status " << WEXITSTATUS(status) << endl;
    } else if (WIFSIGNALED(status)) {
        cout << "Parent: Child was terminated by signal " << WTERMSIG(status) << endl;
    } else {
        cout << "Parent: Child ended for an unknown reason" << endl;
    }

    cout << "Parent: All done!" << endl;
}

int main() {
    // PARENT PROCESS CODE
    cout << "====================================" << endl;
    cout << "OS PROCESS CREATION DEMONSTRATION" << endl;
    cout << "====================================" << endl;
    cout << "\nConcepts Demonstrated:" << endl;
    cout << "1. Process Creation (fork())" << endl;
    cout << "2. Parent-Child Relationship" << endl;
    cout << "3. Concurrent Execution" << endl;
    cout << "4. Process Synchronization (waitpid)" << endl;
    cout << "5. Exit Status Communication" << endl;
    cout << "====================================" << endl;

    cout << "\nParent: About to create child process..." << endl;
    cout << "Parent PID: " << getpid() << endl;
    cout.flush();  // Flush before fork so the child does not duplicate buffered output.

    // CREATE NEW PROCESS (analogous to CreateProcess on Windows)
    pid_t pid = fork();
    if (pid < 0) {
        cerr << "fork failed: " << strerror(errno) << endl;
        return 1;
    }

    if (pid == 0) {
        // CHILD PROCESS CODE: running in the new process
        childProcess();
        return 0;  // Child exits here, leaving the parent to waitpid().
    }

    // PARENT PROCESS CODE: pid is the child's process id
    cout << "Parent: Child process created successfully!" << endl;
    parentProcess(pid);

    cout << "\n====================================" << endl;
    cout << "DEMONSTRATION COMPLETE" << endl;
    cout << "====================================" << endl;

    return 0;
}
