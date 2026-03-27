#pragma once

#include <SDL.h>
#include <SDL_ttf.h>

#include <string>
#include <vector>

#include "cp2027/game/game_state.hpp"

namespace cp2027::core {

class SdlRenderer {
  public:
    SdlRenderer();
    ~SdlRenderer();

    bool initialize();
    bool poll_events(bool& should_quit);
    void render(const game::GameState& state);

  private:
    SDL_Window* window_ {};
    SDL_Renderer* renderer_ {};
    TTF_Font* font_hud_ {};
    TTF_Font* font_title_ {};
    TTF_Font* font_small_ {};

    Uint32 frame_count_ {};

    // Camera (follows player)
    float cam_x_ {};
    float cam_y_ {};
    float cam_target_x_ {};
    float cam_target_y_ {};

    // Screen shake
    float shake_x_ {};
    float shake_y_ {};
    float shake_intensity_ {};

    // ── Drawing primitives ──────────────────────────────────────────────────
    void draw_tile_outline(int cx, int ty, int tw, int th);
    void fill_tile(int cx, int ty, int tw, int th, SDL_Color color);

    // 2.5D wall extrusion
    void fill_tile_extruded(int cx, int ty, int tw, int th, int wall_h,
                             SDL_Color top, SDL_Color left_face, SDL_Color right_face);

    void draw_entity_marker(int cx, int cy, int radius, SDL_Color color);
    void draw_pickup_marker(int cx, int cy, game::PickupType type);

    // Entity silhouettes (2.5D sprite-like shapes)
    void draw_player_sprite(int cx, int cy, const game::Player& player);
    void draw_enemy_sprite(int cx, int cy, const game::Enemy& enemy);
    void draw_shadow(int cx, int cy, int w, int h);

    // ── Projectiles ─────────────────────────────────────────────────────────
    void draw_projectiles(const game::GameState& state);

    // ── UI panels ───────────────────────────────────────────────────────────
    void draw_title_screen();
    void draw_role_select(const game::GameState& state);
    void draw_hud_panel(const game::GameState& state);
    void draw_stats_panel(const game::GameState& state);
    void draw_end_state_overlay(const game::GameState& state);
    void draw_minimap(const game::GameState& state);
    void draw_controls_legend(const game::GameState& state);

    // ── Effects ─────────────────────────────────────────────────────────────
    void draw_particles(const game::GameState& state);
    void draw_scanlines();
    void draw_rain();
    void draw_neon_border(const SDL_Rect& rect, SDL_Color color, int glow_radius = 2);
    void draw_fog_of_war(const game::GameState& state);
    void draw_tile_lighting(int cx, int cy, int tw, int th, game::TileType type);

    // ── Text ────────────────────────────────────────────────────────────────
    void render_text(const std::string& text, int x, int y, SDL_Color color, TTF_Font* font);
    void render_text_centered(const std::string& text, int y, SDL_Color color, TTF_Font* font);
    int text_width(const std::string& text, TTF_Font* font);

    // ── Camera helpers ──────────────────────────────────────────────────────
    void update_camera(const game::GameState& state);
    int world_to_screen_x(int wx) const;
    int world_to_screen_y(int wy) const;
};

}  // namespace cp2027::core
