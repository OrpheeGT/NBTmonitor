// SPDX-License-Identifier: GPL-3.0-only
// the restart through the head unit's own diagnostic server, in the message format the installer sends to the gateway
#ifndef APPS_DPF_READER_ENET_HPP
#define APPS_DPF_READER_ENET_HPP
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

namespace dpf_reader {
// a message is a 4-byte length, a 2-byte kind and the body; a diagnostic body starts with sender and target
enum { kEnetPort = 6801, kEnetDiagnostic = 1, kEnetAliveAsked = 0x12, kEnetAliveAnswer = 0x13, kEnetBody = 64 };
enum { kEnetTester = 0xF4, kEnetUnit = 0x63, kEnetWaitMs = 5000 };
enum { kNoServer = -1, kNoAnswer = -2 };  // beside 0 for a restart and the unit's reason, 1 to 255

inline bool enetRead(int fd, uint8_t* out, size_t size, unsigned wait_ms) {
    while (size) {
        fd_set ready;
        FD_ZERO(&ready);
        FD_SET(fd, &ready);
        timeval wait;
        wait.tv_sec = wait_ms / 1000;
        wait.tv_usec = (wait_ms % 1000) * 1000;
        if (select(fd + 1, &ready, 0, 0, &wait) <= 0) return false;
        const ssize_t got = recv(fd, out, size, 0);
        if (got <= 0) return false;
        out += got;
        size -= size_t(got);
    }
    return true;
}

// the answer to the request already sent: the acknowledgement and "are you there" come before it
inline int enetAnswer(int fd, unsigned wait_ms) {
    for (unsigned i = 0; i < 16; ++i) {
        uint8_t head[6], body[kEnetBody];
        if (!enetRead(fd, head, sizeof head, wait_ms) || head[0] || head[1] || head[2] || head[3] > sizeof body) break;
        const unsigned size = head[3], kind = (unsigned(head[4]) << 8) | head[5];
        if (!enetRead(fd, body, size, wait_ms)) break;
        if (kind == kEnetAliveAsked) {
            static const uint8_t here[] = {0, 0, 0, 1, 0, kEnetAliveAnswer, kEnetTester};
            if (send(fd, here, sizeof here, 0) != ssize_t(sizeof here)) break;
        }
        if (kind != kEnetDiagnostic || size < 4 || body[0] != kEnetUnit) continue;
        if (body[2] == 0x51 && body[3] == 0x01) return 0;
        // 0x78 asks for patience, so the next message is waited for
        if (size >= 5 && body[2] == 0x7F && body[3] == 0x11 && body[4] && body[4] != 0x78) return body[4];
    }
    return kNoAnswer;
}

// asks the server at host for a hard reset and says in the log how it went
inline int restartOwnUnit(const char* host, unsigned port, unsigned wait_ms, FILE* log) {
    static const uint8_t ask[] = {0, 0, 0, 4, 0, kEnetDiagnostic, kEnetTester, kEnetUnit, 0x11, 0x01};
    sockaddr_in to;
    memset(&to, 0, sizeof to);
    to.sin_family = AF_INET;
    to.sin_port = htons(uint16_t(port));
    to.sin_addr.s_addr = inet_addr(host);
    int result = kNoServer;
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd >= 0 && connect(fd, reinterpret_cast<const sockaddr*>(&to), sizeof to) == 0)
        result = send(fd, ask, sizeof ask, 0) == ssize_t(sizeof ask) ? enetAnswer(fd, wait_ms) : int(kNoAnswer);
    if (fd >= 0) close(fd);
    if (!result) fprintf(log, "nbt_dpf restart own server: accepted\n");
    else if (result > 0) fprintf(log, "nbt_dpf restart own server: refused nrc=%02X\n", result);
    else fprintf(log, "nbt_dpf restart own server: %s\n", result == kNoServer ? "not reachable" : "no answer");
    return result;
}
}
#endif
