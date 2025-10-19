#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_PROCESSES 100
#define MAX_TIME 1000

// Process structure
typedef struct {
    int pid;                // Process ID
    int arrival_time;       // Arrival time
    int burst_time;         // Burst/Service time
    int remaining_time;     // Remaining time (for preemptive)
    int start_time;         // First execution time
    int completion_time;    // Completion time
    int waiting_time;       // Waiting time
    int turnaround_time;    // Turnaround time
    bool completed;         // Completion status
} Process;

// Gantt chart entry
typedef struct {
    int pid;                // Process ID (-1 for idle)
    int start_time;         // Start time
    int end_time;           // End time
} GanttEntry;

// Global variables
Process processes[MAX_PROCESSES];
Process temp_processes[MAX_PROCESSES];
GanttEntry gantt[MAX_TIME];
int num_processes = 0;
int gantt_count = 0;

// Function prototypes
void display_menu();
void input_processes();
void display_processes();
void fcfs_scheduling();
void sjn_scheduling();
void srt_scheduling();
void round_robin_scheduling();
void display_results(char *algorithm_name);
void display_gantt_chart();
void calculate_metrics();
void reset_processes();
void add_gantt_entry(int pid, int start, int end);
void sort_by_arrival();
void sort_by_burst();
int find_shortest_job(int current_time);
int find_shortest_remaining(int current_time);
void clear_screen();

// Main function
int main() {
    int choice;
    
    while (1) {
        display_menu();
        printf("Enter your choice: ");
        scanf("%d", &choice);
        
        switch (choice) {
            case 1:
                input_processes();
                break;
            case 2:
                display_processes();
                break;
            case 3:
                if (num_processes == 0) {
                    printf("\nNo processes added! Please add processes first.\n");
                } else {
                    fcfs_scheduling();
                }
                break;
            case 4:
                if (num_processes == 0) {
                    printf("\nNo processes added! Please add processes first.\n");
                } else {
                    sjn_scheduling();
                }
                break;
            case 5:
                if (num_processes == 0) {
                    printf("\nNo processes added! Please add processes first.\n");
                } else {
                    srt_scheduling();
                }
                break;
            case 6:
                if (num_processes == 0) {
                    printf("\nNo processes added! Please add processes first.\n");
                } else {
                    round_robin_scheduling();
                }
                break;
            case 7:
                printf("\nThank you for using CPU Scheduler Simulator!\n");
                printf("Developed for Operating Systems Assignment 2\n");
                exit(0);
            default:
                printf("\nInvalid choice! Please try again.\n");
        }
        
        printf("\nPress Enter to continue...");
        getchar();
        getchar();
    }
    
    return 0;
}

// Display main menu
void display_menu() {
    clear_screen();
    printf("========================================================\n");
    printf("          CPU SCHEDULING SIMULATOR - SIMULATOR TYPE\n");
    printf("========================================================\n\n");
    printf("Current Processes: %d\n\n", num_processes);
    printf("1. Add Processes\n");
    printf("2. Display Current Processes\n");
    printf("3. Simulate FCFS (First Come First Served)\n");
    printf("4. Simulate SJN (Shortest Job Next)\n");
    printf("5. Simulate SRT (Shortest Remaining Time)\n");
    printf("6. Simulate Round Robin\n");
    printf("7. Exit\n\n");
    printf("========================================================\n");
}

// Input processes from user
void input_processes() {
    int n, i;
    
    printf("\n--- Add Processes ---\n");
    printf("How many processes do you want to add? ");
    scanf("%d", &n);
    
    if (n <= 0 || n > MAX_PROCESSES) {
        printf("Invalid number! Must be between 1 and %d\n", MAX_PROCESSES);
        return;
    }
    
    num_processes = n;
    
    for (i = 0; i < n; i++) {
        printf("\nProcess %d:\n", i + 1);
        processes[i].pid = i + 1;
        
        printf("  Arrival Time: ");
        scanf("%d", &processes[i].arrival_time);
        
        printf("  Burst Time: ");
        scanf("%d", &processes[i].burst_time);
        
        if (processes[i].burst_time <= 0) {
            printf("  Error: Burst time must be positive!\n");
            i--;
            continue;
        }
        
        processes[i].remaining_time = processes[i].burst_time;
        processes[i].completed = false;
        processes[i].start_time = -1;
        processes[i].completion_time = 0;
        processes[i].waiting_time = 0;
        processes[i].turnaround_time = 0;
    }
    
    printf("\n%d processes added successfully!\n", n);
}

