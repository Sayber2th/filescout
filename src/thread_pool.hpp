#ifndef FILESCOUT_THREAD_POOL_HPP
#define FILESCOUT_THREAD_POOL_HPP

#include <condition_variable>
#include <functional>
#include <queue>
#include <mutex>
#include <vector>
#include <thread>

class thread_pool
{
public:
    explicit thread_pool(unsigned int thread_count);
    ~thread_pool();

    void submit(std::function<void()> task);

private:
    void worker();

    std::queue<std::function<void()>> tasks;
    std::mutex tasks_mutex;
    std::condition_variable task_available;
    std::vector<std::thread> workers;

};

#endif //FILESCOUT_THREAD_POOL_HPP
