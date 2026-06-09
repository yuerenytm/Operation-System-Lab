#include <iostream>
#include <vector>
#include <list>
#include <algorithm>
#include <iomanip>
#include <climits>

using namespace std;

// ============================================================================
// MODULE 1: DYNAMIC PARTITION MANAGEMENT
// ============================================================================

struct Partition {
    int start_addr;
    int size;
    bool is_free;
    int pid; // -1 if free
};

// Global memory list to represent continuous memory space
list<Partition> memory_space;

void initMemory(int total_size) {
    memory_space.clear();
    memory_space.push_back({0, total_size, true, -1});
}

void printMemoryStatus() {
    cout << "\n--- Current Memory Layout ---\n";
    cout << "Start_Addr\tSize\t\tStatus\n";
    cout << "---------------------------------------------\n";
    for (const auto& part : memory_space) {
        cout << part.start_addr << "\t\t" << part.size << " KB\t\t";
        if (part.is_free) cout << "[Free]\n";
        else cout << "[Allocated to P" << part.pid << "]\n";
    }
    cout << "---------------------------------------------\n";
}

// Memory Allocation: First Fit (FF) & Best Fit (BF)
bool allocateMemory(int pid, int req_size, int algorithm_choice) {
    auto best_it = memory_space.end();
    int min_leftover = INT_MAX;

    for (auto it = memory_space.begin(); it != memory_space.end(); ++it) {
        if (it->is_free && it->size >= req_size) {
            if (algorithm_choice == 1) { // First Fit
                best_it = it;
                break; 
            } else if (algorithm_choice == 2) { // Best Fit
                int leftover = it->size - req_size;
                if (leftover < min_leftover) {
                    min_leftover = leftover;
                    best_it = it;
                }
            }
        }
    }

    if (best_it == memory_space.end()) {
        cout << "Allocation Failed: No sufficient memory block for P" << pid << ".\n";
        return false;
    }

    // Allocate and split block if needed
    int remaining_size = best_it->size - req_size;
    best_it->is_free = false;
    best_it->pid = pid;
    
    if (remaining_size > 0) {
        best_it->size = req_size;
        Partition new_part = {best_it->start_addr + req_size, remaining_size, true, -1};
        auto next_it = best_it;
        memory_space.insert(++next_it, new_part);
    }
    
    cout << "Successfully allocated " << req_size << " KB to P" << pid << ".\n";
    return true;
}

// Memory Deallocation with automatic adjacent free block merging
void deallocateMemory(int pid) {
    bool found = false;
    for (auto& part : memory_space) {
        if (!part.is_free && part.pid == pid) {
            part.is_free = true;
            part.pid = -1;
            found = true;
            cout << "Freed memory occupied by P" << pid << ".\n";
            break;
        }
    }

    if (!found) {
        cout << "Deallocation Failed: Process P" << pid << " not found in memory.\n";
        return;
    }

    // Merge adjacent free blocks
    auto it = memory_space.begin();
    while (it != memory_space.end()) {
        auto next_it = it;
        ++next_it;
        if (next_it != memory_space.end() && it->is_free && next_it->is_free) {
            it->size += next_it->size;
            memory_space.erase(next_it); // merge and stay on current iterator to check next
        } else {
            ++it;
        }
    }
}

void runPartitionModule() {
    int size, choice;
    cout << "\n=== Dynamic Partition Management Module ===\n";
    cout << "Enter total physical memory size (KB): ";
    cin >> size;
    initMemory(size);

    while (true) {
        printMemoryStatus();
        cout << "1. Allocate (First Fit)\n"
             << "2. Allocate (Best Fit)\n"
             << "3. Deallocate/Recover Memory\n"
             << "4. Back to Main Menu\n"
             << "Choice: ";
        cin >> choice;

        if (choice == 4) break;

        if (choice == 1 || choice == 2) {
            int pid, req_size;
            cout << "Enter Process ID & Required Size (KB): ";
            cin >> pid >> req_size;
            allocateMemory(pid, req_size, choice);
        } else if (choice == 3) {
            int pid;
            cout << "Enter Process ID to free: ";
            cin >> pid;
            deallocateMemory(pid);
        }
    }
}

// ============================================================================
// MODULE 2: VIRTUAL MEMORY PAGE REPLACEMENT
// ============================================================================

void printFrames(const vector<int>& frames, int page, bool is_fault) {
    cout << "Accessing Page " << page << " -> [ ";
    for (int f : frames) {
        if (f == -1) cout << "- ";
        else cout << f << " ";
    }
    cout << "] " << (is_fault ? "(* Page Fault)" : "") << "\n";
}