// Display all processes
void display_processes() {
    int i;
    
    if (num_processes == 0) {
        printf("\nNo processes to display!\n");
        return;
    }
    
    printf("\n========================================================\n");
    printf("                    PROCESS LIST\n");
    printf("========================================================\n");
    printf("PID\tArrival Time\tBurst Time\n");
    printf("--------------------------------------------------------\n");
    
    for (i = 0; i < num_processes; i++) {
        printf("%d\t%d\t\t%d\n", processes[i].pid, 
               processes[i].arrival_time, processes[i].burst_time);
    }
    
    printf("========================================================\n");
}

// FCFS Scheduling Algorithm
void fcfs_scheduling() {
    int i, current_time = 0;
    
    reset_processes();
    sort_by_arrival();
    
    printf("\n--- Simulating FCFS (First Come First Served) ---\n");
    
    for (i = 0; i < num_processes; i++) {
        // If CPU is idle, jump to next arrival
        if (current_time < temp_processes[i].arrival_time) {
            add_gantt_entry(-1, current_time, temp_processes[i].arrival_time);
            current_time = temp_processes[i].arrival_time;
        }
        
        // Process execution
        temp_processes[i].start_time = current_time;
        add_gantt_entry(temp_processes[i].pid, current_time, 
                       current_time + temp_processes[i].burst_time);
        current_time += temp_processes[i].burst_time;
        temp_processes[i].completion_time = current_time;
        temp_processes[i].completed = true;
    }
    
    calculate_metrics();
    display_results("FCFS (First Come First Served)");
    display_gantt_chart();
}

// SJN Scheduling Algorithm
void sjn_scheduling() {
    int i, current_time = 0, completed = 0;
    int shortest;
    
    reset_processes();
    
    printf("\n--- Simulating SJN (Shortest Job Next) ---\n");
    
    while (completed < num_processes) {
        shortest = find_shortest_job(current_time);
        
        if (shortest == -1) {
            // No process available, CPU idle
            int next_arrival = MAX_TIME;
            for (i = 0; i < num_processes; i++) {
                if (!temp_processes[i].completed && 
                    temp_processes[i].arrival_time > current_time) {
                    if (temp_processes[i].arrival_time < next_arrival) {
                        next_arrival = temp_processes[i].arrival_time;
                    }
                }
            }
            add_gantt_entry(-1, current_time, next_arrival);
            current_time = next_arrival;
            continue;
        }
        
        // Execute shortest job
        temp_processes[shortest].start_time = current_time;
        add_gantt_entry(temp_processes[shortest].pid, current_time,
                       current_time + temp_processes[shortest].burst_time);
        current_time += temp_processes[shortest].burst_time;
        temp_processes[shortest].completion_time = current_time;
        temp_processes[shortest].completed = true;
        completed++;
    }
    
    calculate_metrics();
    display_results("SJN (Shortest Job Next)");
    display_gantt_chart();
}

