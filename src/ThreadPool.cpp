#include "ThreadPool.h"

ThreadPool::ThreadPool(size_t threads)
    : stop(false), active_tasks(0)
{
    for(size_t i = 0; i<threads; ++i)
        workers.emplace_back(
            [this]
            {
                for(;;)
                {
                    std::function<void()> task;

                    {
                        std::unique_lock<std::mutex> lock(this->queue_mutex);
                        this->condition.wait(lock,
                            [this]{ return this->stop || !this->tasks.empty(); });
                        if(this->stop && this->tasks.empty())
                            return;
                        task = std::move(this->tasks.front());
                        this->tasks.pop();
                        this->active_tasks++;
                    }

                    task();

                    {
                        std::unique_lock<std::mutex> lock(this->queue_mutex);
                        this->active_tasks--;
                        if(this->tasks.empty() && this->active_tasks == 0) {
                            this->wait_condition.notify_all();
                        }
                    }
                }
            }
        );
}

void ThreadPool::waitAll() {
    std::unique_lock<std::mutex> lock(queue_mutex);
    wait_condition.wait(lock, [this]{ return this->tasks.empty() && this->active_tasks == 0; });
}

ThreadPool::~ThreadPool()
{
    {
        std::unique_lock<std::mutex> lock(queue_mutex);
        stop = true;
    }
    condition.notify_all();
    for(std::thread &worker: workers)
        worker.join();
}
