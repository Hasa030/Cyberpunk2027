#include "cp2027/core/application.hpp"
#include "cp2027/core/sdl_renderer.hpp"

#include <SDL.h>
#include <cstdlib>
#include <ctime>
#include <iostream>

namespace cp2027::core {

Application::Application() : renderer_(new SdlRenderer()) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
}

Application::~Application() {
    delete renderer_;
}

void Application::run() {
    std::cout << "Cyberpunk 2027 — beta 0.11 (Roguelike: Perks + Boss Scaling + Z-Order)\n";
    std::cout << "Fullscreen F11 | ESC Pause | TAB Switch Weapon | SPACE Attack\n";

    if (!renderer_->initialize()) {
        std::cerr << "Renderer init failed, falling back to log mode\n";
        game_state_.start_game();
        game_state_.tick();
        return;
    }

    bool should_quit = false;
    constexpr Uint32 kMoveDelay = 120;
    Uint32 last_move = 0;
    bool enter_was = false, r_was = false, tab_was = false;
    int perk_selected = 0;  // 0-2 for perk choice navigation

    while (!should_quit) {
        renderer_->poll_events(should_quit);
        const Uint8* kb = SDL_GetKeyboardState(nullptr);

        if (kb[SDL_SCANCODE_ESCAPE]) {
            if (game_state_.phase() == game::GamePhase::RoleSelect) {
                game_state_ = game::GameState();
                enter_was = true;
                SDL_Delay(16);
                renderer_->render(game_state_, 0);
                continue;
            } else if (game_state_.phase() == game::GamePhase::Running
                    || game_state_.phase() == game::GamePhase::Combat) {
                game_state_.pause();
            } else if (game_state_.phase() == game::GamePhase::Paused) {
                game_state_.resume();
            } else {
                should_quit = true;
            }
        }

        bool enter_down = kb[SDL_SCANCODE_RETURN] || kb[SDL_SCANCODE_KP_ENTER];
        bool r_down = kb[SDL_SCANCODE_R];
        bool tab_down = kb[SDL_SCANCODE_TAB];

        // ── PAUSE MENU ──────────────────────────────────────────────────────
        if (game_state_.phase() == game::GamePhase::Paused) {
            if (kb[SDL_SCANCODE_UP] || kb[SDL_SCANCODE_W]) {
                if (!enter_was) { renderer_->pause_nav(-1); enter_was = true; }
            } else if (kb[SDL_SCANCODE_DOWN] || kb[SDL_SCANCODE_S]) {
                if (!enter_was) { renderer_->pause_nav(1); enter_was = true; }
            } else {
                enter_was = false;
            }
            if ((kb[SDL_SCANCODE_RETURN] || kb[SDL_SCANCODE_KP_ENTER]) && !r_was) {
                if (renderer_->pause_confirm(game_state_))
                    should_quit = true;
            }
            r_was = kb[SDL_SCANCODE_RETURN] || kb[SDL_SCANCODE_KP_ENTER];
            renderer_->render(game_state_, 0);
            SDL_Delay(16);
            continue;
        }

        // ── MENU ────────────────────────────────────────────────────────────
        if (game_state_.phase() == game::GamePhase::Menu) {
            if ((enter_down || kb[SDL_SCANCODE_SPACE]) && !enter_was) {
                game_state_.enter_role_select();
            } else if (kb[SDL_SCANCODE_M] && !enter_was) {
                game_state_.enter_meta_screen();
                renderer_->meta_nav_reset();
                enter_was = true;
            }
            if (!enter_down && !kb[SDL_SCANCODE_M]) enter_was = false;
            renderer_->render(game_state_, 0);
            SDL_Delay(16);
            continue;
        }

        // ── ROLE SELECT ──────────────────────────────────────────────────────
        if (game_state_.phase() == game::GamePhase::RoleSelect) {
            if (kb[SDL_SCANCODE_LEFT] || kb[SDL_SCANCODE_A]) {
                if (!enter_was) { game_state_.cycle_role(-1); enter_was = true; }
            } else if (kb[SDL_SCANCODE_RIGHT] || kb[SDL_SCANCODE_D]) {
                if (!enter_was) { game_state_.cycle_role(1); enter_was = true; }
            } else {
                enter_was = false;
            }

            if (enter_down && !r_was) {
                game_state_.start_game();
            }
            r_was = enter_down;
            renderer_->render(game_state_, 0);
            SDL_Delay(16);
            continue;
        }

        // ── VICTORY ──────────────────────────────────────────────────────────
        if (game_state_.phase() == game::GamePhase::Victory) {
            if (enter_down && !enter_was) {
                game_state_.next_level();
            }
            enter_was = enter_down;
            renderer_->render(game_state_, 0);
            SDL_Delay(16);
            continue;
        }

        // ── DEFEAT ───────────────────────────────────────────────────────────
        if (game_state_.phase() == game::GamePhase::Defeat) {
            if ((r_down && !r_was) || (enter_down && !enter_was)) {
                game_state_.go_to_run_summary();
            }
            r_was = r_down;
            enter_was = enter_down;
            renderer_->render(game_state_, 0);
            SDL_Delay(16);
            continue;
        }

        // ── RUN SUMMARY ───────────────────────────────────────────────────
        if (game_state_.phase() == game::GamePhase::RunSummary) {
            if (kb[SDL_SCANCODE_M] && !enter_was) {
                game_state_.enter_meta_screen();
                renderer_->meta_nav_reset();
                enter_was = true;
            } else if (enter_down && !r_was) {
                game_state_.restart();
            } else if (!kb[SDL_SCANCODE_M] && !enter_down) {
                enter_was = false;
            }
            r_was = enter_down;
            renderer_->render(game_state_, 0);
            SDL_Delay(16);
            continue;
        }

        // ── META SCREEN ────────────────────────────────────────────────────
        if (game_state_.phase() == game::GamePhase::MetaScreen) {
            if (kb[SDL_SCANCODE_UP] || kb[SDL_SCANCODE_W]) {
                if (!enter_was) { renderer_->meta_nav(-1); enter_was = true; }
            } else if (kb[SDL_SCANCODE_DOWN] || kb[SDL_SCANCODE_S]) {
                if (!enter_was) { renderer_->meta_nav(1); enter_was = true; }
            } else if (kb[SDL_SCANCODE_LEFT] || kb[SDL_SCANCODE_A]) {
                if (!enter_was) { renderer_->meta_nav(-3); enter_was = true; }
            } else if (kb[SDL_SCANCODE_RIGHT] || kb[SDL_SCANCODE_D]) {
                if (!enter_was) { renderer_->meta_nav(3); enter_was = true; }
            } else {
                enter_was = false;
            }
            if (enter_down && !r_was) {
                game_state_.buy_meta_unlock(renderer_->meta_selected());
            }
            if (kb[SDL_SCANCODE_ESCAPE]) {
                game_state_.enter_run_summary();
                enter_was = true;
            }
            r_was = enter_down;
            renderer_->render(game_state_, 0);
            SDL_Delay(16);
            continue;
        }

        // ── LEVEL UP / PERK SELECTION ──────────────────────────────────────
        if (game_state_.phase() == game::GamePhase::LevelUp) {
            // Arrow keys navigate, 1/2/3 direct pick, Enter confirms
            if ((kb[SDL_SCANCODE_LEFT] || kb[SDL_SCANCODE_A] || kb[SDL_SCANCODE_UP] || kb[SDL_SCANCODE_W]) && !enter_was) {
                perk_selected = (perk_selected + 2) % 3;
                enter_was = true;
            } else if ((kb[SDL_SCANCODE_RIGHT] || kb[SDL_SCANCODE_D] || kb[SDL_SCANCODE_DOWN] || kb[SDL_SCANCODE_S]) && !enter_was) {
                perk_selected = (perk_selected + 1) % 3;
                enter_was = true;
            } else if (!kb[SDL_SCANCODE_LEFT] && !kb[SDL_SCANCODE_A] && !kb[SDL_SCANCODE_RIGHT] && !kb[SDL_SCANCODE_D]
                    && !kb[SDL_SCANCODE_UP] && !kb[SDL_SCANCODE_W] && !kb[SDL_SCANCODE_DOWN] && !kb[SDL_SCANCODE_S]) {
                enter_was = false;
            }
            if (kb[SDL_SCANCODE_1]) { game_state_.select_perk(0); perk_selected = 0; }
            if (kb[SDL_SCANCODE_2]) { game_state_.select_perk(1); perk_selected = 0; }
            if (kb[SDL_SCANCODE_3]) { game_state_.select_perk(2); perk_selected = 0; }
            if (enter_down && !r_was) { game_state_.select_perk(perk_selected); perk_selected = 0; }
            r_was = enter_down;
            renderer_->render(game_state_, perk_selected);
            SDL_Delay(16);
            continue;
        }

        // ── RUNNING ──────────────────────────────────────────────────────────
        enter_was = enter_down;
        r_was = r_down;

        // Tab: switch weapon (one-shot)
        if (tab_down && !tab_was) {
            game_state_.switch_weapon();
        }
        tab_was = tab_down;

        // Movement
        Uint32 now = SDL_GetTicks();
        if (now - last_move >= kMoveDelay) {
            bool moved = false;
            if (kb[SDL_SCANCODE_W] || kb[SDL_SCANCODE_UP]) {
                game_state_.move_player(0, -1); moved = true;
            } else if (kb[SDL_SCANCODE_S] || kb[SDL_SCANCODE_DOWN]) {
                game_state_.move_player(0, 1); moved = true;
            } else if (kb[SDL_SCANCODE_A] || kb[SDL_SCANCODE_LEFT]) {
                game_state_.move_player(-1, 0); moved = true;
            } else if (kb[SDL_SCANCODE_D] || kb[SDL_SCANCODE_RIGHT]) {
                game_state_.move_player(1, 0); moved = true;
            }
            if (moved) last_move = now;
        }

        // Attack
        if (kb[SDL_SCANCODE_SPACE]) {
            game_state_.player_attack();
        }

        game_state_.tick();
        renderer_->render(game_state_, 0);
        SDL_Delay(16);
    }
}

}  // namespace cp2027::core