// SRT Scheduling Algorithm
void srt_scheduling() {
    int current_time = 0, completed = 0, shortest;
    int i, prev_process = -1;
    
    reset_processes();
    
    printf("\n--- Simulating SRT (Shortest Remaining Time) ---\n");
    
    while (completed < num_processes) {
        shortest = find_shortest_remaining(current_time);
        
        if (shortest == -1) {
            // CPU idle
            if (prev_process != -1) {
                current_time++;
            } else {
                // Find next arrival
                int next_arrival = MAX_TIME;
                for (i = 0; i < num_processes; i++) {
                    if (!temp_processes[i].completed && 
                        temp_processes[i].arrival_time > current_time) {
                        if (temp_processes[i].arrival_time < next_arrival) {
                            next_arrival = temp_processes[i].arrival_time;
                        }
                    }
                }
                add_gantt_entry(-1, current_time, next_arrival);
                current_time = next_arrival;
            }
            prev_process = -1;
            continue;
        }
        
        // Execute process for 1 time unit
        if (temp_processes[shortest].start_time == -1) {
            temp_processes[shortest].start_time = current_time;
        }
        
        // Add to Gantt chart
        if (prev_process != shortest) {
            add_gantt_entry(temp_processes[shortest].pid, current_time, current_time + 1);
        } else {
            // Extend last gantt entry
            gantt[gantt_count - 1].end_time++;
        }
        
        temp_processes[shortest].remaining_time--;
        current_time++;
        
        if (temp_processes[shortest].remaining_time == 0) {
            temp_processes[shortest].completion_time = current_time;
            temp_processes[shortest].completed = true;
            completed++;
        }
        
        prev_process = shortest;
    }
    
    calculate_metrics();
    display_results("SRT (Shortest Remaining Time)");
    display_gantt_chart();
}

// Round Robin Scheduling Algorithm
void round_robin_scheduling() {
    int time_quantum, current_time = 0, completed = 0;
    int i, queue[MAX_PROCESSES], front = 0, rear = 0;
    bool in_queue[MAX_PROCESSES] = {false};
    int current_process;
    
    printf("\nEnter time quantum: ");
    scanf("%d", &time_quantum);
    
    if (time_quantum <= 0) {
        printf("Invalid time quantum!\n");
        return;
    }
    
    reset_processes();
    
    printf("\n--- Simulating Round Robin (Time Quantum = %d) ---\n", time_quantum);
    
    // Add first arriving process
    for (i = 0; i < num_processes; i++) {
        if (temp_processes[i].arrival_time == 0) {
            queue[rear++] = i;
            in_queue[i] = true;
        }
    }
    
    while (completed < num_processes) {
        if (front == rear) {
            // Queue empty, find next arrival
            int next_arrival = MAX_TIME;
            for (i = 0; i < num_processes; i++) {
                if (!temp_processes[i].completed && 
                    temp_processes[i].arrival_time > current_time &&
                    temp_processes[i].arrival_time < next_arrival) {
                    next_arrival = temp_processes[i].arrival_time;
                }
            }
            add_gantt_entry(-1, current_time, next_arrival);
            current_time = next_arrival;
            
            // Add newly arrived processes
            for (i = 0; i < num_processes; i++) {
                if (!in_queue[i] && !temp_processes[i].completed &&
                    temp_processes[i].arrival_time <= current_time) {
                    queue[rear++] = i;
                    in_queue[i] = true;
                }
            }
            continue;
        }
        
        current_process = queue[front++];
        
        if (temp_processes[current_process].start_time == -1) {
            temp_processes[current_process].start_time = current_time;
        }
        
        int exec_time = (temp_processes[current_process].remaining_time < time_quantum) ?
                        temp_processes[current_process].remaining_time : time_quantum;
        
        add_gantt_entry(temp_processes[current_process].pid, current_time, 
                       current_time + exec_time);
        
        temp_processes[current_process].remaining_time -= exec_time;
        current_time += exec_time;
        
        // Add newly arrived processes
        for (i = 0; i < num_processes; i++) {
            if (!in_queue[i] && !temp_processes[i].completed &&
                temp_processes[i].arrival_time <= current_time) {
                queue[rear++] = i;
                in_queue[i] = true;
            }
        }
        
        if (temp_processes[current_process].remaining_time == 0) {
            temp_processes[current_process].completion_time = current_time;
            temp_processes[current_process].completed = true;
            completed++;
        } else {
            queue[rear++] = current_process;
        }
    }
    
    calculate_metrics();
    display_results("Round Robin");
    display_gantt_chart();
}

// Calculate metrics (WT, TAT)
void calculate_metrics() {
    int i;
    for (i = 0; i < num_processes; i++) {
        temp_processes[i].turnaround_time = temp_processes[i].completion_time - 
                                           temp_processes[i].arrival_time;
        temp_processes[i].waiting_time = temp_processes[i].turnaround_time - 
                                        temp_processes[i].burst_time;
    }
}

