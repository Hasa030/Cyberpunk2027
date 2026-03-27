#include "cp2027/rpg/cyberware.hpp"

namespace cp2027::rpg {

CyberpsychosisState get_cyberpsychosis_state(int16_t humanity, int16_t max_humanity) {
    if (max_humanity <= 0) return CyberpsychosisState::Stable;
    float ratio = static_cast<float>(humanity) / max_humanity;
    if (ratio > 0.6f) return CyberpsychosisState::Stable;
    if (ratio > 0.4f) return CyberpsychosisState::Stressed;
    if (ratio > 0.2f) return CyberpsychosisState::Unstable;
    if (ratio > 0.05f) return CyberpsychosisState::Borderline;
    return CyberpsychosisState::Cyberpsycho;
}

}  // namespace cp2027::rpg
