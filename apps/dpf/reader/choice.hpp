// SPDX-License-Identifier: GPL-3.0-only
// which identifier of each value is asked: the first answer of the control unit tells the family of this car
#ifndef APPS_DPF_READER_CHOICE_HPP
#define APPS_DPF_READER_CHOICE_HPP
#include "apps/dpf/reader/table.hpp"

namespace dpf_reader {
class Choice {
public:
    Choice() : tried_(), pick_(), settled_(0), family_(0), wheels_(0) {}

    // the position among the identifiers of a value that is asked now: the car's family, then the others in turn
    unsigned index(const Spec& spec, unsigned metric) const {
        const unsigned count = spec.choices();
        if (!count) return 0;
        const unsigned first = wheel(metric) ? wheels_ : family(metric) ? family_ : 0;
        return (settled_ & dpf::bit(metric)) ? pick_[metric] : (first + tried_[metric]) % count;
    }

    // the unit refused it: true when another identifier of the value is left to ask
    bool refuse(const Spec& spec, unsigned metric) {
        if ((settled_ & dpf::bit(metric)) || tried_[metric] + 1 >= spec.choices()) return false;
        ++tried_[metric];
        return true;
    }

    // the unit answered it: the value keeps this identifier and the values not yet answered start from the same one
    void answer(const Spec& spec, unsigned metric) {
        pick_[metric] = index(spec, metric);
        settled_ |= dpf::bit(metric);
        if (wheel(metric)) wheels_ = pick_[metric];
        else if (spec.choices() > 1 && family(metric)) family_ = pick_[metric];
    }

    // nothing came back for a wheel: until one has answered, the other unit that may keep the pressures is next
    void silent(unsigned metric) {
        if (wheel(metric) && !(settled_ & dpf::tyre_metrics)) wheels_ ^= 1;
    }

    // values that were given up are asked again, under each of their identifiers
    void retry(dpf::mask_t mask) {
        for (unsigned i = 0; i < dpf::metric_count; ++i)
            if (mask & dpf::bit(i)) tried_[i] = 0;
    }

private:
    // the other identifiers of the battery charge and of the engine load (in the oil target's place) are not one for
    // each family, so their answers tell nothing about it
    static bool family(unsigned metric) { return metric != dpf::battery_soc && metric != dpf::oil_target; }
    // the four wheel blocks are in one unit, whatever the engine's family
    static bool wheel(unsigned metric) { return (dpf::tyre_metrics & dpf::bit(metric)) != 0; }

    unsigned tried_[dpf::metric_count], pick_[dpf::metric_count];
    dpf::mask_t settled_;
    unsigned family_, wheels_;  // wheels_: 0 the tyre pressure unit, 1 the stability control
};
}
#endif
