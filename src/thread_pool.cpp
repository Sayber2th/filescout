#include "thread_pool.hpp"

#include <functional>
#include <mutex>
#include <utility>

void thread_pool::submit(std::function<void()> task)
{
    {
        std::lock_guard<std::mutex> lock(tasks_mutex);
        tasks.push(std::move(task));
    }
    task_available.notify_one();
}
