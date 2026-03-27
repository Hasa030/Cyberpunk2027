#pragma once

#include "cp2027/game/game_state.hpp"

namespace cp2027::core {

class SdlRenderer;

class Application {
  public:
    Application();
    ~Application();
    void run();

  private:
    game::GameState game_state_;
    SdlRenderer* renderer_ {};
};

}  // namespace cp2027::core
