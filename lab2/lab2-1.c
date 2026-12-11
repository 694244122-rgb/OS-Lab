/*
 * ProcessInfo.c
 *
 * Lists every process visible in /proc and prints its details as a table.
 *
 * Columns:
 *   PID      process id
 *   PPID     parent process id
 *   USER     owner of the process
 *   STATE    scheduling state (R, S, D, Z, T, ...)
 *   THREADS  number of threads
 *   RSS      resident set size (physical memory) in KB
 *   TIME+    cumulative CPU time (user + system)
 *   NAME     process name
 *
 * Build: gcc -Wall -Wextra -O2 -o ProcessInfo ProcessInfo.c
 * Run:   ./ProcessInfo
 */

#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define LINE_SIZE 1024

typedef struct
{
    int pid;
    int ppid;
    int threads;
    unsigned long long rssKb;
    unsigned long long cpuTicks;
    char name[256];
    char state;
    uid_t uid;
    int uidValid;
} ProcessInfo;

/* Read one "Key: value" entry from /proc/<pid>/status into out. */
static int readStatusValue(const char* path, const char* key, char* out, size_t outSize)
{
    FILE* file = fopen(path, "r");
    if (file == NULL)
    {
        return 0;
    }

    char line[LINE_SIZE];
    int found = 0;
    const size_t keyLength = strlen(key);

    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (strncmp(line, key, keyLength) == 0 && line[keyLength] == ':')
        {
            char* value = line + keyLength + 1;
            while (*value == ' ' || *value == '\t')
            {
                ++value;
            }

            size_t length = strlen(value);
            while (length > 0 && isspace((unsigned char)value[length - 1]))
            {
                value[--length] = '\0';
            }

            snprintf(out, outSize, "%s", value);
            found = 1;
            break;
        }
    }

    fclose(file);
    return found;
}

static char processStateName(char state)
{
    switch (state)
    {
    case 'R':
        return 'R'; /* Running or runnable */
    case 'S':
        return 'S'; /* Interruptible sleep */
    case 'D':
        return 'D'; /* Uninterruptible disk sleep */
    case 'Z':
        return 'Z'; /* Zombie */
    case 'T':
        return 'T'; /* Stopped */
    case 't':
        return 't'; /* Tracing stop */
    case 'I':
        return 'I'; /* Idle kernel thread */
    case 'X':
        return 'X'; /* Dead */
    default:
        return state;
    }
}

/* Extract cumulative CPU time (utime + stime) and PPID from /proc/<pid>/stat.
 * The second field is "(comm)" and may contain spaces or parentheses, so
 * parsing starts after its final ')'. */
static void readStatFile(const char* path, ProcessInfo* process)
{
    FILE* file = fopen(path, "r");
    if (file == NULL)
    {
        return;
    }

    char line[LINE_SIZE];
    if (fgets(line, sizeof(line), file) != NULL)
    {
        char* closeParen = strrchr(line, ')');
        if (closeParen != NULL)
        {
            /* Fields after comm: state ppid pgrp session tty_nr tpgid flags
             * minflt cminflt majflt cmajflt utime stime ... */
            char* cursor = closeParen + 1;
            char* token = strtok(cursor, " ");
            int field = 3; /* field index of the first token after comm */

            while (token != NULL)
            {
                if (field == 3)
                {
                    process->state = token[0];
                }
                else if (field == 4)
                {
                    process->ppid = atoi(token);
                }
                else if (field == 14)
                {
                    process->cpuTicks += strtoull(token, NULL, 10);
                }
                else if (field == 15)
                {
                    process->cpuTicks += strtoull(token, NULL, 10);
                    break;
                }

                token = strtok(NULL, " ");
                ++field;
            }
        }
    }

    fclose(file);
}

