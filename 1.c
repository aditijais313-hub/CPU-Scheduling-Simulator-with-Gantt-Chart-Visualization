#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PROCESSES 10

typedef struct {
    int pid;
    int arrival;
    int burst;
    int remaining;
    int waiting;
    int turnaround;
    int completion;
} Process;

typedef struct {
    int pid;
    int start;
    int end;
} GanttSlot;

GanttSlot gantt[500];
int ganttSize = 0;

void printLine(int len) {
    for (int i = 0; i < len; i++) printf("-");
    printf("\n");
}

void printTable(Process p[], int n) {
    printf("\n");
    printLine(65);
    printf("| %-5s | %-10s | %-10s | %-12s | %-12s |\n",
           "PID", "Arrival", "Burst", "Waiting", "Turnaround");
    printLine(65);
    for (int i = 0; i < n; i++) {
        printf("| P%-4d | %-10d | %-10d | %-12d | %-12d |\n",
               p[i].pid, p[i].arrival, p[i].burst,
               p[i].waiting, p[i].turnaround);
    }
    printLine(65);
}

void printAverages(Process p[], int n) {
    float totalWT = 0, totalTAT = 0;
    for (int i = 0; i < n; i++) {
        totalWT  += p[i].waiting;
        totalTAT += p[i].turnaround;
    }
    printf("\n  Average Waiting Time    : %.2f\n", totalWT  / n);
    printf("  Average Turnaround Time : %.2f\n\n", totalTAT / n);
}

void printGanttChart() {
    printf("\n  Gantt Chart:\n\n  ");

    for (int i = 0; i < ganttSize; i++) {
        int width = gantt[i].end - gantt[i].start;
        printf("+");
        for (int j = 0; j < width * 2 + 1; j++) printf("-");
    }
    printf("+\n  ");

    for (int i = 0; i < ganttSize; i++) {
        int width = gantt[i].end - gantt[i].start;
        if (gantt[i].pid == -1)
            printf("| IDLE");
        else
            printf("|  P%d ", gantt[i].pid);
        for (int j = 1; j < width; j++) printf("   ");
    }
    printf("|\n  ");

    for (int i = 0; i < ganttSize; i++) {
        int width = gantt[i].end - gantt[i].start;
        printf("+");
        for (int j = 0; j < width * 2 + 1; j++) printf("-");
    }
    printf("+\n  ");

    printf("%-2d", gantt[0].start);
    for (int i = 0; i < ganttSize; i++) {
        int width = gantt[i].end - gantt[i].start;
        for (int j = 0; j < width * 2; j++) printf(" ");
        printf("%-2d", gantt[i].end);
    }
    printf("\n");
}

void fcfs(Process p[], int n) {
    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - i - 1; j++)
            if (p[j].arrival > p[j+1].arrival) {
                Process tmp = p[j]; p[j] = p[j+1]; p[j+1] = tmp;
            }

    ganttSize = 0;
    int currentTime = 0;

    for (int i = 0; i < n; i++) {
        if (currentTime < p[i].arrival) {
            gantt[ganttSize++] = (GanttSlot){-1, currentTime, p[i].arrival};
            currentTime = p[i].arrival;
        }

        gantt[ganttSize++] = (GanttSlot){p[i].pid, currentTime,
                                          currentTime + p[i].burst};

        p[i].completion  = currentTime + p[i].burst;
        p[i].turnaround  = p[i].completion - p[i].arrival;
        p[i].waiting     = p[i].turnaround - p[i].burst;

        currentTime += p[i].burst;
    }

    printf("\n========================================");
    printf("\n  FCFS – First Come First Serve Results");
    printf("\n========================================");
    printTable(p, n);
    printAverages(p, n);
    printGanttChart();
}

void sjf(Process p[], int n) {
    int completed = 0, currentTime = 0;
    int done[MAX_PROCESSES] = {0};

    ganttSize = 0;

    while (completed < n) {
        int shortest = -1;
        for (int i = 0; i < n; i++) {
            if (!done[i] && p[i].arrival <= currentTime) {
                if (shortest == -1 || p[i].burst < p[shortest].burst)
                    shortest = i;
            }
        }

        if (shortest == -1) {
            int nextArrival = 999999;
            for (int i = 0; i < n; i++)
                if (!done[i] && p[i].arrival < nextArrival)
                    nextArrival = p[i].arrival;
            gantt[ganttSize++] = (GanttSlot){-1, currentTime, nextArrival};
            currentTime = nextArrival;
            continue;
        }

        int i = shortest;

        gantt[ganttSize++] = (GanttSlot){p[i].pid, currentTime,
                                          currentTime + p[i].burst};

        p[i].completion = currentTime + p[i].burst;
        p[i].turnaround = p[i].completion - p[i].arrival;
        p[i].waiting    = p[i].turnaround - p[i].burst;

        currentTime += p[i].burst;
        done[i] = 1;
        completed++;
    }

    printf("\n=====================================================");
    printf("\n  SJF – Shortest Job First (Non-Preemptive) Results");
    printf("\n=====================================================");
    printTable(p, n);
    printAverages(p, n);
    printGanttChart();
}

