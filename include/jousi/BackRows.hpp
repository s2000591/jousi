#pragma once
#include "Engine.hpp"
#include <algorithm>
#include <cmath>

namespace jousi {
// Six independently modulated stereo taps share one ring. No feedback.
class BackRows {
public:
    void prepare(float rate, float amount) noexcept {
        rate_ = rate;
        amount_ = target_ = clean(amount);
        write_ = 0;
        history_.fill({});
        for (int i=0; i<6; ++i) {
            taps_[i] = {};
            taps_[i].phase = 1.77f*i;
            taps_[i].lowpass = 1.f-std::exp(-6.283185f*(2600+720*i)/rate_);
        }
    }
    void setAmount(float value) noexcept { target_ = clean(value); }
    Stereo tick(Stereo input) noexcept {
        history_[write_] = input;
        if (amount_ == 0 && target_ == 0) {
            write_ = (write_+1)%capacity;
            return input;
        }
        amount_ += (target_-amount_)*(35.f/rate_);
        if (std::abs(target_-amount_)<1.e-6f) amount_=target_;
        Stereo wet{};
        for (int i=0; i<6; ++i) {
            auto& tap=taps_[i];
            if (write_%64 == 0) {
                tap.phase += (1.07f+.41f*i)*64/rate_;
                if (tap.phase>6.283185f) tap.phase-=6.283185f;
                const float goal = rate_*(.012f+.0063f*i+.0024f*std::sin(tap.phase));
                if (tap.delay==0) tap.delay=goal;
                tap.step=(goal-tap.delay)/64;
            }
            tap.delay+=tap.step;
            const int whole=int(tap.delay);
            const float fraction=tap.delay-whole;
            const Stereo a=history_[(write_+capacity-whole)%capacity];
            const Stereo b=history_[(write_+capacity-whole-1)%capacity];
            tap.state.left+=tap.lowpass*(a.left+fraction*(b.left-a.left)-tap.state.left);
            tap.state.right+=tap.lowpass*(a.right+fraction*(b.right-a.right)-tap.state.right);
            const float pan=(i-2.5f)*.24f;
            wet.left+=(1-pan)*(i%2 ? tap.state.right : tap.state.left);
            wet.right+=(1+pan)*(i%2 ? tap.state.left : tap.state.right);
        }
        write_=(write_+1)%capacity;
        const float dry=1-.55f*amount_, send=.27f*amount_;
        return {std::clamp(dry*input.left+send*wet.left,-.97f,.97f),
                std::clamp(dry*input.right+send*wet.right,-.97f,.97f)};
    }
private:
    static float clean(float x) noexcept { return std::isfinite(x) ? std::clamp(x,0.f,1.f) : 0.f; }
    struct Tap { float phase{}, delay{}, step{}, lowpass{}; Stereo state{}; };
    static constexpr int capacity=8192;
    std::array<Stereo,capacity> history_{};
    std::array<Tap,6> taps_{};
    int write_{};
    float rate_{48000}, amount_{}, target_{};
};
}