static int readProcess(int pid, ProcessInfo* process)
{
    memset(process, 0, sizeof(*process));
    process->pid = pid;
    process->ppid = -1;
    process->state = '?';
    process->uidValid = 0;

    char path[64];
    char value[256];

    snprintf(path, sizeof(path), "/proc/%d/status", pid);

    if (!readStatusValue(path, "Name", process->name, sizeof(process->name)))
    {
        return 0; /* Process disappeared while scanning. */
    }

    if (readStatusValue(path, "State", value, sizeof(value)) && value[0] != '\0')
    {
        process->state = processStateName(value[0]);
    }

    if (readStatusValue(path, "PPid", value, sizeof(value)))
    {
        process->ppid = atoi(value);
    }

    if (readStatusValue(path, "Threads", value, sizeof(value)))
    {
        process->threads = atoi(value);
    }

    if (readStatusValue(path, "VmRSS", value, sizeof(value)))
    {
        process->rssKb = strtoull(value, NULL, 10);
    }

    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    readStatFile(path, process);

    snprintf(path, sizeof(path), "/proc/%d", pid);
    struct stat info;
    if (stat(path, &info) == 0)
    {
        process->uid = info.st_uid;
        process->uidValid = 1;
    }

    return 1;
}

static const char* userName(uid_t uid)
{
    static char buffer[32];
    struct passwd* entry = getpwuid(uid);
    if (entry != NULL)
    {
        return entry->pw_name;
    }

    snprintf(buffer, sizeof(buffer), "%u", (unsigned)uid);
    return buffer;
}

static void formatCpuTime(unsigned long long ticks, char* out, size_t outSize)
{
    const long ticksPerSecond = sysconf(_SC_CLK_TCK);
    const unsigned long long totalSeconds =
        (ticksPerSecond > 0) ? ticks / (unsigned long long)ticksPerSecond : 0;
    const unsigned long long hours = totalSeconds / 3600;
    const unsigned long long minutes = (totalSeconds % 3600) / 60;
    const unsigned long long seconds = totalSeconds % 60;

    snprintf(out, outSize, "%llu:%02llu:%02llu", hours, minutes, seconds);
}

static int isNumericName(const char* name)
{
    if (*name == '\0')
    {
        return 0;
    }

    for (const char* cursor = name; *cursor != '\0'; ++cursor)
    {
        if (!isdigit((unsigned char)*cursor))
        {
            return 0;
        }
    }

    return 1;
}

static int compareByPid(const void* left, const void* right)
{
    const int a = *(const int*)left;
    const int b = *(const int*)right;
    return (a > b) - (a < b);
}

int main(void)
{
    DIR* directory = opendir("/proc");
    if (directory == NULL)
    {
        fprintf(stderr, "Cannot open /proc: %s\n", strerror(errno));
        return 1;
    }

    int* processIds = NULL;
    size_t count = 0;
    size_t capacity = 0;

    const struct dirent* entry;
    while ((entry = readdir(directory)) != NULL)
    {
        if (!isNumericName(entry->d_name))
        {
            continue;
        }

        if (count == capacity)
        {
            const size_t newCapacity = (capacity == 0) ? 64 : capacity * 2;
            int* resized = realloc(processIds, newCapacity * sizeof(*resized));
            if (resized == NULL)
            {
                fprintf(stderr, "Out of memory\n");
                free(processIds);
                closedir(directory);
                return 1;
            }

            processIds = resized;
            capacity = newCapacity;
        }

        processIds[count++] = atoi(entry->d_name);
    }

    closedir(directory);
    qsort(processIds, count, sizeof(*processIds), compareByPid);

    printf("%-7s %-7s %-12s %-6s %-8s %10s %10s  %s\n",
           "PID", "PPID", "USER", "STATE", "THREADS", "RSS(KB)", "TIME+", "NAME");

    size_t shown = 0;
    for (size_t index = 0; index < count; ++index)
    {
        ProcessInfo process;
        if (!readProcess(processIds[index], &process))
        {
            continue;
        }

        char cpuTime[32];
        formatCpuTime(process.cpuTicks, cpuTime, sizeof(cpuTime));

        const char* user = process.uidValid ? userName(process.uid) : "?";

        printf("%-7d %-7d %-12.12s %-6c %-8d %10llu %10s  %s\n",
               process.pid,
               process.ppid,
               user,
               process.state,
               process.threads,
               process.rssKb,
               cpuTime,
               process.name);

        ++shown;
    }

    printf("\nTotal processes: %zu\n", shown);
    printf("States: R=running  S=sleeping  D=disk sleep  Z=zombie  "
           "T=stopped  t=tracing  I=idle  X=dead\n");

    free(processIds);
    return 0;
}