void roundRobin(Process p[], int n, int quantum) {
    for (int i = 0; i < n; i++)
        p[i].remaining = p[i].burst;

    int completed  = 0;
    int currentTime = 0;
    ganttSize = 0;

    int queue[500], front = 0, rear = 0;
    int inQueue[MAX_PROCESSES] = {0};

    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - i - 1; j++)
            if (p[j].arrival > p[j+1].arrival) {
                Process tmp = p[j]; p[j] = p[j+1]; p[j+1] = tmp;
            }

    for (int i = 0; i < n; i++) {
        if (p[i].arrival <= currentTime) {
            queue[rear++] = i;
            inQueue[i] = 1;
        }
    }

    while (completed < n) {
        if (front == rear) {
            int nextArrival = 999999;
            for (int i = 0; i < n; i++)
                if (p[i].remaining > 0 && p[i].arrival < nextArrival)
                    nextArrival = p[i].arrival;
            gantt[ganttSize++] = (GanttSlot){-1, currentTime, nextArrival};
            currentTime = nextArrival;

            for (int i = 0; i < n; i++)
                if (!inQueue[i] && p[i].arrival <= currentTime && p[i].remaining > 0) {
                    queue[rear++] = i; inQueue[i] = 1;
                }
            continue;
        }

        int i = queue[front++];

        int execTime = (p[i].remaining < quantum) ? p[i].remaining : quantum;

        gantt[ganttSize++] = (GanttSlot){p[i].pid, currentTime,
                                          currentTime + execTime};

        currentTime    += execTime;
        p[i].remaining -= execTime;

        for (int j = 0; j < n; j++)
            if (!inQueue[j] && p[j].arrival <= currentTime && p[j].remaining > 0) {
                queue[rear++] = j; inQueue[j] = 1;
            }

        if (p[i].remaining == 0) {
            p[i].completion = currentTime;
            p[i].turnaround = p[i].completion - p[i].arrival;
            p[i].waiting    = p[i].turnaround - p[i].burst;
            completed++;
        } else {
            queue[rear++] = i;
        }
    }

    printf("\n==============================================");
    printf("\n  Round Robin (Quantum = %d) Results", quantum);
    printf("\n==============================================");
    printTable(p, n);
    printAverages(p, n);
    printGanttChart();
}

int inputProcesses(Process p[]) {
    int n;
    printf("\n  Enter number of processes (max %d): ", MAX_PROCESSES);
    scanf("%d", &n);
    if (n < 1 || n > MAX_PROCESSES) {
        printf("  Invalid number! Must be 1-%d.\n", MAX_PROCESSES);
        exit(1);
    }
    for (int i = 0; i < n; i++) {
        p[i].pid = i + 1;
        printf("\n  Process P%d:\n", i + 1);
        printf("    Arrival Time : ");
        scanf("%d", &p[i].arrival);
        printf("    Burst Time   : ");
        scanf("%d", &p[i].burst);
        if (p[i].burst < 1) {
            printf("  Burst time must be >= 1.\n");
            exit(1);
        }
        p[i].waiting = p[i].turnaround = p[i].completion = p[i].remaining = 0;
    }
    return n;
}

void copyProcesses(Process src[], Process dst[], int n) {
    for (int i = 0; i < n; i++) dst[i] = src[i];
}

int main() {
    Process original[MAX_PROCESSES];
    Process p[MAX_PROCESSES];
    int n, quantum, choice;

    printf("\n╔══════════════════════════════════════════════╗");
    printf("\n║   CPU Process Scheduling Simulator in C      ║");
    printf("\n║   Algorithms: FCFS | SJF | Round Robin       ║");
    printf("\n╚══════════════════════════════════════════════╝\n");

    n = inputProcesses(original);

    printf("\n  Enter Time Quantum for Round Robin: ");
    scanf("%d", &quantum);
    if (quantum < 1) { printf("  Quantum must be >= 1.\n"); exit(1); }

    do {
        printf("\n\n  ┌─────────────────────────────┐");
        printf("\n  │  Select Scheduling Algorithm │");
        printf("\n  ├─────────────────────────────┤");
        printf("\n  │  1. FCFS                     │");
        printf("\n  │  2. SJF (Non-Preemptive)     │");
        printf("\n  │  3. Round Robin              │");
        printf("\n  │  4. Run All Three            │");
        printf("\n  │  0. Exit                     │");
        printf("\n  └─────────────────────────────┘");
        printf("\n  Choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                copyProcesses(original, p, n);
                fcfs(p, n);
                break;
            case 2:
                copyProcesses(original, p, n);
                sjf(p, n);
                break;
            case 3:
                copyProcesses(original, p, n);
                roundRobin(p, n, quantum);
                break;
            case 4:
                copyProcesses(original, p, n); fcfs(p, n);
                copyProcesses(original, p, n); sjf(p, n);
                copyProcesses(original, p, n); roundRobin(p, n, quantum);
                break;
            case 0:
                printf("\n  Exiting simulator. Goodbye!\n\n");
                break;
            default:
                printf("\n  Invalid choice. Try again.\n");
        }
    } while (choice != 0);

    return 0;
}