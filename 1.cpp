#include <iostream>
#include <vector>
#include <algorithm>
#include <queue>
#include <iomanip>
#include <climits>

using namespace std;

// Process Control Block (PCB) Structure
struct Process {
    int id;              // Process ID
    int arrival_time;    // Arrival Time
    int burst_time;      // Burst Time (Service Time)
    int priority;        // Priority (Lower number = Higher priority)
    int remaining_time;  // Remaining Time (Used for RR)
    
    int completion_time = 0; 
    int turnaround_time = 0; 
    int waiting_time = 0;    
};

// Print Results Table and Performance Metrics
void printResults(vector<Process>& processes, const vector<int>& exec_order) {
    int total_tat = 0, total_wt = 0;
    int n = processes.size();

    cout << "\n=================================== RESULTS ===================================\n";
    cout << "PID\tArrival\tBurst\tPriority\tCompletion\tTurnaround\tWaiting\n";
    cout << "--------------------------------------------------------------------------------\n";
    for (const auto& p : processes) {
        cout << "P" << p.id << "\t" 
             << p.arrival_time << "\t" 
             << p.burst_time << "\t" 
             << p.priority << "\t\t" 
             << p.completion_time << "\t\t" 
             << p.turnaround_time << "\t\t" 
             << p.waiting_time << "\n";
        total_tat += p.turnaround_time;
        total_wt += p.waiting_time;
    }
    cout << "--------------------------------------------------------------------------------\n";
    
    // Output Execution Order
    cout << "Execution Order: ";
    for (size_t i = 0; i < exec_order.size(); ++i) {
        cout << "P" << exec_order[i] << (i == exec_order.size() - 1 ? "" : " -> ");
    }
    cout << "\n\n";

    cout << fixed << setprecision(2);
    cout << "Average Turnaround Time (TAT): " << (double)total_tat / n << "\n";
    cout << "Average Waiting Time (WT): " << (double)total_wt / n << "\n";
    cout << "================================================================================\n\n";
}

// 1. First-Come, First-Served (FCFS)
void calculateFCFS(vector<Process> processes) {
    cout << "\n--- Running: First-Come, First-Served (FCFS) ---\n";
    
    sort(processes.begin(), processes.end(), [](const Process& a, const Process& b) {
        return a.arrival_time < b.arrival_time;
    });

    int current_time = 0;
    vector<int> exec_order;

    for (auto& p : processes) {
        if (current_time < p.arrival_time) {
            current_time = p.arrival_time; 
        }
        exec_order.push_back(p.id);
        p.completion_time = current_time + p.burst_time;
        p.turnaround_time = p.completion_time - p.arrival_time;
        p.waiting_time = p.turnaround_time - p.burst_time;
        current_time = p.completion_time;
    }

    printResults(processes, exec_order);
}

// 2. Shortest Job First (SJF - Non-preemptive)
void calculateSJF(vector<Process> processes) {
    cout << "\n--- Running: Shortest Job First (SJF) ---\n";
    int n = processes.size();
    vector<bool> is_completed(n, false);
    int current_time = 0, completed = 0;
    vector<int> exec_order;

    while (completed < n) {
        int best_idx = -1;
        int min_burst = INT_MAX;

        for (int i = 0; i < n; ++i) {
            if (processes[i].arrival_time <= current_time && !is_completed[i]) {
                if (processes[i].burst_time < min_burst) {
                    min_burst = processes[i].burst_time;
                    best_idx = i;
                }
            }
        }

        if (best_idx == -1) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; ++i) {
                if (!is_completed[i] && processes[i].arrival_time < next_arrival) {
                    next_arrival = processes[i].arrival_time;
                }
            }
            current_time = next_arrival;
            continue;
        }

        exec_order.push_back(processes[best_idx].id);
        current_time += processes[best_idx].burst_time;
        processes[best_idx].completion_time = current_time;
        processes[best_idx].turnaround_time = processes[best_idx].completion_time - processes[best_idx].arrival_time;
        processes[best_idx].waiting_time = processes[best_idx].turnaround_time - processes[best_idx].burst_time;
        
        is_completed[best_idx] = true;
        completed++;
    }

    printResults(processes, exec_order);
}

