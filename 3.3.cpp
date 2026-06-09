#include <iostream>
#include <thread>
#include <mutex>
#include <vector>
#include <chrono>

const int NUM_PHILOSOPHERS = 5;
std::mutex chopsticks[NUM_PHILOSOPHERS]; // One mutex per chopstick

void philosopher(int id) {
    int left_chopstick = id;
    int right_chopstick = (id + 1) % NUM_PHILOSOPHERS;

    for (int i = 0; i < 3; ++i) {
        // Thinking
        std::cout << "Philosopher " << id << " is thinking.\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        // Picking up chopsticks based on Odd/Even Strategy to break circular wait
        if (id % 2 == 0) {
            chopsticks[left_chopstick].lock();
            chopsticks[right_chopstick].lock();
        } else {
            chopsticks[right_chopstick].lock();
            chopsticks[left_chopstick].lock();
        }

        // Eating
        std::cout << "=====> Philosopher " << id << " is EATING (Meal " << i+1 << ").\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(250));

        // Putting down chopsticks
        chopsticks[left_chopstick].unlock();
        chopsticks[right_chopstick].unlock();
    }
    std::cout << "Philosopher " << id << " is FULL and leaving.\n";
}

int main() {
    std::cout << "=== Running: Dining Philosophers Simulation ===\n";
    std::vector<std::thread> philosophers;

    // Launch 5 philosopher threads
    for (int i = 0; i < NUM_PHILOSOPHERS; ++i) {
        philosophers.push_back(std::thread(philosopher, i));
    }

    for (auto& t : philosophers) {
        t.join();
    }

    std::cout << "Simulation finished smoothly with ZERO deadlocks.\n";
    return 0;
}