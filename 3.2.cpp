#include <iostream>
#include <thread>
#include <mutex>
#include <vector>
#include <chrono>

std::mutex resource_mtx; // Controls access to the shared resource
std::mutex count_mtx;    // Controls access to the read_count variable
int read_count = 0;      // Number of active readers
int shared_resource = 0; // The actual data

void reader(int id) {
    for (int i = 0; i < 3; ++i) {
        // Lock count to safely increment read_count
        count_mtx.lock();
        read_count++;
        if (read_count == 1) {
            resource_mtx.lock(); // First reader locks the resource from writers
        }
        count_mtx.unlock();

        // Reading operation (Concurrent reading allowed)
        std::cout << "[Reader " << id << "] reading shared data: " << shared_resource 
                  << " (Active Readers: " << read_count << ")\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(150));

        // Lock count to safely decrement read_count
        count_mtx.lock();
        read_count--;
        if (read_count == 0) {
            resource_mtx.unlock(); // Last reader releases the resource for writers
        }
        count_mtx.unlock();

        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
}

void writer(int id) {
    for (int i = 0; i < 2; ++i) {
        // Writers demand exclusive access
        resource_mtx.lock();
        
        // Writing operation
        shared_resource += 10;
        std::cout << "===> [Writer " << id << "] UPDATED shared data to: " << shared_resource << "\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
        
        resource_mtx.unlock();
        
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
    }
}

int main() {
    std::cout << "=== Running: Reader-Writer Simulation ===\n";
    std::vector<std::thread> readers;
    std::vector<std::thread> writers;

    // Launch 3 readers and 2 writers
    for (int i = 1; i <= 3; ++i) readers.push_back(std::thread(reader, i));
    for (int i = 1; i <= 2; ++i) writers.push_back(std::thread(writer, i));

    for (auto& t : readers) t.join();
    for (auto& t : writers) t.join();

    std::cout << "Simulation finished smoothly.\n";
    return 0;
}