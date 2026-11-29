# pragma once

#include <functional>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>

using namespace std;


class ThreadsPool {
    public:
        ThreadsPool(size_t num_threads);
        ~ThreadsPool();
        void enqueue(function<void()> task);
    private:
        vector<thread> threads_;

        // Queue of tasks
        queue<function<void()>> tasks_;

        // Mutex to synchronize access to shared data
        mutex queue_mutex_;

        // Condition variable to signal changes in the state of
        // the tasks queue
        condition_variable cv_;

        // Flag to indicate whether the thread pool should stop
        // or not
        bool stop_ = false;
};