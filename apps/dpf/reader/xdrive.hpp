// SPDX-License-Identifier: GPL-3.0-only
// runs a program of NBTxDrive for the page, in a reader that has not registered on MOST yet
#ifndef APPS_DPF_READER_XDRIVE_HPP
#define APPS_DPF_READER_XDRIVE_HPP
#include "apps/dpf/home.h"
#include "apps/dpf/reader/files.hpp"
#include "apps/dpf/xdrive.hpp"
#include <signal.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

namespace dpf_reader {
// kAskMs: an older request is not acted on. kWorkerMs: past the programs' own limit of 38 seconds
enum { kAskMs = 15000, kWorkerMs = 45000 };

inline bool readLine(const char* path, char (&line)[dpf::xline_bytes]) {
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return false;
    const ssize_t size = read(fd, line, sizeof line - 1);
    close(fd);
    line[size > 0 ? size : 0] = 0;
    return size > 0;
}

// a request of the page that is still fresh
inline bool xdriveAsked(long long now_ms, dpf::XAsk& ask) {
    char line[dpf::xline_bytes];
    return readLine(RAM3_DPF_XDRIVE_ASK, line) && dpf::parse_ask(line, ask) && ask.ms <= uint64_t(now_ms) &&
           uint64_t(now_ms) - ask.ms < uint64_t(kAskMs);
}

inline int waitProgram(pid_t child) {
    int status = 0;
    for (const long long until_ms = nowMs() + kWorkerMs; nowMs() < until_ms; usleep(100000))
        if (waitpid(child, &status, WNOHANG) == child) return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    kill(-child, SIGTERM);
    usleep(2000000);
    kill(-child, SIGKILL);
    waitpid(child, &status, 0);
    return -1;
}

// starts the check or the switch with its output in the log, and waits for it to end
inline int runProgram(unsigned action) {
    char path[128], word[8];
    snprintf(path, sizeof path, "%s", action == dpf::xdrive_check ? DPF_XDRIVE_CHECK : DPF_XDRIVE_SWITCH);
    snprintf(word, sizeof word, "%s", action == dpf::xdrive_on ? "enable" : "disable");
    char* args[] = {path, action == dpf::xdrive_check ? static_cast<char*>(0) : word, 0};
    char libs[] = "LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib";
    char paths[] = "PATH=/bin:/usr/bin:/boot/bin";
    char* env[] = {libs, paths, 0};
    struct inheritance inh;
    memset(&inh, 0, sizeof inh);
    inh.flags = SPAWN_SETGROUP | SPAWN_SETSIGDEF | SPAWN_SETSIGMASK;
    inh.pgroup = SPAWN_NEWPGROUP;
    sigfillset(&inh.sigdefault);
    sigemptyset(&inh.sigmask);
    const int out = open(RAM3_DPF_XDRIVE_LOG, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out < 0) return -1;
    const int fds[] = {SPAWN_FDCLOSED, out, out};
    const pid_t child = spawn(path, 3, fds, &inh, args, env);
    close(out);
    return child < 0 ? -1 : waitProgram(child);
}

inline dpf::XOutput programOutput() {
    dpf::XOutput out;
    FILE* log = fopen(RAM3_DPF_XDRIVE_LOG, "r");
    if (!log) return out;
    char line[512];
    while (fgets(line, sizeof line, log)) out.line(line);
    fclose(log);
    return out;
}

inline bool xdriveAsked(long long now_ms) {
    dpf::XAsk ask;
    return xdriveAsked(now_ms, ask);
}

// takes the page's request, runs it once and publishes how the drive stands
inline void serveXdrive() {
    dpf::XAsk ask;
    if (!xdriveAsked(nowMs(), ask) || !erase(RAM3_DPF_XDRIVE_ASK)) return;
    char line[dpf::xline_bytes];
    dpf::XState before = {0, dpf::xdrive_unknown, dpf::note_none};
    if (readLine(RAM3_DPF_XDRIVE, line)) dpf::parse_state(line, before);
    fprintf(stderr, "nbt_dpf xdrive action=%u\n", ask.action);
    const int code = runProgram(ask.action);
    dpf::XState state = dpf::xdrive_result(programOutput(), code, ask.action, before.is);
    state.ms = uint64_t(nowMs());
    fprintf(stderr, "nbt_dpf xdrive code=%d is=%u note=%u\n", code, state.is, state.note);
    replace(RAM3_DPF_XDRIVE, RAM3_DPF_XDRIVE ".new", line, dpf::format_state(line, sizeof line, state));
}
}
#endif