// FIFO Page Replacement
void runFIFO(const vector<int>& pages, int capacity) {
    cout << "\n--- Running: FIFO Page Replacement ---\n";
    vector<int> frames(capacity, -1);
    int faults = 0;
    int pointer = 0; // Points to the oldest inserted position

    for (int page : pages) {
        bool hit = false;
        for (int i = 0; i < capacity; ++i) {
            if (frames[i] == page) {
                hit = true;
                break;
            }
        }

        bool is_fault = !hit;
        if (is_fault) {
            faults++;
            frames[pointer] = page;
            pointer = (pointer + 1) % capacity; // Circular buffer step
        }
        printFrames(frames, page, is_fault);
    }

    cout << "\nFIFO Statistics:\n";
    cout << "Total Page Faults: " << faults << "\n";
    cout << fixed << setprecision(2) << "Page Fault Rate: " << ((double)faults / pages.size()) * 100 << "%\n";
}

// LRU Page Replacement
void runLRU(const vector<int>& pages, int capacity) {
    cout << "\n--- Running: LRU Page Replacement ---\n";
    vector<int> frames(capacity, -1);
    vector<int> age(capacity, 0); // Tracks recency counter
    int faults = 0;

    for (int time = 0; time < (int)pages.size(); ++time) {
        int page = pages[time];
        bool hit = false;
        int hit_idx = -1;

        for (int i = 0; i < capacity; ++i) {
            if (frames[i] == page) {
                hit = true;
                hit_idx = i;
                break;
            }
        }

        bool is_fault = !hit;
        if (is_fault) {
            faults++;
            // Check if there is an empty frame available
            int empty_idx = -1;
            for (int i = 0; i < capacity; ++i) {
                if (frames[i] == -1) {
                    empty_idx = i;
                    break;
                }
            }

            if (empty_idx != -1) {
                frames[empty_idx] = page;
                age[empty_idx] = time;
            } else {
                // Find Least Recently Used (smallest time stamp)
                int lru_idx = 0;
                int min_age = age[0];
                for (int i = 1; i < capacity; ++i) {
                    if (age[i] < min_age) {
                        min_age = age[i];
                        lru_idx = i;
                    }
                }
                frames[lru_idx] = page;
                age[lru_idx] = time;
            }
        } else {
            // Update counter for hit frame
            age[hit_idx] = time;
        }
        printFrames(frames, page, is_fault);
    }

    cout << "\nLRU Statistics:\n";
    cout << "Total Page Faults: " << faults << "\n";
    cout << fixed << setprecision(2) << "Page Fault Rate: " << ((double)faults / pages.size()) * 100 << "%\n";
}

void runPageReplacementModule() {
    int capacity, n;
    cout << "\n=== Page Replacement Mechanism Module ===\n";
    cout << "Enter number of physical frames in memory: ";
    cin >> capacity;
    cout << "Enter total length of page reference string: ";
    cin >> n;

    vector<int> pages(n);
    cout << "Enter the page reference sequence (separated by spaces):\n";
    for (int i = 0; i < n; ++i) {
        cin >> pages[i];
    }

    int choice;
    do {
        cout << "\n1. FIFO Replacement Algorithm\n"
             << "2. LRU Replacement Algorithm\n"
             << "3. Run Both & Compare\n"
             << "4. Back to Main Menu\n"
             << "Choice: ";
        cin >> choice;

        if (choice == 1) runFIFO(pages, capacity);
        else if (choice == 2) runLRU(pages, capacity);
        else if (choice == 3) {
            runFIFO(pages, capacity);
            runLRU(pages, capacity);
        }
    } while (choice != 4);
}

// ============================================================================
// MAIN ENTRY POINT
// ============================================================================

int main() {
    int main_choice;
    do {
        cout << "\n================================================\n"
             << "      OS MEMORY MANAGEMENT SIMULATOR\n"
             << "================================================\n"
             << "1. Dynamic Partition Management (FF / BF)\n"
             << "2. Virtual Memory Page Replacement (FIFO / LRU)\n"
             << "0. Exit Program\n"
             << "Select module to execute: ";
        cin >> main_choice;

        if (main_choice == 1) runPartitionModule();
        else if (main_choice == 2) runPageReplacementModule();

    } while (main_choice != 0);

    cout << "Simulator terminated successfully.\n";
    return 0;
}