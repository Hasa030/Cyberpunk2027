#pragma once

#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_image.h>

#include <string>
#include <vector>
#include <unordered_map>

#include "cp2027/game/game_state.hpp"
#include "cp2027/game/meta_save.hpp"
#include "cp2027/game/tileset.h"

namespace cp2027::core {

class SdlRenderer {
  public:
    SdlRenderer();
    ~SdlRenderer();

    bool initialize();
    bool poll_events(bool& should_quit);
    void render(const game::GameState& state, int perk_selected = 0);

  private:
    SDL_Window* window_ {};
    SDL_Renderer* renderer_ {};
    TTF_Font* font_hud_ {};
    TTF_Font* font_title_ {};
    TTF_Font* font_small_ {};

    Uint32 frame_count_ {};

    // ── Texture assets ─────────────────────────────────────────────────────
    // TilesetManager gère toutes les textures de tiles du monde
    TilesetManager tileset_;

    // IDs de tiles (utilisés dans load_all_textures et le render loop)
    enum : int {
        kTidFloor      = 0,
        kTidWall       = 1,
        kTidWallNeon   = 2,
        kTidDoor       = 3,
        kTidTerminal   = 4,
        kTidHazard     = 5,
        kTidCoverLow   = 6,
        kTidCoverHigh  = 7,
        kTidStairs     = 8,
        kTidIndoor0    = 10,   // 10-15 : 6 tiles indoor PixelLab
        kTidOutdoor0   = 20,   // 20-25 : 6 tiles outdoor PixelLab
        kTidZone0      = 30,   // 30-189: 10 zones × 16 tiles (zone n → 30+n*16)
    };

    // Cache texture pour les sprites entités (player, ennemis) — non-tiles
    std::unordered_map<std::string, SDL_Texture*> textures_;
    SDL_Texture* load_texture(const std::string& path);
    void load_all_textures();
    void free_all_textures();

    // Enemy sprites (8 directions × 6 frames: S/SE/E/NE/N/NW/W/SW × run anim)
    SDL_Texture* tex_enemy_corp_soldier_[8][6] {};
    SDL_Texture* tex_enemy_gang_banger_[8][6] {};
    SDL_Texture* tex_enemy_netrunner_[8][6] {};
    SDL_Texture* tex_enemy_cyber_psycho_[8][6] {};
    SDL_Texture* tex_enemy_corp_elite_[8][6] {};
    SDL_Texture* tex_enemy_bounty_hunter_[8][6] {};
    SDL_Texture* tex_enemy_turret_bot_[8][6] {};
    SDL_Texture* tex_enemy_sentinel_drone_[8][6] {};

    // Player sprite directions (8 directions) — idle
    SDL_Texture* tex_player_[8] {};  // S, SE, E, NE, N, NW, W, SW

    // Player running animation (8 directions × 6 frames)
    SDL_Texture* tex_player_run_[8][6] {};
    int  player_dir_ {};          // Last movement direction index (0-7)
    bool player_moving_ {};               // True when player moved this frame
    int  player_anim_frame_ {};           // Current run frame (0-5)
    Uint32 player_anim_ms_ {};            // Timestamp of last frame advance
    game::TileCoord last_player_pos_ {};  // For movement detection


    // UI Icons — PixelLab generated 32×32 pixel art
    // Perk icons (12)
    SDL_Texture* tex_icon_perk_[12] {};
    // Role icons (5): Solo, Netrunner, Techie, Fixer, Nomad
    SDL_Texture* tex_icon_role_[5] {};
    // HUD icons: 0=HP, 1=Armor, 2=Humanity
    SDL_Texture* tex_icon_hud_[3] {};

    // Pause menu state
    int pause_selected_ {0};  // 0=Resume 1=Fullscreen 2=MainMenu 3=Quit
    int meta_shop_selected_ {0};  // Currently highlighted unlock in meta shop

  public:
    // Pause menu navigation (called from Application)
    void pause_nav(int dir) {
        pause_selected_ = (pause_selected_ + dir + 4) % 4;
    }
    void meta_nav(int dir) {
        meta_shop_selected_ = (meta_shop_selected_ + dir + game::META_UNLOCK_COUNT) % game::META_UNLOCK_COUNT;
    }
    void meta_nav_reset() { meta_shop_selected_ = 0; }
    int  meta_selected() const { return meta_shop_selected_; }
    // Returns true if action was "quit"
    bool pause_confirm(game::GameState& state);

  private:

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
    void draw_pause_menu(int selected_item);
    void draw_perk_select(const game::GameState& state, int selected);

    // ── Effects ─────────────────────────────────────────────────────────────
    void draw_particles(const game::GameState& state);
    void draw_scanlines();
    void draw_rain();
    void draw_neon_border(const SDL_Rect& rect, SDL_Color color, int glow_radius = 2);
    void draw_corner_brackets(const SDL_Rect& rect, SDL_Color color, int size = 14);
    void draw_segmented_bar(int x, int y, int w, int h, int value, int max_val,
                             SDL_Color full_color, SDL_Color empty_color);
    void draw_hex_column(int x, int y, int h, int seed, Uint8 alpha);
    void draw_fog_of_war(const game::GameState& state);
    void draw_tile_lighting(int cx, int cy, int tw, int th, game::TileType type);
    void draw_zone_intro(const game::GameState& state);
    void draw_purge_countdown(const game::GameState& state);
    void draw_run_summary(const game::GameState& state);
    void draw_meta_screen(const game::GameState& state);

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
