// Code taken from https://www.geeksforgeeks.org/cpp/thread-pool-in-cpp/
#include "threads_pool.h"
// // Constructor to creates a thread pool with given
// number of threads
ThreadsPool::ThreadsPool(size_t num_threads)
{
    // Creating worker threads
    for (size_t i = 0; i < num_threads; ++i) {
        threads_.emplace_back([this] {
            while (true) {
                function<void()> task;
                // The reason for putting the below code
                // here is to unlock the queue before
                // executing the task so that other
                // threads can perform enqueue tasks
                {
                    // Locking the queue so that data
                    // can be shared safely
                    unique_lock<mutex> lock(
                        queue_mutex_);

                    // Waiting until there is a task to execute or the pool is stopped
                    // Here, the tread is put to sleep while there is no work available
                    // The condition (a lambda) must become true for the thread to continue
                    cv_.wait(lock, [this] {
                        return !tasks_.empty() || stop_;
                    });

                    // exit the thread in case the pool
                    // is stopped and there are no tasks
                    if (stop_ && tasks_.empty()) {
                        return;
                    }

                    // Get the next task from the queue
                    task = move(tasks_.front());
                    tasks_.pop();
                }

                task();
            }
        });
    }
}

// Destructor to stop the thread pool
ThreadsPool::~ThreadsPool()
{
    {
        // Lock the queue to update the stop flag safely
        unique_lock<mutex> lock(queue_mutex_);
        stop_ = true;
    }

    // Notify all threads
    cv_.notify_all();

    // Joining all worker threads to ensure they have
    // completed their tasks
    for (auto& thread : threads_) {
        thread.join();
    }
}

// Enqueue task for execution by the thread pool
void ThreadsPool::enqueue(function<void()> task)
{
    {
        unique_lock<std::mutex> lock(queue_mutex_);
        tasks_.emplace(move(task));
    }
    cv_.notify_one();
}
