// SPDX-License-Identifier: GPL-3.0-only
// what goes on while the page is hidden: the steps of the screen's watch and the popup it asks for
#ifndef PLATFORM_SPORT_PAGE_WATCHING_HPP
#define PLATFORM_SPORT_PAGE_WATCHING_HPP
#include "platform/idrive/popup.hpp"
#include "platform/idrive/wakeup.hpp"

namespace sport_page {
class Page;
struct Message;

class Watching : public bmw::Runnable {
public:
    explicit Watching(Page&);
    // the first step comes when the head unit has had time to start
    void start();
    // a choice of the settings has just begun the watch
    void chosen();
    void close() { clock_.close(); }
    void run();
    // brings the popup up, nothing without a message
    void show(const Message*);

private:
    static void due(void*, unsigned);
    static bool hear(void*, const bmw::BasicString<unsigned short>&);
    void listen();

    Page& page_;
    page_runtime::Popup popup_;
    page_runtime::Wakeup clock_;
    bool listening_;
    int rpm_;  // the engine's speed as the car said it last
};
}
#endif
