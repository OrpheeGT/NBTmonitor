// SPDX-License-Identifier: GPL-3.0-only
// the car's parts are seen swinging: each beat brings them one step nearer to what the car says
#ifndef APPS_DPF_PAGE_OPENING_HPP
#define APPS_DPF_PAGE_OPENING_HPP
#include "apps/dpf/page/scene.hpp"

namespace dpf_page {
class Opening {
public:
    Opening() : known_(false) {
        for (unsigned i = 0; i < car_openings; ++i) step_[i] = 0;
    }
    // the next scene is drawn as the car says it, without a swing
    void rest() { known_ = false; }
    void move(Scene& scene, bool still) {
        for (unsigned i = 0; i < car_openings; ++i) {
            const int goal = scene.swung(i);
            if (!known_ || still) step_[i] = goal;
            else if (step_[i] != goal) step_[i] += step_[i] < goal ? 1 : -1;
            scene.swing[i] = step_[i];
        }
        known_ = true;
    }

private:
    int step_[car_openings];
    bool known_;
};
}
#endif
