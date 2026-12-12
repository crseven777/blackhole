#pragma once
#include "core/state.hpp"
#include <sys/types.h>
#include <string>

// Spawn a second hidden GL context so UI events and cancellation stay responsive.
class ExportTask {
    pid_t pid = -1;
    std::string preset, progress;
    bool cancelling = false;

  public:
    ExportTask() = default;
    ExportTask(const ExportTask&) = delete;
    ExportTask& operator=(const ExportTask&) = delete;
    ~ExportTask();
    std::string status, output;
    float fraction = 0;
    bool busy() const { return pid > 0; }
    void start(const Settings&, float time, const std::string& size, int fps, int seconds, int samples,
               const std::string& camera);
    void cancel();
    void poll(bool wait = false);
};
