#include "utils/ThreadPool.hpp"

namespace ProImageEditor {

ThreadPool& ThreadPool::Get() {
    static ThreadPool instance;
    return instance;
}

ThreadPool::ThreadPool(size_t numThreads) {
    if (numThreads == 0) {
        numThreads = std::thread::hardware_concurrency();
        if (numThreads == 0) numThreads = 4;
    }
    
    for (size_t i = 0; i < numThreads; i++) {
        m_Workers.emplace_back([this] {
            while (true) {
                std::function<void()> task;
                
                {
                    std::unique_lock<std::mutex> lock(m_QueueMutex);
                    m_Condition.wait(lock, [this] {
                        return m_Stop || !m_Tasks.empty();
                    });
                    
                    if (m_Stop && m_Tasks.empty()) {
                        return;
                    }
                    
                    task = std::move(m_Tasks.front());
                    m_Tasks.pop();
                    m_ActiveTasks++;
                }
                
                task();
                
                {
                    std::lock_guard<std::mutex> lock(m_QueueMutex);
                    m_ActiveTasks--;
                    if (m_Tasks.empty() && m_ActiveTasks == 0) {
                        m_FinishedCondition.notify_all();
                    }
                }
            }
        });
    }
}

ThreadPool::~ThreadPool() {
    {
        std::lock_guard<std::mutex> lock(m_QueueMutex);
        m_Stop = true;
    }
    
    m_Condition.notify_all();
    
    for (auto& worker : m_Workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

void ThreadPool::WaitAll() {
    std::unique_lock<std::mutex> lock(m_QueueMutex);
    m_FinishedCondition.wait(lock, [this] {
        return m_Tasks.empty() && m_ActiveTasks == 0;
    });
}

size_t ThreadPool::GetQueueSize() const {
    std::lock_guard<std::mutex> lock(m_QueueMutex);
    return m_Tasks.size();
}

} // namespace ProImageEditor
