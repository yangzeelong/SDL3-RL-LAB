#ifndef GAME2D_ENGINE_FIXEDTIMESTEP_HPP_
#define GAME2D_ENGINE_FIXEDTIMESTEP_HPP_

#include <cmath>

namespace game2d {

// Fixed-step accumulator for a deterministic simulation loop.
// Time is accumulated in double precision; each Advance consumes whole steps and keeps the
// remaining fraction for the next call. Elapsed time beyond the per-frame step budget is dropped
// so a slow frame never builds a catch-up debt.
class FixedTimestep {
public:
    static constexpr double kDefaultStepSeconds = 1.0 / 120.0;
    static constexpr int kDefaultMaxStepsPerFrame = 8;

    // Non-finite or non-positive stepSeconds falls back to kDefaultStepSeconds.
    // Non-positive maxStepsPerFrame falls back to kDefaultMaxStepsPerFrame.
    explicit FixedTimestep(double stepSeconds = kDefaultStepSeconds,
                           int maxStepsPerFrame = kDefaultMaxStepsPerFrame)
        : m_stepSeconds(IsValidStep(stepSeconds) ? stepSeconds : kDefaultStepSeconds),
          m_maxStepsPerFrame(maxStepsPerFrame > 0 ? maxStepsPerFrame : kDefaultMaxStepsPerFrame) {}

    // Advances by elapsedSeconds and returns the number of whole steps to run (0..maxStepsPerFrame).
    // Non-finite or non-positive elapsed values return 0 and leave the accumulator unchanged.
    // elapsedSeconds is clamped to stepSeconds * maxStepsPerFrame before it is added, so the
    // accumulator always stays in [0, stepSeconds).
    int Advance(double elapsedSeconds) {
        if (!std::isfinite(elapsedSeconds) || elapsedSeconds <= 0.0) {
            return 0;
        }

        const double maxElapsedSeconds = m_stepSeconds * static_cast<double>(m_maxStepsPerFrame);
        if (elapsedSeconds > maxElapsedSeconds) {
            elapsedSeconds = maxElapsedSeconds;
        }
        m_accumulatedSeconds += elapsedSeconds;

        int steps = 0;
        while (steps < m_maxStepsPerFrame && m_accumulatedSeconds >= m_stepSeconds) {
            m_accumulatedSeconds -= m_stepSeconds;
            ++steps;
        }

        // Floating-point rounding at the step boundary must not leave a full step or negative time behind.
        if (!(m_accumulatedSeconds > 0.0)) {
            m_accumulatedSeconds = 0.0;
        } else if (m_accumulatedSeconds >= m_stepSeconds) {
            m_accumulatedSeconds = std::nextafter(m_stepSeconds, 0.0);
        }
        return steps;
    }

    void Reset() { m_accumulatedSeconds = 0.0; }

    double GetStepSeconds() const { return m_stepSeconds; }
    double GetAccumulatedSeconds() const { return m_accumulatedSeconds; }
    double GetAlpha() const { return m_accumulatedSeconds / m_stepSeconds; }
    int GetMaxStepsPerFrame() const { return m_maxStepsPerFrame; }

private:
    static bool IsValidStep(double stepSeconds) { return std::isfinite(stepSeconds) && stepSeconds > 0.0; }

    double m_stepSeconds = kDefaultStepSeconds;
    double m_accumulatedSeconds = 0.0;
    int m_maxStepsPerFrame = kDefaultMaxStepsPerFrame;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_FIXEDTIMESTEP_HPP_
