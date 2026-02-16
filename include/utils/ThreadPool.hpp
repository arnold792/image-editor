#pragma once

#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>
#include <atomic>
#include <cstddef>

namespace ProImageEditor {

class ThreadPool {
public:
    static ThreadPool& Get();
    
    explicit ThreadPool(size_t numThreads = 0);
    ~ThreadPool();
    
    // Non-copyable
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    
    template<typename F, typename... Args>
    auto Submit(F&& f, Args&&... args)
        -> std::future<typename std::invoke_result<F, Args...>::type>
    {
        using return_type = typename std::invoke_result<F, Args...>::type;
        
        auto task = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );
        
        std::future<return_type> result = task->get_future();
        
        {
            std::lock_guard<std::mutex> lock(m_QueueMutex);
            m_Tasks.emplace([task]() { (*task)(); });
        }
        
        m_Condition.notify_one();
        return result;
    }
    
    void WaitAll();
    size_t GetQueueSize() const;

private:
    std::vector<std::thread> m_Workers;
    std::queue<std::function<void()>> m_Tasks;
    
    mutable std::mutex m_QueueMutex;
    std::condition_variable m_Condition;
    std::condition_variable m_FinishedCondition;
    std::atomic<int> m_ActiveTasks{0};
    bool m_Stop = false;
};

} // namespace ProImageEditor
