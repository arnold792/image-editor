#pragma once

#include <chrono>
#include <string>
#include <unordered_map>
#include <vector>
#include <mutex>

namespace ProImageEditor {

class ScopedTimer {
public:
    explicit ScopedTimer(const std::string& name);
    ~ScopedTimer();
    
    ScopedTimer(const ScopedTimer&) = delete;
    ScopedTimer& operator=(const ScopedTimer&) = delete;

private:
    std::string m_Name;
    std::chrono::high_resolution_clock::time_point m_StartTime;
};

class Profiler {
public:
    struct ProfileResult {
        std::string name;
        double durationMs;
        size_t callCount;
        double totalMs;
        double avgMs;
        double minMs;
        double maxMs;
    };
    
    static Profiler& Get();
    
    void BeginSession(const std::string& name);
    void EndSession();
    
    void RecordResult(const std::string& name, double durationMs);
    
    std::vector<ProfileResult> GetResults() const;
    void ClearResults();
    
    void SetEnabled(bool enabled) { m_Enabled = enabled; }
    bool IsEnabled() const { return m_Enabled; }

private:
    bool m_Enabled = false;
    std::string m_SessionName;
    mutable std::mutex m_Mutex;
    std::unordered_map<std::string, ProfileResult> m_Results;
};

#ifdef PROFILING_ENABLED
    #define PROFILE_SCOPE(name) ProImageEditor::ScopedTimer timer##__LINE__(name)
    #define PROFILE_FUNCTION() PROFILE_SCOPE(__FUNCTION__)
#else
    #define PROFILE_SCOPE(name)
    #define PROFILE_FUNCTION()
#endif

} // namespace ProImageEditor