// Display results
void display_results(char *algorithm_name) {
    int i;
    float avg_waiting = 0, avg_turnaround = 0;
    
    printf("\n========================================================\n");
    printf("              RESULTS - %s\n", algorithm_name);
    printf("========================================================\n");
    printf("PID\tAT\tBT\tStart\tCT\tWT\tTAT\n");
    printf("--------------------------------------------------------\n");
    
    for (i = 0; i < num_processes; i++) {
        printf("%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
               temp_processes[i].pid,
               temp_processes[i].arrival_time,
               temp_processes[i].burst_time,
               temp_processes[i].start_time,
               temp_processes[i].completion_time,
               temp_processes[i].waiting_time,
               temp_processes[i].turnaround_time);
        
        avg_waiting += temp_processes[i].waiting_time;
        avg_turnaround += temp_processes[i].turnaround_time;
    }
    
    avg_waiting /= num_processes;
    avg_turnaround /= num_processes;
    
    printf("========================================================\n");
    printf("Average Waiting Time: %.2f\n", avg_waiting);
    printf("Average Turnaround Time: %.2f\n", avg_turnaround);
    printf("========================================================\n");
}

// Display Gantt Chart
void display_gantt_chart() {
    int i;
    
    printf("\n--- Gantt Chart ---\n\n");
    
    // Top border
    for (i = 0; i < gantt_count; i++) {
        printf(" ");
        for (int j = gantt[i].start_time; j < gantt[i].end_time; j++) {
            printf("--");
        }
    }
    printf("\n|");
    
    // Process names
    for (i = 0; i < gantt_count; i++) {
        int width = gantt[i].end_time - gantt[i].start_time;
        if (gantt[i].pid == -1) {
            printf(" IDLE");
        } else {
            printf("  P%d", gantt[i].pid);
        }
        for (int j = 0; j < width * 2 - 5; j++) {
            printf(" ");
        }
        printf("|");
    }
    
    // Bottom border
    printf("\n");
    for (i = 0; i < gantt_count; i++) {
        printf(" ");
        for (int j = gantt[i].start_time; j < gantt[i].end_time; j++) {
            printf("--");
        }
    }
    printf("\n");
    
    // Time markers
    printf("%d", gantt[0].start_time);
    for (i = 0; i < gantt_count; i++) {
        int width = gantt[i].end_time - gantt[i].start_time;
        for (int j = 0; j < width * 2 - 1; j++) {
            printf(" ");
        }
        printf("%d", gantt[i].end_time);
    }
    printf("\n");
}

// Helper functions
void reset_processes() {
    memcpy(temp_processes, processes, sizeof(Process) * num_processes);
    gantt_count = 0;
}

void add_gantt_entry(int pid, int start, int end) {
    gantt[gantt_count].pid = pid;
    gantt[gantt_count].start_time = start;
    gantt[gantt_count].end_time = end;
    gantt_count++;
}

void sort_by_arrival() {
    int i, j;
    Process temp;
    for (i = 0; i < num_processes - 1; i++) {
        for (j = 0; j < num_processes - i - 1; j++) {
            if (temp_processes[j].arrival_time > temp_processes[j + 1].arrival_time) {
                temp = temp_processes[j];
                temp_processes[j] = temp_processes[j + 1];
                temp_processes[j + 1] = temp;
            }
        }
    }
}

int find_shortest_job(int current_time) {
    int shortest = -1, min_burst = MAX_TIME;
    int i;
    
    for (i = 0; i < num_processes; i++) {
        if (!temp_processes[i].completed && 
            temp_processes[i].arrival_time <= current_time &&
            temp_processes[i].burst_time < min_burst) {
            min_burst = temp_processes[i].burst_time;
            shortest = i;
        }
    }
    
    return shortest;
}

int find_shortest_remaining(int current_time) {
    int shortest = -1, min_remaining = MAX_TIME;
    int i;
    
    for (i = 0; i < num_processes; i++) {
        if (!temp_processes[i].completed && 
            temp_processes[i].arrival_time <= current_time &&
            temp_processes[i].remaining_time < min_remaining) {
            min_remaining = temp_processes[i].remaining_time;
            shortest = i;
        }
    }
    
    return shortest;
}

void clear_screen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}