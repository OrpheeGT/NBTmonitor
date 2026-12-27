// SPDX-License-Identifier: GPL-3.0-only
// the restart through the head unit's own diagnostic server, against a pretend server on this PC
#include "apps/dpf/reader/enet.hpp"
#include <assert.h>
#include <pthread.h>
#include <vector>

using namespace dpf_reader;

namespace {
typedef std::vector<uint8_t> Bytes;

struct Server {
    int fd;
    Bytes replies, heard;
};

// takes the request, says what it was told to and keeps whatever else it hears
void* serve(void* self) {
    Server& s = *static_cast<Server*>(self);
    const int peer = accept(s.fd, 0, 0);
    assert(peer >= 0);
    uint8_t data[64];
    assert(enetRead(peer, data, 10, 2000));
    s.heard.assign(data, data + 10);
    if (!s.replies.empty()) assert(send(peer, &s.replies[0], s.replies.size(), 0) == ssize_t(s.replies.size()));
    shutdown(peer, SHUT_WR);
    for (ssize_t got; (got = recv(peer, data, sizeof data, 0)) > 0;) s.heard.insert(s.heard.end(), data, data + got);
    close(peer);
    return 0;
}

int listener(unsigned& port) {
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in at;
    memset(&at, 0, sizeof at);
    at.sin_family = AF_INET;
    at.sin_addr.s_addr = inet_addr("127.0.0.1");
    socklen_t size = sizeof at;
    assert(fd >= 0 && !bind(fd, reinterpret_cast<sockaddr*>(&at), size) && !listen(fd, 1));
    assert(!getsockname(fd, reinterpret_cast<sockaddr*>(&at), &size));
    port = ntohs(at.sin_port);
    return fd;
}

int ask(const Bytes& replies, Bytes* heard = 0) {
    Server server;
    unsigned port = 0;
    server.fd = listener(port);
    server.replies = replies;
    pthread_t thread;
    assert(!pthread_create(&thread, 0, &serve, &server));
    FILE* log = tmpfile();
    const int result = restartOwnUnit("127.0.0.1", port, 1000, log);
    fclose(log);
    pthread_join(thread, 0);
    close(server.fd);
    if (heard) *heard = server.heard;
    return result;
}

Bytes message(uint8_t kind, const Bytes& body) {
    Bytes out = {0, 0, 0, uint8_t(body.size()), 0, kind};
    out.insert(out.end(), body.begin(), body.end());
    return out;
}

Bytes operator+(Bytes first, const Bytes& second) {
    first.insert(first.end(), second.begin(), second.end());
    return first;
}
}

int main() {
    const Bytes accepted = message(2, {0xF4, 0x63, 0x11, 0x01}) + message(1, {0x63, 0xF4, 0x51, 0x01});
    Bytes heard;
    assert(ask(accepted, &heard) == 0);
    assert((heard == Bytes{0, 0, 0, 4, 0, 1, 0xF4, 0x63, 0x11, 0x01}));
    assert(ask(message(1, {0x63, 0xF4, 0x7F, 0x11, 0x22})) == 0x22);
    assert(ask(message(1, {0x63, 0xF4, 0x7F, 0x11, 0x78}) + accepted) == 0);
    assert(ask(message(0x12, {}) + accepted, &heard) == 0);
    assert((Bytes(heard.begin() + 10, heard.end()) == Bytes{0, 0, 0, 1, 0, 0x13, 0xF4}));
    assert(ask(Bytes()) == kNoAnswer);
    unsigned port = 0;
    close(listener(port));
    assert(restartOwnUnit("127.0.0.1", port, 1000, stdout) == kNoServer);
    puts("DPF reader own server restart checks passed");
}