// 3. Round Robin (RR)
void calculateRR(vector<Process> processes, int quantum) {
    cout << "\n--- Running: Round Robin (RR, Quantum=" << quantum << ") ---\n";
    int n = processes.size();
    
    for (auto& p : processes) p.remaining_time = p.burst_time;

    sort(processes.begin(), processes.end(), [](const Process& a, const Process& b) {
        return a.arrival_time < b.arrival_time;
    });

    queue<int> q;
    vector<bool> in_queue(n, false);
    int current_time = processes[0].arrival_time;
    
    q.push(0);
    in_queue[0] = true;
    
    int completed = 0;
    vector<int> exec_order;

    while (completed < n) {
        if (q.empty()) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; ++i) {
                if (processes[i].remaining_time > 0 && processes[i].arrival_time < next_arrival) {
                    next_arrival = processes[i].arrival_time;
                }
            }
            current_time = next_arrival;
            for (int i = 0; i < n; ++i) {
                if (processes[i].arrival_time == current_time && !in_queue[i] && processes[i].remaining_time > 0) {
                    q.push(i);
                    in_queue[i] = true;
                }
            }
        }

        int idx = q.front();
        q.pop();

        exec_order.push_back(processes[idx].id);
        int time_spent = min(processes[idx].remaining_time, quantum);
        processes[idx].remaining_time -= time_spent;
        current_time += time_spent;

        for (int i = 0; i < n; ++i) {
            if (processes[i].arrival_time <= current_time && !in_queue[i] && processes[i].remaining_time > 0) {
                q.push(i);
                in_queue[i] = true;
            }
        }

        if (processes[idx].remaining_time > 0) {
            q.push(idx); 
        } else {
            completed++;
            processes[idx].completion_time = current_time;
            processes[idx].turnaround_time = processes[idx].completion_time - processes[idx].arrival_time;
            processes[idx].waiting_time = processes[idx].turnaround_time - processes[idx].burst_time;
        }
    }

    sort(processes.begin(), processes.end(), [](const Process& a, const Process& b) {
        return a.id < b.id;
    });

    printResults(processes, exec_order);
}

// 4. Priority Scheduling (Non-preemptive)
void calculatePriority(vector<Process> processes) {
    cout << "\n--- Running: Priority Scheduling ---\n";
    int n = processes.size();
    vector<bool> is_completed(n, false);
    int current_time = 0, completed = 0;
    vector<int> exec_order;

    while (completed < n) {
        int best_idx = -1;
        int min_priority = INT_MAX;

        for (int i = 0; i < n; ++i) {
            if (processes[i].arrival_time <= current_time && !is_completed[i]) {
                if (processes[i].priority < min_priority) {
                    min_priority = processes[i].priority;
                    best_idx = i;
                }
            }
        }

        if (best_idx == -1) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; ++i) {
                if (!is_completed[i] && processes[i].arrival_time < next_arrival) {
                    next_arrival = processes[i].arrival_time;
                }
            }
            current_time = next_arrival;
            continue;
        }

        exec_order.push_back(processes[best_idx].id);
        current_time += processes[best_idx].burst_time;
        processes[best_idx].completion_time = current_time;
        processes[best_idx].turnaround_time = processes[best_idx].completion_time - processes[best_idx].arrival_time;
        processes[best_idx].waiting_time = processes[best_idx].turnaround_time - processes[best_idx].burst_time;
        
        is_completed[best_idx] = true;
        completed++;
    }

    printResults(processes, exec_order);
}

int main() {
    int n;
    cout << "================ CPU SCHEDULER SIMULATOR ================\n";
    cout << "Enter total number of processes: ";
    cin >> n;

    vector<Process> processes(n);
    cout << "Enter parameters for each process (separated by space):\n";
    cout << "[Format]: Arrival_Time Burst_Time Priority\n";
    for (int i = 0; i < n; ++i) {
        processes[i].id = i + 1;
        cout << "Process P" << processes[i].id << ": ";
        cin >> processes[i].arrival_time >> processes[i].burst_time >> processes[i].priority;
    }

    int choice;
    do {
        cout << "\n--- Select Scheduling Algorithm ---\n";
        cout << "1. First-Come, First-Served (FCFS)\n";
        cout << "2. Shortest Job First (SJF)\n";
        cout << "3. Round Robin (RR)\n";
        cout << "4. Priority Scheduling\n";
        cout << "5. Run All Algorithms for Comparison\n";
        cout << "0. Exit\n";
        cout << "Enter your choice: ";
        cin >> choice;

        switch (choice) {
            case 1:
                calculateFCFS(processes);
                break;
            case 2:
                calculateSJF(processes);
                break;
            case 3: {
                int q;
                cout << "Enter Time Quantum: ";
                cin >> q;
                calculateRR(processes, q);
                break;
            }
            case 4:
                calculatePriority(processes);
                break;
            case 5: {
                int q;
                cout << "Enter Time Quantum for RR: ";
                cin >> q;
                calculateFCFS(processes);
                calculateSJF(processes);
                calculateRR(processes, q);
                calculatePriority(processes);
                break;
            }
            case 0:
                cout << "Program exited.\n";
                break;
            default:
                cout << "Invalid choice. Try again.\n";
        }
    } while (choice != 0);

    return 0;
}