#include "ui/export.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

ExportTask::~ExportTask() {
    cancel();
    poll(true);
}
void ExportTask::start(const Settings& s, float time, const std::string& size, int fps, int seconds,
                       int samples, const std::string& camera) {
    if (busy())
        return;
    std::string id = std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    output = "outputs/shot-" + id + ".mp4";
    preset = ".deps/export-" + id + ".txt";
    progress = preset + ".progress";
    if (!s.save(preset)) {
        status = "Cannot save export settings";
        return;
    }
    std::vector<std::string> params{"bash",       "scripts/video.sh",
                                    "--preset",   preset,
                                    "--size",     size,
                                    "--seconds",  std::to_string(seconds),
                                    "--fps",      std::to_string(fps),
                                    "--samples",  std::to_string(samples),
                                    "--path",     camera,
                                    "--time",     std::to_string(time),
                                    "--output",   output,
                                    "--progress", progress};
    std::vector<char*> args;
    for (auto& x : params)
        args.push_back(x.data());
    args.push_back(nullptr);
    cancelling = false;
    fraction = 0;
    pid_t child;
    if (posix_spawn(&child, "/bin/bash", nullptr, nullptr, args.data(), environ) != 0) {
        status = "Cannot start exporter";
        unlink(preset.c_str());
        return;
    }
    pid = child;
    status = "Rendering " + output;
}
void ExportTask::cancel() {
    if (busy() && !cancelling) {
        cancelling = true;
        kill(pid, SIGTERM);
    }
}
void ExportTask::poll(bool wait) {
    if (!busy())
        return;
    int done, total, code;
    if (std::ifstream(progress) >> done >> total && total > 0)
        fraction = float(done) / total;
    pid_t result;
    do {
        result = waitpid(pid, &code, wait ? 0 : WNOHANG);
    } while (result < 0 && errno == EINTR);
    if (!result)
        return;
    bool success = result > 0 && WIFEXITED(code) && WEXITSTATUS(code) == 0;
    status = success ? "Saved " + output : cancelling ? "Export cancelled" : "Export failed (see terminal)";
    if (success)
        fraction = 1;
    pid = -1;
    unlink(preset.c_str());
    unlink(progress.c_str());
}
