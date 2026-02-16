#include "core/Timer.hpp"
#include <iostream>

namespace ProImageEditor {

ScopedTimer::ScopedTimer(const std::string& name)
    : m_Name(name)
    , m_StartTime(std::chrono::high_resolution_clock::now())
{
}

ScopedTimer::~ScopedTimer() {
    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = endTime - m_StartTime;
    
    if (Profiler::Get().IsEnabled()) {
        Profiler::Get().RecordResult(m_Name, duration.count());
    }
}

Profiler& Profiler::Get() {
    static Profiler instance;
    return instance;
}

void Profiler::BeginSession(const std::string& name) {
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_SessionName = name;
    m_Results.clear();
}

void Profiler::EndSession() {
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_SessionName.clear();
}

void Profiler::RecordResult(const std::string& name, double durationMs) {
    std::lock_guard<std::mutex> lock(m_Mutex);
    
    auto& result = m_Results[name];
    
    if (result.callCount == 0) {
        result.name = name;
        result.minMs = durationMs;
        result.maxMs = durationMs;
    } else {
        result.minMs = std::min(result.minMs, durationMs);
        result.maxMs = std::max(result.maxMs, durationMs);
    }
    
    result.callCount++;
    result.totalMs += durationMs;
    result.avgMs = result.totalMs / result.callCount;
    result.durationMs = durationMs;
}

std::vector<Profiler::ProfileResult> Profiler::GetResults() const {
    std::lock_guard<std::mutex> lock(m_Mutex);
    std::vector<ProfileResult> results;
    results.reserve(m_Results.size());
    
    for (const auto& [name, result] : m_Results) {
        results.push_back(result);
    }
    
    return results;
}

void Profiler::ClearResults() {
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_Results.clear();
}

} // namespace ProImageEditor
