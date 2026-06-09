#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <chrono>

std::queue<int> buffer;
const size_t BUFFER_SIZE = 3; // Maximum capacity of the buffer

std::mutex mtx;
std::condition_variable cv_not_full;
std::condition_variable cv_not_empty;

void producer(int id) {
    for (int i = 0; i < 5; ++i) {
        std::unique_lock<std::mutex> lock(mtx);
        
        // Wait if buffer is full (Prevents Data Overwrite / Race Condition)
        cv_not_full.wait(lock, [] { return buffer.size() < BUFFER_SIZE; });
        
        int item = id * 100 + i;
        buffer.push(item);
        std::cout << "Producer " << id << " produced item: " << item 
                  << " (Buffer Size: " << buffer.size() << ")\n";
        
        // Notify consumers that buffer is no longer empty
        cv_not_empty.notify_one();
        lock.unlock();
        
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
}

void consumer(int id) {
    for (int i = 0; i < 5; ++i) {
        std::unique_lock<std::mutex> lock(mtx);
        
        // Wait if buffer is empty (Prevents Underflow)
        cv_not_empty.wait(lock, [] { return !buffer.empty(); });
        
        int item = buffer.front();
        buffer.pop();
        std::cout << "Consumer " << id << " consumed item: " << item 
                  << " (Buffer Size: " << buffer.size() << ")\n";
        
        // Notify producers that buffer has space now
        cv_not_full.notify_one();
        lock.unlock();
        
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
}

int main() {
    std::cout << "=== Running: Producer-Consumer Simulation ===\n";
    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;

    // Create 2 producers and 2 consumers
    for (int i = 1; i <= 2; ++i) producers.push_back(std::thread(producer, i));
    for (int i = 1; i <= 2; ++i) consumers.push_back(std::thread(consumer, i));

    for (auto& t : producers) t.join();
    for (auto& t : consumers) t.join();
    
    std::cout << "Simulation finished smoothly.\n";
    return 0;
}