#pragma once
#include <array>
#include <cstdint>
#include <cstddef>

namespace jousi {
struct Parameters {
    float body = .42f;        // 0 cello, 1 violin; continuous rather than two instruments
    float pressure = .46f;    // contact force / grip
    float speed = .48f;
    float position = .45f;    // 0 sul tasto, 1 sul ponticello
    float grain = .30f;       // dry, slip-correlated friction
    float wildness = .14f;    // irregular secondary slips
    float life = .45f;
    float vibrato = .25f;
    float ensemble = .50f;   // second independent player
    float width = .72f;
    float attack = .65f;     // seconds
    float release = 1.4f;    // seconds
    float gain = .65f;
};
struct Stereo { float left{}, right{}; };

// MIDI channels are the host's responsibility. No allocation, locks or I/O after prepare.
// Call from a single audio thread. Parameters are smoothed, not atomically transferred.
class Engine {
public:
    static constexpr std::size_t polyphony = 12;
    static constexpr int minNote = 36, maxNote = 96;
    void prepare(double sampleRate, std::uint32_t seed = 0x74617275u) noexcept;
    void reset() noexcept;
    void setParameters(Parameters p) noexcept;
    void noteOn(int midi, float velocity) noexcept;
    void noteOff(int midi) noexcept;
    void allNotesOff() noexcept;
    Stereo tick() noexcept;
    void process(float* left, float* right, std::size_t frames) noexcept;
    std::size_t activeVoices() const noexcept;

private:
    static constexpr int partials = 40;
    static constexpr int delaySize = 4096;
    struct Delay {
        std::array<float,delaySize> data{};
        unsigned write{};
        float read(float d) const noexcept;
        void push(float x) noexcept;
        void clear() noexcept;
    };
    struct Player {
        Delay bridge, nut;
        std::array<float,partials> weights{}, delta{};
        std::uint32_t rng{1};
        float phase{}, bowPhase{}, vibPhase{}, drift{}, driftTarget{}, contact{}, contactTarget{};
        float slip{}, slipTarget{}, ros{}, rosTarget{}, waveBridge{}, waveNut{}, waveDC{}, noiseLow{}, noiseMid{};
        float lastSlip{}, slipPulse{}, pan{}, detune{}, f0{}, vibRate{4.6f};
        int refresh{}, activePartials{};
        void init(std::uint32_t seed, float detuneCents, float p) noexcept;
        float random() noexcept;
        float tick(float sr, float pitch, float envelope, float velocity, const Parameters&) noexcept;
        float contactModel(float sr, float pitch, float beta, float force, float bowSpeed, float rough) noexcept;
        void updateWeights(float sr, float pitch, float beta, float pressure, const Parameters&) noexcept;
    };
    struct Voice {
        std::array<Player,2> players{};
        int note{-1};
        float velocity{}, env{};
        bool held{};
        std::uint64_t age{};
    };
    std::array<Voice,polyphony> voices_{};
    Parameters targets_{}, current_{};
    float sr_{48000}, paramCoeff_{.001f};
    std::uint32_t seed_{1};
    std::uint64_t counter_{};
    float dcL_{},dcR_{};
};
} // namespace jousi
