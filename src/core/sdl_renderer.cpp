#include "cp2027/core/sdl_renderer.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>

#include <SDL_image.h>

#include "cp2027/game/isometric.hpp"
#include "cp2027/rpg/cyberware.hpp"

namespace cp2027::core {

namespace {

constexpr int kW  = 1280;
constexpr int kH = 720;
constexpr int kTW    = 128;   // Diablo-like zoom: wide isometric tiles
constexpr int kTH   = 64;    // Half width for iso diamond
constexpr int kWallHeight = 80; // Tall 2.5D walls — real dungeon depth

// Cyberpunk palette
constexpr SDL_Color kBg           = {5, 7, 15, 255};
constexpr SDL_Color kFloor        = {12, 28, 42, 255};
constexpr SDL_Color kFloorLine    = {18, 44, 62, 255};
constexpr SDL_Color kWallTop      = {70, 22, 35, 255};
constexpr SDL_Color kWallLeft     = {45, 14, 22, 255};
constexpr SDL_Color kWallRight    = {55, 18, 28, 255};
constexpr SDL_Color kWallLine     = {110, 35, 50, 255};
constexpr SDL_Color kExtraction   = {10, 80, 65, 255};
constexpr SDL_Color kExtrLine     = {0, 200, 140, 255};
constexpr SDL_Color kTerminal     = {20, 50, 70, 255};
constexpr SDL_Color kTermLine     = {0, 180, 255, 255};
constexpr SDL_Color kHazard       = {40, 20, 60, 255};
constexpr SDL_Color kHazardLine   = {140, 80, 255, 255};
constexpr SDL_Color kCoverLow     = {30, 35, 25, 255};
constexpr SDL_Color kCoverLine    = {80, 100, 60, 255};
constexpr SDL_Color kDoor         = {50, 40, 20, 255};
constexpr SDL_Color kDoorLine     = {180, 140, 50, 255};
constexpr SDL_Color kVent         = {15, 15, 30, 255};
constexpr SDL_Color kVentLine     = {60, 60, 120, 255};

constexpr SDL_Color kPlayer       = {0, 230, 180, 255};
constexpr SDL_Color kEnemy        = {220, 55, 55, 255};
constexpr SDL_Color kEnemyAlert   = {255, 100, 30, 255};

constexpr SDL_Color kNeonCyan     = {0, 240, 255, 255};
constexpr SDL_Color kNeonMagenta  = {255, 0, 180, 255};
constexpr SDL_Color kNeonOrange   = {255, 110, 0, 255};
constexpr SDL_Color kNeonGreen    = {0, 255, 100, 255};
constexpr SDL_Color kTextDim      = {130, 140, 160, 255};
constexpr SDL_Color kTextWhite    = {220, 225, 235, 255};
constexpr SDL_Color kPanelBg      = {4, 5, 12, 210};

constexpr SDL_Color kPickupWeapon    = {255, 80, 40, 255};
constexpr SDL_Color kPickupCyber     = {200, 0, 255, 255};
constexpr SDL_Color kPickupCredits   = {255, 200, 0, 255};
constexpr SDL_Color kPickupAmmo      = {180, 180, 180, 255};
constexpr SDL_Color kPickupHealth    = {0, 220, 80, 255};

constexpr const char* kFontPaths[] = {
    // Bundled with project (works everywhere)
    "assets/fonts/DejaVuSansMono.ttf",
    // Linux paths
    "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
    "/usr/share/fonts/dejavu/DejaVuSansMono.ttf",
    // Windows paths
    "C:/Windows/Fonts/DejaVuSansMono.ttf",
    "C:/Windows/Fonts/consola.ttf",       // Consolas fallback
    "C:/Windows/Fonts/cour.ttf",          // Courier New fallback
    // macOS
    "/Library/Fonts/DejaVuSansMono.ttf",
};
constexpr const char* kFontBoldPaths[] = {
    // Bundled with project
    "assets/fonts/DejaVuSansMono-Bold.ttf",
    // Linux paths
    "/usr/share/fonts/TTF/DejaVuSansMono-Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
    "/usr/share/fonts/dejavu/DejaVuSansMono-Bold.ttf",
    // Windows paths
    "C:/Windows/Fonts/DejaVuSansMono-Bold.ttf",
    "C:/Windows/Fonts/consolab.ttf",      // Consolas Bold fallback
    "C:/Windows/Fonts/courbd.ttf",        // Courier New Bold fallback
    // macOS
    "/Library/Fonts/DejaVuSansMono-Bold.ttf",
};

TTF_Font* try_load_font(const char* const paths[], int count, int size) {
    for (int i = 0; i < count; ++i) {
        TTF_Font* f = TTF_OpenFont(paths[i], size);
        if (f) return f;
    }
    return nullptr;
}

}  // namespace

SdlRenderer::SdlRenderer() = default;

SDL_Texture* SdlRenderer::load_texture(const std::string& path) {
    auto it = textures_.find(path);
    if (it != textures_.end()) return it->second;

    SDL_Surface* surf = IMG_Load(path.c_str());
    if (!surf) {
        std::cerr << "Failed to load texture: " << path << " — " << IMG_GetError() << "\n";
        return nullptr;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, surf);
    SDL_FreeSurface(surf);
    if (tex) textures_[path] = tex;
    return tex;
}

void SdlRenderer::load_all_textures() {
    // ── Tiles du monde via TilesetManager ────────────────────────────────────
    // Murs : uniquement les tiles cyber (pas de chatgpt pour les blocs)
    tileset_.load_single(renderer_, "assets/tiles/cyber-concrete-block-neon.png", kTidWall);
    tileset_.set_flags(kTidWall,    TILE_BLOCKER);
    tileset_.load_single(renderer_, "assets/tiles/cyber-wall-neon-sign.png",      kTidWallNeon);
    tileset_.set_flags(kTidWallNeon, TILE_BLOCKER);
    // Hazard uniquement (holo-grid = cyberpunk OK)
    tileset_.load_single(renderer_, "assets/tiles/cyber-floor-holo-grid.png",     kTidHazard);
    tileset_.set_flags(kTidHazard,  TILE_ANIMATED, 0, 4, 120);
    // Cover, Door, Terminal, Stairs, Vent : PAS de texture → rendu procédural cyberpunk

    // Tiles de sol PixelLab — indoor uniquement (outdoor = aspect bois, hors-sujet)
    for (int i = 0; i < 6; ++i) {
        tileset_.load_single(renderer_,
            "assets/tiles/pixellab/indoor/tile_" + std::to_string(i) + ".png",
            kTidIndoor0 + i);
    }

    // Enemy sprites: S, SE, E, NE, N, NW, W, SW — 8 dirs × 6 run frames
    const char* dir_names[] = {
        "south", "south-east", "east", "north-east",
        "north", "north-west", "west", "south-west"
    };
    const struct { const char* folder; SDL_Texture* (*arr)[6]; } enemy_sets[] = {
        { "assets/sprites/enemies/corp-soldier",   tex_enemy_corp_soldier_   },
        { "assets/sprites/enemies/gang-banger",    tex_enemy_gang_banger_    },
        { "assets/sprites/enemies/netrunner",      tex_enemy_netrunner_      },
        { "assets/sprites/enemies/cyber-psycho",   tex_enemy_cyber_psycho_   },
        { "assets/sprites/enemies/corp-elite",     tex_enemy_corp_elite_     },
        { "assets/sprites/enemies/bounty-hunter",  tex_enemy_bounty_hunter_  },
        { "assets/sprites/enemies/turret-bot",     tex_enemy_turret_bot_     },
        { "assets/sprites/enemies/sentinel-drone", tex_enemy_sentinel_drone_ },
    };
    for (const auto& es : enemy_sets) {
        for (int d = 0; d < 8; ++d) {
            for (int f = 0; f < 6; ++f) {
                std::string p = std::string(es.folder) + "/run/" + dir_names[d]
                              + "/frame_" + std::to_string(f) + ".png";
                es.arr[d][f] = load_texture(p);
            }
        }
    }

    // Zone tilesets — 10 zones × 16 tiles each
    static const char* zone_dirs[] = {
        "tileset_01_street",    "tileset_02_slum",        "tileset_03_corp_lobby",
        "tileset_04_corp_office","tileset_05_serverfarm",  "tileset_06_sewer",
        "tileset_07_military",  "tileset_08_biolab",      "tileset_09_deepgrid",
        "tileset_10_core",
    };
    for (int z = 0; z < 10; ++z) {
        for (int t = 0; t < 16; ++t) {
            std::string p = "assets/tiles/pixellab/" + std::string(zone_dirs[z])
                          + "/tile_" + std::to_string(t) + ".png";
            tileset_.load_single(renderer_, p, kTidZone0 + z * 16 + t);
        }
    }

    // Player idle sprites (8 directions)
    for (int i = 0; i < 8; ++i) {
        std::string path = "assets/sprites/player/" + std::string(dir_names[i]) + ".png";
        tex_player_[i] = load_texture(path);
    }

    // Player running animation (8 directions × 6 frames)
    for (int i = 0; i < 8; ++i) {
        for (int f = 0; f < 6; ++f) {
            std::string path = "assets/sprites/player/run/" + std::string(dir_names[i])
                               + "/frame_" + std::to_string(f) + ".png";
            tex_player_run_[i][f] = load_texture(path);
        }
    }

    std::cout << "Loaded " << textures_.size() << " textures.\n";
}

void SdlRenderer::free_all_textures() {
    // Sprites entités (player, ennemis)
    for (auto& [path, tex] : textures_)
        if (tex) SDL_DestroyTexture(tex);
    textures_.clear();
    // Tiles du monde
    tileset_.clear();
}

SdlRenderer::~SdlRenderer() {
    free_all_textures();
    if (font_hud_) TTF_CloseFont(font_hud_);
    if (font_title_) TTF_CloseFont(font_title_);
    if (font_small_) TTF_CloseFont(font_small_);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    IMG_Quit();
    TTF_Quit();
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool SdlRenderer::initialize() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return false;
    if (TTF_Init() != 0) return false;
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        std::cerr << "SDL_image PNG init failed: " << IMG_GetError() << "\n";
        return false;
    }

    constexpr int nFont = sizeof(kFontPaths) / sizeof(kFontPaths[0]);
    constexpr int nBold = sizeof(kFontBoldPaths) / sizeof(kFontBoldPaths[0]);
    font_hud_   = try_load_font(kFontPaths, nFont, 13);
    font_title_ = try_load_font(kFontBoldPaths, nBold, 19);
    font_small_ = try_load_font(kFontPaths, nFont, 11);

    window_ = SDL_CreateWindow("CYBERPUNK 2027 — beta 0.11",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        kW, kH,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (!window_) return false;

    renderer_ = SDL_CreateRenderer(window_, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) return false;

    // Rendu logique fixe 1280x720, upscalé automatiquement à la résolution réelle
    SDL_RenderSetLogicalSize(renderer_, kW, kH);
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

    load_all_textures();

    return true;
}

bool SdlRenderer::poll_events(bool& should_quit) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            should_quit = true;
        } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_F11) {
            // Toggle fullscreen
            Uint32 flags = SDL_GetWindowFlags(window_);
            bool is_fs = (flags & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
            SDL_SetWindowFullscreen(window_, is_fs ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
        }
    }
    return true;
}

// ============================================================================
// CAMERA
// ============================================================================

void SdlRenderer::update_camera(const game::GameState& state) {
    auto sc = game::grid_to_isometric(state.player().position, {kTW, kTH});
    cam_target_x_ = static_cast<float>(sc.x);
    cam_target_y_ = static_cast<float>(sc.y);

    // Smooth lerp
    cam_x_ += (cam_target_x_ - cam_x_) * 0.12f;
    cam_y_ += (cam_target_y_ - cam_y_) * 0.12f;

    // Screen shake
    float shake = state.screen_shake();
    if (shake > 0.5f) {
        shake_x_ = (std::rand() % 100 - 50) / 50.0f * shake;
        shake_y_ = (std::rand() % 100 - 50) / 50.0f * shake;
    } else {
        shake_x_ = shake_y_ = 0;
    }
}

int SdlRenderer::world_to_screen_x(int wx) const {
    return static_cast<int>(kW / 2 - cam_x_ + wx + shake_x_);
}

int SdlRenderer::world_to_screen_y(int wy) const {
    return static_cast<int>(kH / 2 - cam_y_ + wy - 100 + shake_y_);
}

// ============================================================================
// TEXT
// ============================================================================

void SdlRenderer::render_text(const std::string& text, int x, int y,
                               SDL_Color color, TTF_Font* font) {
    if (!font || text.empty()) return;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, surf);
    if (tex) {
        SDL_Rect dst {x, y, surf->w, surf->h};
        SDL_RenderCopy(renderer_, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

int SdlRenderer::text_width(const std::string& text, TTF_Font* font) {
    if (!font || text.empty()) return 0;
    int w = 0, h = 0;
    TTF_SizeUTF8(font, text.c_str(), &w, &h);
    return w;
}

void SdlRenderer::render_text_centered(const std::string& text, int y,
                                        SDL_Color color, TTF_Font* font) {
    render_text(text, (kW - text_width(text, font)) / 2, y, color, font);
}

// ============================================================================
// 2.5D TILE DRAWING
// ============================================================================

void SdlRenderer::draw_tile_outline(int cx, int ty, int tw, int th) {
    int hw = tw / 2, hh = th / 2;
    SDL_RenderDrawLine(renderer_, cx, ty, cx + hw, ty + hh);
    SDL_RenderDrawLine(renderer_, cx + hw, ty + hh, cx, ty + th);
    SDL_RenderDrawLine(renderer_, cx, ty + th, cx - hw, ty + hh);
    SDL_RenderDrawLine(renderer_, cx - hw, ty + hh, cx, ty);
}

void SdlRenderer::fill_tile(int cx, int ty, int tw, int th, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
    int hw = tw / 2, hh = th / 2;
    for (int row = 0; row <= th; ++row) {
        int mir = row <= hh ? row : th - row;
        int span = (hw * mir) / hh;
        SDL_RenderDrawLine(renderer_, cx - span, ty + row, cx + span, ty + row);
    }
}

void SdlRenderer::fill_tile_extruded(int cx, int ty, int tw, int th, int wall_h,
                                      SDL_Color top, SDL_Color left_face, SDL_Color right_face) {
    int hw = tw / 2, hh = th / 2;

    // Left face (parallelogram)
    SDL_SetRenderDrawColor(renderer_, left_face.r, left_face.g, left_face.b, left_face.a);
    for (int row = 0; row < wall_h; ++row) {
        int y_top = ty + hh + row;
        // Left edge from bottom-left of diamond going down
        SDL_RenderDrawLine(renderer_, cx - hw, y_top, cx, y_top + hh);
    }

    // Right face (parallelogram)
    SDL_SetRenderDrawColor(renderer_, right_face.r, right_face.g, right_face.b, right_face.a);
    for (int row = 0; row < wall_h; ++row) {
        int y_top = ty + hh + row;
        SDL_RenderDrawLine(renderer_, cx, y_top + hh, cx + hw, y_top);
    }

    // Top face (diamond) drawn last, shifted up by wall_h
    fill_tile(cx, ty, tw, th, top);
}

// ============================================================================
// ENTITY SPRITES (2.5D silhouettes instead of circles)
// ============================================================================

void SdlRenderer::draw_shadow(int cx, int cy, int w, int h) {
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 60);
    // Elliptical shadow
    for (int dy = -h/2; dy <= h/2; ++dy) {
        float ratio = 1.0f - (static_cast<float>(dy * dy) / (h * h / 4.0f));
        if (ratio < 0) continue;
        int span = static_cast<int>(w / 2.0f * std::sqrt(ratio));
        SDL_RenderDrawLine(renderer_, cx - span, cy + dy, cx + span, cy + dy);
    }
}

void SdlRenderer::draw_player_sprite(int cx, int cy, const game::Player& player) {
    // Shadow
    draw_shadow(cx, cy + 8, 16, 6);

    // Body (trapezoid shape - wider at shoulders)
    SDL_SetRenderDrawColor(renderer_, 0, 180, 140, 255);
    for (int y = -18; y <= 0; ++y) {
        float t = static_cast<float>(y + 18) / 18.0f;
        int half_w = static_cast<int>(3 + t * 5); // 3 at head, 8 at waist
        SDL_RenderDrawLine(renderer_, cx - half_w, cy + y, cx + half_w, cy + y);
    }

    // Head (circle)
    SDL_SetRenderDrawColor(renderer_, 0, 230, 180, 255);
    for (int dy = -4; dy <= 4; ++dy)
        for (int dx = -4; dx <= 4; ++dx)
            if (dx*dx + dy*dy <= 16)
                SDL_RenderDrawPoint(renderer_, cx + dx, cy - 22 + dy);

    // Weapon indicator (small line)
    const auto& wpn = rpg::weapon_data(player.active_weapon());
    if (wpn.category == rpg::WeaponCategory::Melee || wpn.category == rpg::WeaponCategory::Cyberweapon) {
        SDL_SetRenderDrawColor(renderer_, 200, 200, 255, 200);
        SDL_RenderDrawLine(renderer_, cx + 6, cy - 10, cx + 14, cy - 18); // Blade
    } else {
        SDL_SetRenderDrawColor(renderer_, 255, 200, 100, 200);
        SDL_RenderDrawLine(renderer_, cx + 6, cy - 12, cx + 12, cy - 12); // Gun
        SDL_RenderDrawLine(renderer_, cx + 12, cy - 14, cx + 12, cy - 10);
    }

    // Halo glow
    SDL_SetRenderDrawColor(renderer_, 0, 200, 150, 25);
    for (int r = 14; r <= 18; ++r) {
        for (int a = 0; a < 360; a += 4) {
            float rad = a * 3.14159f / 180.0f;
            SDL_RenderDrawPoint(renderer_,
                cx + static_cast<int>(r * std::cos(rad)),
                cy - 10 + static_cast<int>(r * 0.6f * std::sin(rad)));
        }
    }
}

void SdlRenderer::draw_enemy_sprite(int cx, int cy, const game::Enemy& enemy) {
    draw_shadow(cx, cy + 6, 14, 5);

    const auto& arch = enemy.archetype();

    // Pick sprite sheet based on enemy type
    SDL_Texture* (*sprite_set)[6] = nullptr;
    switch (arch.type) {
        case rpg::EnemyType::CorpSoldier:    sprite_set = tex_enemy_corp_soldier_;   break;
        case rpg::EnemyType::GangBanger:     sprite_set = tex_enemy_gang_banger_;    break;
        case rpg::EnemyType::Netrunner:      sprite_set = tex_enemy_netrunner_;      break;
        case rpg::EnemyType::CyberPsycho:    sprite_set = tex_enemy_cyber_psycho_;   break;
        case rpg::EnemyType::CorpElite:      sprite_set = tex_enemy_corp_elite_;     break;
        case rpg::EnemyType::BountyHunter:   sprite_set = tex_enemy_bounty_hunter_;  break;
        case rpg::EnemyType::TurretBot:      sprite_set = tex_enemy_turret_bot_;     break;
        case rpg::EnemyType::SentinelDrone:  sprite_set = tex_enemy_sentinel_drone_; break;
        default: break;
    }

    int dir = std::max(0, std::min(7, enemy.facing));
    int frm = std::max(0, std::min(5, enemy.anim_frame));

    // Try to draw animated directional sprite
    if (sprite_set && sprite_set[dir][frm]) {
        SDL_Texture* tex = sprite_set[dir][frm];
        int tw, th;
        SDL_QueryTexture(tex, nullptr, nullptr, &tw, &th);
        // Scale to ~40px tall keeping aspect ratio
        int draw_h = 40;
        int draw_w = draw_h * tw / (th > 0 ? th : 1);
        SDL_Rect dst { cx - draw_w / 2, cy - draw_h, draw_w, draw_h };
        // Phase 2 boss: magenta-red tint; alert: warm tint; normal: none
        if (enemy.is_boss && enemy.boss_phase >= 2)
            SDL_SetTextureColorMod(tex, 255, 60, 60);
        else if (enemy.alert)
            SDL_SetTextureColorMod(tex, 255, 160, 160);
        else
            SDL_SetTextureColorMod(tex, 255, 255, 255);
        SDL_RenderCopy(renderer_, tex, nullptr, &dst);
    } else {
        // Procedural fallback
        SDL_Color body_color = enemy.alert ? kEnemyAlert : kEnemy;
        bool is_drone = (arch.type == rpg::EnemyType::SentinelDrone
                      || arch.type == rpg::EnemyType::TurretBot);
        if (is_drone) {
            SDL_SetRenderDrawColor(renderer_, body_color.r, body_color.g, body_color.b, 255);
            for (int y = -10; y <= 0; ++y) {
                int half = 6 - std::abs(10 + y) / 2;
                if (half < 1) half = 1;
                SDL_RenderDrawLine(renderer_, cx - half, cy + y, cx + half, cy + y);
            }
            SDL_SetRenderDrawColor(renderer_, 255, 50, 50, 255);
            SDL_RenderDrawPoint(renderer_, cx, cy - 6);
            SDL_SetRenderDrawColor(renderer_, 150, 150, 150, 200);
            SDL_RenderDrawLine(renderer_, cx, cy - 10, cx, cy - 15);
        } else {
            SDL_SetRenderDrawColor(renderer_, body_color.r, body_color.g, body_color.b, 255);
            for (int y = -16; y <= -2; ++y) {
                int half_w = static_cast<int>(2 + (y + 16) / 14.0f * 4);
                SDL_RenderDrawLine(renderer_, cx - half_w, cy + y, cx + half_w, cy + y);
            }
            for (int dy = -3; dy <= 3; ++dy)
                for (int dx = -3; dx <= 3; ++dx)
                    if (dx*dx + dy*dy <= 9)
                        SDL_RenderDrawPoint(renderer_, cx + dx, cy - 19 + dy);
            SDL_RenderDrawLine(renderer_, cx - 2, cy - 2, cx - 4, cy + 4);
            SDL_RenderDrawLine(renderer_, cx + 2, cy - 2, cx + 4, cy + 4);
        }
    }

    // Alert indicator
    if (enemy.alert) {
        Uint32 t = SDL_GetTicks();
        if ((t / 300) % 2 == 0)
            render_text("!", cx - 2, cy - 30, {255, 50, 50, 255}, font_hud_);
    }
}

void SdlRenderer::draw_entity_marker(int cx, int cy, int radius, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
    for (int dy = -radius; dy <= radius; ++dy)
        for (int dx = -radius; dx <= radius; ++dx)
            if (dx*dx + dy*dy <= radius*radius)
                SDL_RenderDrawPoint(renderer_, cx + dx, cy + dy);
}

void SdlRenderer::draw_pickup_marker(int cx, int cy, game::PickupType type) {
    SDL_Color color;
    switch (type) {
        case game::PickupType::Weapon:    color = kPickupWeapon; break;
        case game::PickupType::Cyberware: color = kPickupCyber; break;
        case game::PickupType::Credits:   color = kPickupCredits; break;
        case game::PickupType::Ammo:      color = kPickupAmmo; break;
        default:                          color = kPickupHealth; break;
    }
    Uint32 t = SDL_GetTicks();
    int bob = static_cast<int>(3.0f * std::sin(t / 200.0f));
    int pulse = 4 + static_cast<int>(2.0f * std::sin(t / 200.0f));

    SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, 255);
    SDL_Rect rect {cx - pulse, cy - pulse + bob, pulse * 2, pulse * 2};
    SDL_RenderFillRect(renderer_, &rect);
    SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 120);
    SDL_RenderDrawRect(renderer_, &rect);
}

void SdlRenderer::draw_neon_border(const SDL_Rect& rect, SDL_Color color, int glow) {
    for (int i = glow; i >= 0; --i) {
        int alpha = 40 + (glow - i) * 60;
        if (alpha > 255) alpha = 255;
        SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, alpha);
        SDL_Rect r {rect.x - i, rect.y - i, rect.w + i * 2, rect.h + i * 2};
        SDL_RenderDrawRect(renderer_, &r);
    }
}

// ============================================================================
// EFFECTS
// ============================================================================

// ============================================================================
// PIXEL/CYBER UI HELPERS
// ============================================================================

// Corner brackets only (more pixel-art than a full border)
void SdlRenderer::draw_corner_brackets(const SDL_Rect& r, SDL_Color c, int sz) {
    SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);
    int x = r.x, y = r.y, w = r.w, h = r.h;
    SDL_RenderDrawLine(renderer_, x,       y,       x+sz,   y);
    SDL_RenderDrawLine(renderer_, x,       y,       x,      y+sz);
    SDL_RenderDrawLine(renderer_, x+w-sz,  y,       x+w,    y);
    SDL_RenderDrawLine(renderer_, x+w,     y,       x+w,    y+sz);
    SDL_RenderDrawLine(renderer_, x,       y+h-sz,  x,      y+h);
    SDL_RenderDrawLine(renderer_, x,       y+h,     x+sz,   y+h);
    SDL_RenderDrawLine(renderer_, x+w-sz,  y+h,     x+w,    y+h);
    SDL_RenderDrawLine(renderer_, x+w,     y+h-sz,  x+w,    y+h);
    // double for weight
    SDL_RenderDrawLine(renderer_, x,       y+1,     x+sz,   y+1);
    SDL_RenderDrawLine(renderer_, x+1,     y,       x+1,    y+sz);
    SDL_RenderDrawLine(renderer_, x+w-sz,  y+1,     x+w,    y+1);
    SDL_RenderDrawLine(renderer_, x+w-1,   y,       x+w-1,  y+sz);
    SDL_RenderDrawLine(renderer_, x+1,     y+h-sz,  x+1,    y+h);
    SDL_RenderDrawLine(renderer_, x,       y+h-1,   x+sz,   y+h-1);
    SDL_RenderDrawLine(renderer_, x+w-1,   y+h-sz,  x+w-1,  y+h);
    SDL_RenderDrawLine(renderer_, x+w-sz,  y+h-1,   x+w,    y+h-1);
}

// Cyberpunk segmented bar — individual pixel blocks with 1px gaps
void SdlRenderer::draw_segmented_bar(int x, int y, int w, int h,
                                      int value, int max_val,
                                      SDL_Color full_c, SDL_Color empty_c) {
    constexpr int GAP = 2;
    int segs = w / (6 + GAP);
    if (segs < 1) segs = 1;
    int seg_w = (w - (segs - 1) * GAP) / segs;
    int filled = (max_val > 0) ? (value * segs) / max_val : 0;
    if (filled > segs) filled = segs;
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    for (int s = 0; s < segs; ++s) {
        int sx = x + s * (seg_w + GAP);
        SDL_Rect seg {sx, y, seg_w, h};
        bool on = (s < filled);
        // Dim bg for all
        SDL_SetRenderDrawColor(renderer_, empty_c.r, empty_c.g, empty_c.b, empty_c.a);
        SDL_RenderFillRect(renderer_, &seg);
        if (on) {
            SDL_SetRenderDrawColor(renderer_, full_c.r, full_c.g, full_c.b, full_c.a);
            SDL_RenderFillRect(renderer_, &seg);
            // bright top edge for 3D pixel look
            SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 60);
            SDL_RenderDrawLine(renderer_, sx, y, sx+seg_w-1, y);
        }
    }
}

// Scrolling hex data column (background flavor text)
void SdlRenderer::draw_hex_column(int x, int y_start, int col_h, int seed, Uint8 alpha) {
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    static const char* hex_chars = "0123456789ABCDEF";
    Uint32 t = SDL_GetTicks() / 120;
    int line_h = 16;
    int lines = col_h / line_h;
    SDL_Color dim {0, 180, 100, alpha};
    for (int i = 0; i < lines; ++i) {
        // pseudo-random hex pair per position+time
        int r = (seed * 31 + i * 17 + t + i * 7) & 0xFF;
        char buf[6];
        buf[0] = hex_chars[(r >> 4) & 0xF];
        buf[1] = hex_chars[r & 0xF];
        buf[2] = ' ';
        buf[3] = hex_chars[((r * 13) >> 4) & 0xF];
        buf[4] = hex_chars[(r * 13) & 0xF];
        buf[5] = '\0';
        // fade: top and bottom lines are dimmer
        int dist = std::min(i, lines - 1 - i);
        Uint8 a = (dist < 3) ? (alpha * dist / 3) : alpha;
        SDL_Color col {0, static_cast<Uint8>(160 + (r & 60)), static_cast<Uint8>(80 + (r & 40)), a};
        render_text(buf, x, y_start + i * line_h, col, font_small_);
    }
}

void SdlRenderer::draw_scanlines() {
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 25);
    for (int y = 0; y < kH; y += 3)
        SDL_RenderDrawLine(renderer_, 0, y, kW, y);
}

void SdlRenderer::draw_rain() {
    Uint32 t = SDL_GetTicks();
    SDL_SetRenderDrawColor(renderer_, 100, 140, 200, 30);
    for (int i = 0; i < 80; ++i) {
        int x = (i * 97 + static_cast<int>(t / 3)) % kW;
        int y = (i * 53 + static_cast<int>(t / 2)) % kH;
        SDL_RenderDrawLine(renderer_, x, y, x - 1, y + 8);
    }
}

void SdlRenderer::draw_particles(const game::GameState& state) {
    for (const auto& p : state.particles()) {
        float life_ratio = 1.0f - static_cast<float>(p.age) / p.lifetime;
        int alpha = static_cast<int>(life_ratio * 255);
        SDL_SetRenderDrawColor(renderer_, p.r, p.g, p.b, alpha);
        int size = static_cast<int>(life_ratio * 3) + 1;
        // Particles are stored in isometric coords, transform to screen
        SDL_Rect rect {
            world_to_screen_x(static_cast<int>(p.x)),
            world_to_screen_y(static_cast<int>(p.y)),
            size, size};
        SDL_RenderFillRect(renderer_, &rect);
    }
}

void SdlRenderer::draw_projectiles(const game::GameState& state) {
    for (const auto& proj : state.projectiles()) {
        // Trail
        SDL_SetRenderDrawColor(renderer_, proj.r, proj.g, proj.b, 100);
        float dx = proj.tx - proj.x;
        float dy = proj.ty - proj.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist > 0.1f) {
            float nx = -dx / dist * 8;
            float ny = -dy / dist * 8;
            SDL_RenderDrawLine(renderer_,
                world_to_screen_x(static_cast<int>(proj.x)),
                world_to_screen_y(static_cast<int>(proj.y)),
                world_to_screen_x(static_cast<int>(proj.x + nx)),
                world_to_screen_y(static_cast<int>(proj.y + ny)));
        }

        // Bullet head
        SDL_SetRenderDrawColor(renderer_, proj.r, proj.g, proj.b, 255);
        int sx = world_to_screen_x(static_cast<int>(proj.x));
        int sy = world_to_screen_y(static_cast<int>(proj.y));
        SDL_Rect r {sx - 2, sy - 2, 4, 4};
        SDL_RenderFillRect(renderer_, &r);
    }
}

void SdlRenderer::draw_fog_of_war(const game::GameState& state) {
    const auto& fog = state.fog();
    const auto& map = state.map();

    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            uint8_t vis = fog.at(x, y);
            if (vis == 2) continue; // Fully visible

            auto sc = game::grid_to_isometric({x, y}, {kTW, kTH});
            int cx = world_to_screen_x(sc.x);
            int ty = world_to_screen_y(sc.y);

            // Check if on screen
            if (cx < -kTW * 2 || cx > kW + kTW * 2 || ty < -kWallHeight * 2 || ty > kH + kTH * 2) continue;

            int alpha = (vis == 0) ? 240 : 140; // unseen=almost black, explored=dim
            SDL_SetRenderDrawColor(renderer_, 3, 5, 10, alpha);
            // Fill the diamond + wall area
            int hw = kTW / 2, hh = kTH / 2;
            for (int row = 0; row <= kTH + kWallHeight; ++row) {
                int r2 = row <= kTH ? row : kTH;
                int mir = r2 <= hh ? r2 : kTH - r2;
                int span = (hw * mir) / hh;
                SDL_RenderDrawLine(renderer_, cx - span, ty + row, cx + span, ty + row);
            }
        }
    }
}

void SdlRenderer::draw_tile_lighting(int cx, int cy, int tw, int th, game::TileType type) {
    // Colored glow for special tiles
    SDL_Color glow = {0, 0, 0, 0};
    int radius = 0;

    switch (type) {
        case game::TileType::HazardElectric:
            glow = {100, 60, 255, 15}; radius = 30; break;
        case game::TileType::Terminal:
            glow = {0, 150, 255, 12}; radius = 25; break;
        case game::TileType::Extraction:
            glow = {0, 200, 140, 10}; radius = 35; break;
        default: return;
    }

    SDL_SetRenderDrawColor(renderer_, glow.r, glow.g, glow.b, glow.a);
    for (int r = radius; r > 0; r -= 3) {
        for (int a = 0; a < 360; a += 6) {
            float rad = a * 3.14159f / 180.0f;
            SDL_RenderDrawPoint(renderer_,
                cx + static_cast<int>(r * std::cos(rad)),
                cy + th / 2 + static_cast<int>(r * 0.5f * std::sin(rad)));
        }
    }
}

// ============================================================================
// TITLE SCREEN (kept from v1)
// ============================================================================

bool SdlRenderer::pause_confirm(game::GameState& state) {
    switch (pause_selected_) {
        case 0: // Reprendre
            state.resume();
            break;
        case 1: // Fullscreen toggle
            {
                Uint32 flags = SDL_GetWindowFlags(window_);
                bool is_fs = (flags & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
                SDL_SetWindowFullscreen(window_, is_fs ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
            }
            break;
        case 2: // Menu principal
            state = game::GameState();
            break;
        case 3: // Quitter
            return true;
    }
    pause_selected_ = 0;
    return false;
}

void SdlRenderer::draw_pause_menu(int selected_item) {
    // Semi-transparent overlay
    SDL_SetRenderDrawColor(renderer_, 2, 4, 10, 200);
    SDL_Rect overlay {0, 0, kW, kH};
    SDL_RenderFillRect(renderer_, &overlay);

    // Panel
    int pw = 340, ph = 260;
    int px = (kW - pw) / 2, py = (kH - ph) / 2;
    SDL_Rect panel {px, py, pw, ph};
    SDL_SetRenderDrawColor(renderer_, 4, 8, 18, 240);
    SDL_RenderFillRect(renderer_, &panel);
    draw_corner_brackets(panel, kNeonCyan, 18);
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 20);
    SDL_RenderDrawRect(renderer_, &panel);

    render_text_centered("// PAUSE //", py + 18, kNeonCyan, font_title_);

    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 50);
    SDL_RenderDrawLine(renderer_, px + 20, py + 50, px + pw - 20, py + 50);

    const char* items[] = {"Reprendre", "Plein ecran (F11)", "Menu principal", "Quitter"};
    for (int i = 0; i < 4; ++i) {
        bool sel = (i == selected_item);
        SDL_Color col = sel ? kNeonCyan : kTextDim;
        int iy = py + 70 + i * 44;
        if (sel) {
            SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 20);
            SDL_Rect hl {px + 10, iy - 4, pw - 20, 30};
            SDL_RenderFillRect(renderer_, &hl);
            render_text("> ", px + 20, iy, kNeonMagenta, font_title_);
        }
        render_text(items[i], px + 50, iy, col, sel ? font_title_ : font_hud_);
    }

    render_text_centered("Haut/Bas: naviguer  |  Entree: confirmer  |  ESC: reprendre",
        py + ph - 24, kTextDim, font_small_);
}

void SdlRenderer::draw_title_screen() {
    SDL_SetRenderDrawColor(renderer_, kBg.r, kBg.g, kBg.b, 255);
    SDL_RenderClear(renderer_);

    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

    // --- Background: fine neon grid (denser, darker than before) ---
    SDL_SetRenderDrawColor(renderer_, 0, 30, 50, 40);
    for (int y = 0; y < kH; y += 20) SDL_RenderDrawLine(renderer_, 0, y, kW, y);
    for (int x = 0; x < kW; x += 20) SDL_RenderDrawLine(renderer_, x, 0, x, kH);
    // Accent every 100px
    SDL_SetRenderDrawColor(renderer_, 0, 60, 100, 50);
    for (int y = 0; y < kH; y += 100) SDL_RenderDrawLine(renderer_, 0, y, kW, y);
    for (int x = 0; x < kW; x += 100) SDL_RenderDrawLine(renderer_, x, 0, x, kH);

    // --- Scrolling hex data columns on left and right ---
    draw_hex_column(12,  60, 580, 0xA3, 55);
    draw_hex_column(52,  60, 580, 0x7F, 40);
    draw_hex_column(kW - 92, 60, 580, 0xD1, 55);
    draw_hex_column(kW - 52, 60, 580, 0x4B, 40);

    // --- Diagonal scan line ---
    Uint32 t = SDL_GetTicks();
    int scan_y = (t / 8) % (kH + 60) - 30;
    SDL_SetRenderDrawColor(renderer_, 0, 200, 255, 12);
    for (int dy = 0; dy < 6; ++dy)
        SDL_RenderDrawLine(renderer_, 0, scan_y + dy, kW, scan_y + dy);

    // --- Main frame ---
    SDL_Rect frame {kW/2 - 400, 120, 800, 450};
    SDL_SetRenderDrawColor(renderer_, 3, 5, 12, 235);
    SDL_RenderFillRect(renderer_, &frame);
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 30);
    SDL_RenderDrawRect(renderer_, &frame);
    draw_corner_brackets(frame, kNeonCyan, 24);
    // inner accent line
    SDL_SetRenderDrawColor(renderer_, kNeonMagenta.r, kNeonMagenta.g, kNeonMagenta.b, 15);
    SDL_Rect inner {frame.x+4, frame.y+4, frame.w-8, frame.h-8};
    SDL_RenderDrawRect(renderer_, &inner);

    // --- Header label ---
    render_text_centered("< MAINFRAME ACCESS GRANTED >", 128, {0, 140, 80, 200}, font_small_);

    // --- Title glitch effect ---
    Uint32 glitch = (t / 80) % 12;
    int gx = (glitch < 2) ? ((int)glitch * 3 - 2) : 0;
    int gy = (glitch == 1) ? 1 : 0;
    if (gx != 0) {
        // chromatic aberration ghost
        SDL_SetRenderDrawColor(renderer_, 255, 0, 80, 0);
        render_text_centered("CYBERPUNK  2027", 158 + gy, {255, 0, 80, 60}, font_title_);
    }
    render_text_centered("CYBERPUNK  2027", 158, kNeonCyan, font_title_);

    // version + subtitle
    render_text_centered("//  v0.12  —  100 LEVELS  —  ROGUELIKE  //", 192, kNeonOrange, font_hud_);

    // --- Separator ---
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 70);
    SDL_RenderDrawLine(renderer_, kW/2 - 320, 218, kW/2 + 320, 218);
    SDL_SetRenderDrawColor(renderer_, kNeonMagenta.r, kNeonMagenta.g, kNeonMagenta.b, 40);
    SDL_RenderDrawLine(renderer_, kW/2 - 320, 220, kW/2 + 320, 220);

    // --- Feature columns (2 cols, more pixel-styled) ---
    const char* left_feats[] = {
        "[ ISOMETRIC 2.5D ] — Rendu painter's algo",
        "[ BSP GENERATION ] — 100 niveaux uniques",
        "[ 10 ZONES ]       — Street → Core",
        "[ ROGUELIKE ]      — 12 perks, scaling",
        "[ FOG OF WAR ]     — Raycasting LOS",
    };
    const char* right_feats[] = {
        "[ CP2020 RPG ]  — 16 armes, 13 cyberware",
        "[ 9 ENNEMIS ]   — IA, sprites 8 dir",
        "[ BOSS x10 ]    — Zone boss + Final",
        "[ ANIMATIONS ]  — Run 6 frames",
        "[ NEON FX ]     — Rain, scanlines, AO",
    };
    for (int i = 0; i < 5; ++i) {
        render_text(left_feats[i],  kW/2 - 380, 238 + i * 22, kTextWhite, font_hud_);
        render_text(right_feats[i], kW/2 + 20,  238 + i * 22, kTextWhite, font_hud_);
    }

    // --- Separator 2 ---
    SDL_SetRenderDrawColor(renderer_, kNeonMagenta.r, kNeonMagenta.g, kNeonMagenta.b, 50);
    SDL_RenderDrawLine(renderer_, kW/2 - 320, 355, kW/2 + 320, 355);

    // --- Controls ---
    render_text_centered("ZQSD Deplacement   ESPACE Attaque   TAB Arme   ESC Pause   F11 Fullscreen",
        368, kTextDim, font_hud_);

    // --- Blinking prompt ---
    if ((t / 550) % 2 == 0)
        render_text_centered("[  ENTREE  —  CHOISIR VOTRE ROLE  ]", 418, kNeonCyan, font_title_);
    else
        render_text_centered("[  ENTREE  —  CHOISIR VOTRE ROLE  ]", 418, {0, 120, 140, 255}, font_title_);

    // --- Footer ---
    render_text_centered("ESAIP Bachelor 2 — Projet Applicatif 2025-2026", kH - 42, kTextDim, font_hud_);
    render_text_centered("T.MEHANDIA  |  H.VAVASSEUR  |  A.PINAULT  |  A.LE FLOCH", kH - 22, kTextDim, font_hud_);

    draw_scanlines();
    draw_rain();
    SDL_RenderPresent(renderer_);
}


// ============================================================================
// ROLE SELECT (kept from v1)
// ============================================================================

void SdlRenderer::draw_role_select(const game::GameState& state) {
    SDL_SetRenderDrawColor(renderer_, kBg.r, kBg.g, kBg.b, 255);
    SDL_RenderClear(renderer_);
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

    // Fine grid background
    SDL_SetRenderDrawColor(renderer_, 0, 25, 40, 38);
    for (int y = 0; y < kH; y += 20) SDL_RenderDrawLine(renderer_, 0, y, kW, y);
    for (int x = 0; x < kW; x += 20) SDL_RenderDrawLine(renderer_, x, 0, x, kH);
    SDL_SetRenderDrawColor(renderer_, 0, 50, 80, 45);
    for (int y = 0; y < kH; y += 100) SDL_RenderDrawLine(renderer_, 0, y, kW, y);
    for (int x = 0; x < kW; x += 100) SDL_RenderDrawLine(renderer_, x, 0, x, kH);

    // Hex columns
    draw_hex_column(8,  80, 560, 0xC2, 45);
    draw_hex_column(kW - 48, 80, 560, 0x89, 45);

    // Header
    render_text_centered("< INTERFACE NEURALE — SELECTION IDENTITE >", 22, {0, 130, 70, 200}, font_small_);
    render_text_centered("// CHOISISSEZ VOTRE ROLE //", 42, kNeonCyan, font_title_);
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 60);
    SDL_RenderDrawLine(renderer_, kW/2 - 280, 72, kW/2 + 280, 72);

    // Role accent colors
    static const SDL_Color role_colors[] = {
        {255,  60,  60, 255},  // Solo      — red
        {  0, 220, 255, 255},  // Netrunner — cyan
        {255, 200,   0, 255},  // Techie    — yellow
        {180,  60, 255, 255},  // Fixer     — purple
        {255, 130,  20, 255},  // Nomad     — orange
        {  0, 200,  90, 255},  // MedTech   — green
    };
    static const char* role_icons[] = {
        "[SOLO]", "[NET]", "[TECH]", "[FIX]", "[NOM]", "[MED]",
    };

    const auto selected = state.selected_role();
    Uint32 t = SDL_GetTicks();

    for (int i = 0; i < static_cast<int>(rpg::Role::COUNT); ++i) {
        auto role = static_cast<rpg::Role>(i);
        const auto& info = rpg::role_info(role);
        bool is_sel = (role == selected);
        SDL_Color accent = role_colors[i];

        int col = i % 3, row = i / 3;
        int card_w = 360, card_h = 225;
        int margin_x = (kW - 3 * card_w - 2 * 16) / 2;
        int x = margin_x + col * (card_w + 16);
        int y = 90 + row * (card_h + 14);
        SDL_Rect box {x, y, card_w, card_h};

        // Card background
        if (is_sel) {
            SDL_SetRenderDrawColor(renderer_, accent.r/8, accent.g/8, accent.b/8 + 10, 240);
        } else {
            SDL_SetRenderDrawColor(renderer_, 4, 8, 16, 210);
        }
        SDL_RenderFillRect(renderer_, &box);

        // Dim inner rect border
        SDL_SetRenderDrawColor(renderer_, accent.r, accent.g, accent.b, is_sel ? 40 : 15);
        SDL_RenderDrawRect(renderer_, &box);

        // Corner brackets with role accent color
        SDL_Color br = is_sel ? accent : SDL_Color{40, 55, 70, 255};
        draw_corner_brackets(box, br, is_sel ? 18 : 12);

        // Scan sweep on selected card
        if (is_sel) {
            int sweep = (t / 18) % (card_h + 20);
            if (sweep < card_h) {
                SDL_SetRenderDrawColor(renderer_, accent.r, accent.g, accent.b, 22);
                SDL_RenderDrawLine(renderer_, x+2, y+sweep, x+card_w-2, y+sweep);
            }
            // Top accent bar
            SDL_SetRenderDrawColor(renderer_, accent.r, accent.g, accent.b, 180);
            { SDL_Rect _tmp{x, y, card_w, 3}; SDL_RenderFillRect(renderer_, &_tmp); };
        }

        // Role icon badge — PixelLab 32x32 portrait (fallback: text badge)
        {
            SDL_Color icon_c = is_sel ? accent : SDL_Color{60, 80, 100, 255};
            int role_idx = static_cast<int>(role);
            if (role_idx < 5 && tex_icon_role_[role_idx]) {
                SDL_Rect icon_dst { x + 8, y + 6, 32, 32 };
                if (is_sel) SDL_SetTextureColorMod(tex_icon_role_[role_idx], 255, 255, 255);
                else        SDL_SetTextureColorMod(tex_icon_role_[role_idx], 150, 170, 190);
                SDL_RenderCopy(renderer_, tex_icon_role_[role_idx], nullptr, &icon_dst);
                SDL_SetTextureColorMod(tex_icon_role_[role_idx], 255, 255, 255);
            } else {
                render_text(role_icons[i], x + 10, y + 8, icon_c, font_hud_);
            }
        }

        // Role name
        render_text(std::string(info.name), x + 46, y + 10,
            is_sel ? accent : kTextDim, font_title_);

        // Separator
        SDL_SetRenderDrawColor(renderer_, accent.r, accent.g, accent.b, is_sel ? 70 : 25);
        SDL_RenderDrawLine(renderer_, x+10, y+36, x+card_w-10, y+36);

        // Description
        render_text(std::string(info.description), x + 10, y + 44, kTextWhite, font_hud_);

        // Ability
        render_text("ABILITY:", x + 10, y + 65, kTextDim, font_small_);
        render_text(std::string(info.ability), x + 70, y + 65, kNeonOrange, font_hud_);

        // Stats bonus row
        std::ostringstream bonus;
        bonus << "HP+" << info.hp_bonus
              << "  ATK+" << info.attack_bonus
              << "  DEF+" << info.defense_bonus
              << "  TECH+" << info.tech_bonus;
        render_text(bonus.str(), x + 10, y + 88, kTextDim, font_small_);

        // Primary stat
        render_text(std::string(rpg::stat_name(info.primary_stat)) + " / "
            + std::string(rpg::stat_name(info.secondary_stat)),
            x + 10, y + 105, is_sel ? accent : SDL_Color{70, 90, 110, 255}, font_small_);

        // Equipment
        const char* equip = "";
        switch (role) {
            case rpg::Role::Solo:      equip = "Monokatana  +  Heavy Pistol"; break;
            case rpg::Role::Netrunner: equip = "Light Pistol  +  Knife";      break;
            case rpg::Role::Techie:    equip = "Medium SMG  +  Stun Baton";   break;
            case rpg::Role::Fixer:     equip = "Heavy Pistol  +  Knife";      break;
            case rpg::Role::Nomad:     equip = "Assault Rifle  +  Monoblade"; break;
            case rpg::Role::MedTech:   equip = "Light Pistol  +  Stun Baton"; break;
            default:                   equip = "Monoblade  +  Pistol";        break;
        }
        render_text("EQUIP: " + std::string(equip), x + 10, y + 122, kNeonGreen, font_small_);

        // Selected indicator
        if (is_sel) {
            bool blink = (t / 380) % 2 == 0;
            SDL_Color sc = blink ? accent : kNeonMagenta;
            render_text(">  IDENTITE SELECTIONNEE  <", x + 10, y + 150, sc, font_hud_);
        }
    }

    // Footer
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 40);
    SDL_RenderDrawLine(renderer_, 60, kH - 42, kW - 60, kH - 42);
    render_text_centered("< >  Changer role   |   ENTREE  Confirmer   |   ESC  Retour",
        kH - 30, kTextDim, font_hud_);

    draw_scanlines();
    draw_rain();
    SDL_RenderPresent(renderer_);
}


// ============================================================================
// HUD
// ============================================================================

void SdlRenderer::draw_hud_panel(const game::GameState& state) {
    const auto& player = state.player();
    const auto& ri = rpg::role_info(player.role);

    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

    // Panel — semi-transparent, no full border, just corner brackets
    SDL_Rect panel {12, 12, 320, 188};
    SDL_SetRenderDrawColor(renderer_, 3, 6, 14, 210);
    SDL_RenderFillRect(renderer_, &panel);
    // thin inner dim line
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 25);
    SDL_RenderDrawRect(renderer_, &panel);
    draw_corner_brackets(panel, kNeonCyan, 16);

    // Scan sweep line across panel
    int sweep = (SDL_GetTicks() / 20) % (panel.h + 40);
    if (sweep < panel.h) {
        SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 18);
        SDL_RenderDrawLine(renderer_, panel.x+2, panel.y+sweep, panel.x+panel.w-2, panel.y+sweep);
    }

    // Header: codename + role + level
    int zone    = (state.current_level() - 1) / 10;
    int zone_lv = (state.current_level() - 1) % 10 + 1;
    static const char* zone_tags[] = {"A1","A2","B1","B2","C1","C2","D1","D2","E1","E2"};
    std::string header = "// " + player.codename + " — " + std::string(ri.name);
    render_text(header, 24, 20, kNeonCyan, font_title_);
    std::string zone_str = std::string("Z") + zone_tags[zone < 10 ? zone : 9]
                         + "-" + std::to_string(zone_lv) + "/10"
                         + "  N" + std::to_string(state.current_level());
    render_text(zone_str, panel.x + panel.w - 90, 22, {100, 200, 120, 255}, font_small_);

    // HP bar segmented — icon + label
    if (tex_icon_hud_[0]) {
        SDL_Rect _ir{14, 44, 16, 16}; SDL_RenderCopy(renderer_, tex_icon_hud_[0], nullptr, &_ir);
    }
    render_text("HP", 34, 46, kTextDim, font_hud_);
    SDL_Color hp_full, hp_empty {15, 20, 28, 200};
    float hp_pct = player.derived.max_hp > 0
        ? (float)player.derived.current_hp / player.derived.max_hp : 0.f;
    if      (hp_pct > 0.6f) hp_full = {0, 210, 130, 255};
    else if (hp_pct > 0.3f) hp_full = {255, 140, 0, 255};
    else                     hp_full = {210, 30, 30, 255};
    draw_segmented_bar(52, 46, 200, 13, player.derived.current_hp, player.derived.max_hp, hp_full, hp_empty);
    render_text(std::to_string(player.derived.current_hp) + "/" + std::to_string(player.derived.max_hp),
                258, 46, kTextWhite, font_hud_);

    // HUM bar segmented — icon + label
    if (tex_icon_hud_[2]) {
        SDL_Rect _ir2{14, 61, 16, 16}; SDL_RenderCopy(renderer_, tex_icon_hud_[2], nullptr, &_ir2);
    }
    render_text("HUM", 34, 63, kTextDim, font_hud_);
    auto cs = rpg::get_cyberpsychosis_state(player.derived.humanity, player.derived.max_humanity);
    SDL_Color hum_full;
    switch (cs) {
        case rpg::CyberpsychosisState::Stable:     hum_full = {40, 110, 255, 255}; break;
        case rpg::CyberpsychosisState::Stressed:    hum_full = {200, 200, 0,   255}; break;
        case rpg::CyberpsychosisState::Unstable:    hum_full = {255, 140, 0,   255}; break;
        case rpg::CyberpsychosisState::Borderline:  hum_full = {255, 50,  50,  255}; break;
        default:                                    hum_full = {255, 0,   0,   255}; break;
    }
    draw_segmented_bar(52, 63, 200, 13, player.derived.humanity, player.derived.max_humanity, hum_full, hp_empty);
    render_text(std::to_string(player.derived.humanity) + "/" + std::to_string(player.derived.max_humanity),
                258, 63, kTextWhite, font_hud_);

    // Zone progress bar (10 segments = 10 levels per zone)
    render_text("ZONE", 24, 80, kTextDim, font_hud_);
    SDL_Color zfull {60, 200, 80, 255}, zempty {15, 30, 18, 200};
    draw_segmented_bar(68, 80, 184, 10, zone_lv, 10, zfull, zempty);
    std::string boss_tag = game::is_boss_level(state.current_level()) ? " [BOSS]" : "";
    render_text(zone_str + boss_tag, 258, 80, {80, 160, 90, 255}, font_small_);

    // Separator
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 40);
    SDL_RenderDrawLine(renderer_, 20, 97, panel.x+panel.w-8, 97);

    // Weapon
    auto wid = player.active_weapon();
    const auto& wpn = rpg::weapon_data(wid);
    std::string ws = std::string(wpn.name);
    if (wpn.mag_size > 0) ws += "  [" + std::to_string(player.active_ammo()) + " rds]";
    render_text("WPN", 24, 103, kTextDim, font_hud_);
    render_text(ws, 62, 103, kNeonOrange, font_hud_);
    if (player.attack_cooldown > 0) {
        int pct = 100 - (player.attack_cooldown * 100 / 40);
        render_text("RDY " + std::to_string(pct) + "%", 24, 119, {180, 80, 0, 255}, font_hud_);
    } else {
        render_text("READY", 24, 119, kNeonGreen, font_hud_);
    }

    // Stats row
    if (tex_icon_hud_[1]) {
        SDL_Rect _sir{14, 135, 14, 14}; SDL_RenderCopy(renderer_, tex_icon_hud_[1], nullptr, &_sir);
    }
    render_text("eb:" + std::to_string(player.credits)
        + "  XP:" + std::to_string(player.xp)
        + "  SP:" + std::to_string(player.armor_sp),
        30, 137, kPickupCredits, font_hud_);
    render_text("LVL:" + std::to_string(player.level)
        + "  K:" + std::to_string(player.kills),
        24, 152, kNeonOrange, font_hud_);
    if (!player.cyberware.empty())
        render_text("CYB:" + std::to_string(player.cyberware.size()), 160, 152, kPickupCyber, font_hud_);

    // Wound state
    const char* wound_str = "OK";
    SDL_Color wc = kNeonGreen;
    switch (player.derived.wound_state) {
        case rpg::WoundState::Serious:  wound_str = "SERIOUS";  wc = kNeonOrange;        break;
        case rpg::WoundState::Critical: wound_str = "CRITICAL"; wc = kEnemy;             break;
        case rpg::WoundState::Mortal:   wound_str = "MORTAL";   wc = {255, 0, 0, 255};   break;
        case rpg::WoundState::Dead:     wound_str = "DEAD";     wc = {255, 0, 0, 255};   break;
        default: break;
    }
    render_text(wound_str, 240, 152, wc, font_hud_);

    // Event log strip
    SDL_Rect eb {12, 208, 600, 24};
    SDL_SetRenderDrawColor(renderer_, 4, 6, 14, 210);
    SDL_RenderFillRect(renderer_, &eb);
    draw_corner_brackets(eb, kNeonCyan, 8);
    render_text("> " + state.event_log(), 22, 212, kTextWhite, font_hud_);

    // Objective strip
    SDL_Rect ob {12, 236, 600, 20};
    SDL_SetRenderDrawColor(renderer_, 4, 6, 14, 170);
    SDL_RenderFillRect(renderer_, &ob);
    render_text("OBJ: " + state.objective_text(), 22, 239, kNeonCyan, font_hud_);
}


void SdlRenderer::draw_stats_panel(const game::GameState& state) {
    const auto& player = state.player();
    int alive = 0, total = 0;
    for (const auto& e : state.enemies()) { ++total; if (e.alive) ++alive; }

    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    SDL_Rect rp {kW - 195, 12, 183, 188};
    SDL_SetRenderDrawColor(renderer_, 3, 6, 14, 210);
    SDL_RenderFillRect(renderer_, &rp);
    SDL_SetRenderDrawColor(renderer_, kEnemy.r, kEnemy.g, kEnemy.b, 20);
    SDL_RenderDrawRect(renderer_, &rp);
    draw_corner_brackets(rp, alive > 0 ? kEnemy : kNeonGreen, 14);

    // HOSTILES header
    render_text("HOSTILES", kW - 184, 20, kTextDim, font_hud_);
    SDL_Color hcol = alive > 0 ? kEnemy : kNeonGreen;
    render_text(std::to_string(alive) + " / " + std::to_string(total),
        kW - 165, 34, hcol, font_title_);

    // Enemy count bar (segmented)
    if (total > 0)
        draw_segmented_bar(kW - 184, 56, 160, 8, alive, total,
            kEnemy, SDL_Color{15, 5, 5, 180});

    // Timer
    int secs = state.tick_count() / 60;
    std::ostringstream timer;
    timer << "T+ " << secs / 60 << ":" << (secs % 60 < 10 ? "0" : "") << secs % 60;
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 35);
    SDL_RenderDrawLine(renderer_, kW-184, 68, kW-20, 68);
    render_text(timer.str(), kW - 184, 72, kTextDim, font_hud_);

    // Stats (compact 2-col layout)
    render_text("STATS", kW - 184, 90, kTextDim, font_small_);
    SDL_SetRenderDrawColor(renderer_, kTextDim.r, kTextDim.g, kTextDim.b, 40);
    SDL_RenderDrawLine(renderer_, kW-184, 102, kW-20, 102);
    for (int i = 0; i < 9; ++i) {
        auto s = static_cast<rpg::Stat>(i);
        int v = player.base_stats.get(s);
        SDL_Color c = v >= 8 ? kNeonGreen : (v >= 5 ? kTextWhite : kNeonOrange);
        int col_x = (i < 5) ? kW - 184 : kW - 100;
        int row_y = 106 + (i < 5 ? i : i - 5) * 15;
        render_text(std::string(rpg::stat_name(s)) + ":" + std::to_string(v),
            col_x, row_y, c, font_small_);
    }
}

void SdlRenderer::draw_minimap(const game::GameState& state) {
    const auto& map = state.map();
    const auto& fog = state.fog();
    constexpr int kC = 3;
    int mw = map.width * kC, mh = map.height * kC;
    int ox = kW - mw - 16, oy = kH - mh - 50;

    SDL_Rect bg {ox - 2, oy - 2, mw + 4, mh + 4};
    SDL_SetRenderDrawColor(renderer_, 4, 5, 12, 210);
    SDL_RenderFillRect(renderer_, &bg);
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 60);
    SDL_RenderDrawRect(renderer_, &bg);

    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            uint8_t vis = fog.at(x, y);
            if (vis == 0) continue; // Don't show unseen on minimap

            SDL_Rect cell {ox + x * kC, oy + y * kC, kC - 1, kC - 1};
            int alpha = vis == 2 ? 255 : 100;
            auto t = state.tile_at({x, y});
            switch (t) {
                case game::TileType::Wall:
                    SDL_SetRenderDrawColor(renderer_, 80, 25, 40, alpha); break;
                case game::TileType::Extraction:
                    SDL_SetRenderDrawColor(renderer_, 0, 180, 120, alpha); break;
                case game::TileType::HazardElectric:
                    SDL_SetRenderDrawColor(renderer_, 100, 60, 200, alpha); break;
                case game::TileType::Terminal:
                    SDL_SetRenderDrawColor(renderer_, 0, 120, 200, alpha); break;
                default:
                    SDL_SetRenderDrawColor(renderer_, 14, 32, 50, alpha); break;
            }
            SDL_RenderFillRect(renderer_, &cell);
        }
    }

    for (const auto& e : state.enemies()) {
        if (!e.alive || fog.at(e.position.x, e.position.y) != 2) continue;
        SDL_Rect dot {ox + e.position.x * kC, oy + e.position.y * kC, kC, kC};
        SDL_SetRenderDrawColor(renderer_, e.alert ? 255 : 180, 40, 40, 255);
        SDL_RenderFillRect(renderer_, &dot);
    }
    for (const auto& p : state.pickups()) {
        if (p.collected || fog.at(p.position.x, p.position.y) != 2) continue;
        SDL_Rect dot {ox + p.position.x * kC, oy + p.position.y * kC, kC, kC};
        SDL_SetRenderDrawColor(renderer_, 255, 200, 0, 255);
        SDL_RenderFillRect(renderer_, &dot);
    }

    const auto& pos = state.player().position;
    SDL_Rect pd {ox + pos.x * kC - 1, oy + pos.y * kC - 1, kC + 2, kC + 2};
    SDL_SetRenderDrawColor(renderer_, 0, 230, 180, 255);
    SDL_RenderFillRect(renderer_, &pd);

    render_text("MAP", ox, oy - 14, kTextDim, font_small_);
}

void SdlRenderer::draw_controls_legend(const game::GameState& state) {
    const auto& wpn = rpg::weapon_data(state.player().active_weapon());
    std::string other = std::string(rpg::weapon_data(
        state.player().using_primary
            ? state.player().secondary_weapon
            : state.player().primary_weapon).name);

    SDL_Rect bg {16, kH - 30, 520, 20};
    SDL_SetRenderDrawColor(renderer_, 4, 5, 12, 180);
    SDL_RenderFillRect(renderer_, &bg);
    render_text("WASD:Move  SPC:Attack(" + std::string(wpn.name)
        + ")  TAB:Switch(" + other + ")  R:Restart",
        24, kH - 27, kTextDim, font_small_);
}

void SdlRenderer::draw_end_state_overlay(const game::GameState& state) {
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    Uint32 t = SDL_GetTicks();

    if (state.phase() == game::GamePhase::Victory) {
        // ── VICTORY ──────────────────────────────────────────────────────────
        SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 160);
        { SDL_Rect _tmp{0, 0, kW, kH}; SDL_RenderFillRect(renderer_, &_tmp); };

        SDL_Rect frame {kW/2 - 400, kH/2 - 140, 800, 280};
        SDL_SetRenderDrawColor(renderer_, 0, 50, 35, 245);
        SDL_RenderFillRect(renderer_, &frame);
        SDL_SetRenderDrawColor(renderer_, kNeonGreen.r, kNeonGreen.g, kNeonGreen.b, 30);
        SDL_RenderDrawRect(renderer_, &frame);
        draw_corner_brackets(frame, kNeonGreen, 24);
        // inner scan
        int sv = (t / 16) % (frame.h + 20);
        if (sv < frame.h) {
            SDL_SetRenderDrawColor(renderer_, 0, 200, 130, 20);
            SDL_RenderDrawLine(renderer_, frame.x+2, frame.y+sv, frame.x+frame.w-2, frame.y+sv);
        }
        // Top accent bar
        SDL_SetRenderDrawColor(renderer_, 0, 180, 100, 200);
        { SDL_Rect _tmp{frame.x, frame.y, frame.w, 3}; SDL_RenderFillRect(renderer_, &_tmp); };

        render_text_centered("< EXTRACTION REUSSIE >", kH/2 - 120, {0, 130, 70, 200}, font_small_);
        render_text_centered("MISSION  COMPLETE", kH/2 - 98, kNeonGreen, font_title_);

        SDL_SetRenderDrawColor(renderer_, 0, 180, 100, 60);
        SDL_RenderDrawLine(renderer_, kW/2 - 300, kH/2 - 68, kW/2 + 300, kH/2 - 68);

        render_text_centered("NIVEAU " + std::to_string(state.current_level())
            + "  —  DONNEES SECURISEES", kH/2 - 54, kTextWhite, font_hud_);

        auto& p = state.player();
        std::ostringstream stats;
        stats << "KILLS: " << p.kills
              << "   CREDITS: " << p.credits << " eb"
              << "   XP: " << p.xp
              << "   LVL: " << p.level;
        render_text_centered(stats.str(), kH/2 - 28, {120, 180, 130, 255}, font_hud_);

        SDL_SetRenderDrawColor(renderer_, 0, 180, 100, 40);
        SDL_RenderDrawLine(renderer_, kW/2 - 300, kH/2 + 4, kW/2 + 300, kH/2 + 4);

        if ((t / 550) % 2 == 0)
            render_text_centered("[  ENTREE  —  NIVEAU SUIVANT  ]", kH/2 + 26, kNeonGreen, font_title_);
        render_text_centered("ESC  Quitter", kH/2 + 64, kTextDim, font_hud_);

    } else {
        // ── DEFEAT ───────────────────────────────────────────────────────────
        // Flicker background
        bool flicker = ((t / 60) % 7) < 2;
        Uint8 bg_a = flicker ? 210 : 185;
        SDL_SetRenderDrawColor(renderer_, 0, 0, 0, bg_a);
        { SDL_Rect _tmp{0, 0, kW, kH}; SDL_RenderFillRect(renderer_, &_tmp); };

        SDL_Rect frame {kW/2 - 400, kH/2 - 140, 800, 280};
        SDL_SetRenderDrawColor(renderer_, 70, 8, 8, 245);
        SDL_RenderFillRect(renderer_, &frame);
        SDL_Color red_br = {220, 30, 30, 255};
        SDL_SetRenderDrawColor(renderer_, red_br.r, red_br.g, red_br.b, 30);
        SDL_RenderDrawRect(renderer_, &frame);
        draw_corner_brackets(frame, red_br, 24);

        // Top red bar
        SDL_SetRenderDrawColor(renderer_, 200, 20, 20, 220);
        { SDL_Rect _tmp{frame.x, frame.y, frame.w, 3}; SDL_RenderFillRect(renderer_, &_tmp); };

        // Red scan line sweeping up
        int sv2 = frame.h - (t / 14) % (frame.h + 20);
        if (sv2 >= 0 && sv2 < frame.h) {
            SDL_SetRenderDrawColor(renderer_, 220, 30, 30, 18);
            SDL_RenderDrawLine(renderer_, frame.x+2, frame.y+sv2, frame.x+frame.w-2, frame.y+sv2);
        }

        // Glitch offset on title
        int gx = ((t / 70) % 5 < 1) ? 3 : 0;
        render_text_centered("F L A T L I N E D", kH/2 - 100 + 1, {200, 0, 0, 50}, font_title_);
        if (gx) render_text_centered("F L A T L I N E D", kH/2 - 100, {0, 200, 200, 40}, font_title_);
        render_text_centered("F L A T L I N E D", kH/2 - 100, kNeonOrange, font_title_);

        SDL_SetRenderDrawColor(renderer_, 220, 40, 40, 50);
        SDL_RenderDrawLine(renderer_, kW/2 - 300, kH/2 - 68, kW/2 + 300, kH/2 - 68);

        render_text_centered(state.event_log(), kH/2 - 50, kTextWhite, font_hud_);
        render_text_centered("SIGNAL PERDU — CONNEXION INTERROMPUE", kH/2 - 26,
            {180, 60, 60, 180}, font_small_);

        SDL_SetRenderDrawColor(renderer_, 220, 40, 40, 35);
        SDL_RenderDrawLine(renderer_, kW/2 - 300, kH/2, kW/2 + 300, kH/2);

        if ((t / 500) % 2 == 0)
            render_text_centered("[  R  —  RECONNEXION  ]", kH/2 + 26, kNeonOrange, font_title_);
        render_text_centered("ESC  Quitter", kH/2 + 64, kTextDim, font_hud_);
    }
}

// ============================================================================
// MAIN RENDER
// ============================================================================

void SdlRenderer::render(const game::GameState& state, int perk_selected) {
    ++frame_count_;

    if (state.phase() == game::GamePhase::Menu) { draw_title_screen(); return; }
    if (state.phase() == game::GamePhase::RoleSelect) { draw_role_select(state); return; }
    if (state.phase() == game::GamePhase::LevelUp)    { draw_perk_select(state, perk_selected); return; }
    if (state.phase() == game::GamePhase::RunSummary) { draw_run_summary(state); return; }
    if (state.phase() == game::GamePhase::MetaScreen)  { draw_meta_screen(state); return; }
    if (state.phase() == game::GamePhase::Paused) {
        // Render game world behind the menu
        // (fall through to world render, then overlay menu at bottom)
    }

    // Update camera to follow player
    update_camera(state);

    SDL_SetRenderDrawColor(renderer_, kBg.r, kBg.g, kBg.b, 255);
    SDL_RenderClear(renderer_);

    const auto& map = state.map();
    const auto& fog = state.fog();

    // ── Isometric grid with 2.5D walls ──────────────────────────────────────
    // ── Pass 1 : dalles plates (sol, hazard) — toujours derrière tout ─────
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            uint8_t vis = fog.at(x, y);
            if (vis == 0) continue;

            auto sc = game::grid_to_isometric({x, y}, {kTW, kTH});
            int cx = world_to_screen_x(sc.x);
            int ty = world_to_screen_y(sc.y);

            if (cx < -kTW*2 || cx > kW+kTW*2 || ty < -kWallHeight*2 || ty > kH+kTH*2) continue;

            auto t = state.tile_at({x, y});
            if (t != game::TileType::Floor && t != game::TileType::HazardElectric) continue;

            auto tex_of_p1 = [&](int tid) -> SDL_Texture* {
                const TileDef *d = tileset_.get(tid);
                return d ? d->texture : nullptr;
            };

            SDL_Texture* tile_tex = nullptr;
            if (t == game::TileType::Floor) {
                // Zone tileset: 16 variants, deterministic per tile position
                int zone    = static_cast<int>(state.current_theme());
                int variety = ((x * 7 + y * 13) ^ (x + y * 3)) % 16;
                tile_tex = tex_of_p1(kTidZone0 + zone * 16 + variety);
                // Fallback to legacy indoor tiles if zone tileset not loaded
                if (!tile_tex) {
                    variety = ((x * 7 + y * 13) ^ (x + y * 3)) % 6;
                    tile_tex = tex_of_p1(kTidIndoor0 + variety);
                }
            } else {
                tile_tex = tex_of_p1(kTidHazard);
                if (tile_tex && vis == 2) {
                    bool flicker = ((frame_count_ + x * 3 + y * 7) % 7) < 2;
                    Uint8 v = flicker ? 80 : 255;
                    SDL_SetTextureColorMod(tile_tex, v, v, 255);
                }
            }

            struct ZoneTint { uint8_t r, g, b; };
            static const ZoneTint zone_tints[] = {
                {255, 200, 160},  // Street      — warm orange
                {220, 160, 255},  // Slums       — neon purple
                {160, 200, 255},  // CorpLobby   — cold blue
                {100, 180, 255},  // CorpOffice  — deep blue
                {160, 255, 190},  // ServerFarm  — hacker green
                {130, 200, 130},  // Sewer       — dark green
                {255, 160, 160},  // Military    — blood red
                {100, 255, 255},  // BioLab      — toxic cyan
                {255,  80,  80},  // DeepGrid    — hot red
                {255, 255, 255},  // Core        — overload white
            };
            int theme_idx = static_cast<int>(state.current_theme());
            if (theme_idx < 0 || theme_idx > 9) theme_idx = 0;
            const auto& zt = zone_tints[theme_idx];

            if (tile_tex) {
                if (vis == 1)
                    SDL_SetTextureColorMod(tile_tex, 55, 55, 70);
                else if (t == game::TileType::Floor)
                    SDL_SetTextureColorMod(tile_tex, zt.r, zt.g, zt.b);
                else
                    SDL_SetTextureColorMod(tile_tex, 255, 255, 255);

                int hw = kTW / 2;
                SDL_Rect dst = {cx - hw, ty, kTW, kTH};
                SDL_RenderCopy(renderer_, tile_tex, nullptr, &dst);
            } else {
                fill_tile(cx, ty, kTW, kTH, kFloor);
                SDL_SetRenderDrawColor(renderer_, kFloorLine.r, kFloorLine.g, kFloorLine.b, kFloorLine.a);
                draw_tile_outline(cx, ty, kTW, kTH);
                draw_tile_lighting(cx, ty, kTW, kTH, t);
            }

            // Contact shadows AO (murs adjacents)
            if (vis == 2) {
                bool wall_nw = (x > 0) &&
                    (state.tile_at({x-1,y}) == game::TileType::Wall ||
                     state.tile_at({x-1,y}) == game::TileType::CoverHigh);
                bool wall_ne = (y > 0) &&
                    (state.tile_at({x,y-1}) == game::TileType::Wall ||
                     state.tile_at({x,y-1}) == game::TileType::CoverHigh);
                if (wall_nw || wall_ne) {
                    int hw = kTW/2, hh = kTH/2;
                    int shadow_rows = kTH * 3 / 4;
                    for (int row = 0; row < shadow_rows; ++row) {
                        float ft = 1.0f - (float)row / shadow_rows;
                        Uint8 alpha = static_cast<Uint8>(130.0f * ft * ft);
                        SDL_SetRenderDrawColor(renderer_, 0, 0, 8, alpha);
                        int mir = row <= hh ? row : kTH - row;
                        int span = hw * mir / (hh > 0 ? hh : 1);
                        if (wall_nw) SDL_RenderDrawLine(renderer_, cx-span, ty+row, cx, ty+row);
                        if (wall_ne) SDL_RenderDrawLine(renderer_, cx, ty+row, cx+span, ty+row);
                    }
                }
            }
        }
    }

    // ── Mise à jour animation joueur (avant le tri) ───────────────────────
    {
        const auto& player = state.player();
        player_moving_ = (player.position.x != last_player_pos_.x ||
                          player.position.y != last_player_pos_.y);
        last_player_pos_ = player.position;
        Uint32 now = SDL_GetTicks();
        if (player_moving_) {
            if (now - player_anim_ms_ >= 120) {
                player_anim_frame_ = (player_anim_frame_ + 1) % 6;
                player_anim_ms_ = now;
            }
        } else {
            player_anim_frame_ = 0;
        }
    }



    // ── Pass 2 : blocs + entités triés par profondeur iso (x + y) ─────────
    struct ZItem {
        float  depth;
        enum Kind : uint8_t { TILE, PICKUP, ENEMY, PLAYER } kind;
        int    ix, iy;   // coords tuile (TILE)
        int    eidx;     // index entité (ENEMY / PICKUP)
    };
    std::vector<ZItem> zitems;
    zitems.reserve(256);

    // Tuiles non-plates
    for (int y = 0; y < map.height; ++y)
        for (int x = 0; x < map.width; ++x) {
            if (fog.at(x,y) == 0) continue;
            auto t = state.tile_at({x,y});
            if (t == game::TileType::Floor || t == game::TileType::HazardElectric) continue;
            zitems.push_back({(float)(x+y), ZItem::TILE, x, y, -1});
        }

    // Pickups
    { int i = 0; for (const auto& pu : state.pickups()) {
        if (!pu.collected && fog.at(pu.position.x, pu.position.y) == 2)
            zitems.push_back({(float)(pu.position.x + pu.position.y) + 0.5f, ZItem::PICKUP, 0,0, i});
        ++i;
    }}

    // Ennemis
    { int i = 0; for (const auto& en : state.enemies()) {
        if (en.alive && fog.at(en.position.x, en.position.y) == 2)
            zitems.push_back({(float)(en.position.x + en.position.y) + 0.5f, ZItem::ENEMY, 0,0, i});
        ++i;
    }}

    // Joueur
    { const auto& pl = state.player();
      zitems.push_back({(float)(pl.position.x + pl.position.y) + 0.5f, ZItem::PLAYER, 0,0,-1}); }

    // Tri profondeur croissante
    std::sort(zitems.begin(), zitems.end(),
              [](const ZItem& a, const ZItem& b){ return a.depth < b.depth; });

    // lambda texture helper (réutilisable dans la boucle)
    auto tex_of = [&](int tid) -> SDL_Texture* {
        const TileDef *d = tileset_.get(tid);
        return d ? d->texture : nullptr;
    };

    for (const auto& zi : zitems) {

        // ── Tuile non-plate ────────────────────────────────────────────────
        if (zi.kind == ZItem::TILE) {
            int x = zi.ix, y = zi.iy;
            uint8_t vis = fog.at(x, y);
            auto sc = game::grid_to_isometric({x,y}, {kTW, kTH});
            int cx = world_to_screen_x(sc.x);
            int ty = world_to_screen_y(sc.y);
            if (cx < -kTW*2 || cx > kW+kTW*2 || ty < -kWallHeight*2 || ty > kH+kTH*2) continue;

            auto t = state.tile_at({x, y});
            SDL_Texture* tile_tex = nullptr;
            if (t == game::TileType::Wall) {
                tile_tex = ((x+y) % 3 == 0) ? tex_of(kTidWallNeon) : tex_of(kTidWall);
                if (!tile_tex) tile_tex = tex_of(kTidWall);
            }

            if (tile_tex) {
                if (vis == 1) SDL_SetTextureColorMod(tile_tex, 55, 55, 70);
                else          SDL_SetTextureColorMod(tile_tex, 255, 255, 255);

                int hw = kTW/2;
                int extrude = kWallHeight;
                if (t == game::TileType::CoverLow)  extrude = kWallHeight / 5;
                if (t == game::TileType::CoverHigh) extrude = kWallHeight / 2;
                if (t == game::TileType::Door)      extrude = kWallHeight * 3 / 4;

                SDL_Rect dst;
                SDL_SetTextureColorMod(tile_tex, 155, 140, 150);
                dst = {cx - hw, ty - extrude, kTW, kTH + extrude};
                SDL_RenderCopy(renderer_, tile_tex, nullptr, &dst);
                SDL_SetTextureColorMod(tile_tex, 255, 255, 255);
                dst = {cx - hw, ty - extrude, kTW, kTH};
                SDL_RenderCopy(renderer_, tile_tex, nullptr, &dst);

                int hh = kTH/2;
                SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 60);
                draw_tile_outline(cx, ty - extrude, kTW, kTH);
                SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 90);
                SDL_RenderDrawLine(renderer_, cx-hw, ty-extrude+hh, cx-hw, ty+hh);
                SDL_RenderDrawLine(renderer_, cx+hw, ty-extrude+hh, cx+hw, ty+hh);
                SDL_RenderDrawLine(renderer_, cx-hw, ty+hh, cx, ty+kTH);
                SDL_RenderDrawLine(renderer_, cx+hw, ty+hh, cx, ty+kTH);
                SDL_RenderDrawLine(renderer_, cx, ty-extrude+kTH, cx, ty+kTH);
                SDL_SetTextureColorMod(tile_tex, 255, 255, 255);
            } else {
                if (t == game::TileType::Wall) {
                    fill_tile_extruded(cx, ty - kWallHeight, kTW, kTH, kWallHeight,
                        kWallTop, kWallLeft, kWallRight);
                    SDL_SetRenderDrawColor(renderer_, kWallLine.r, kWallLine.g, kWallLine.b, 255);
                    draw_tile_outline(cx, ty - kWallHeight, kTW, kTH);
                    int hw = kTW/2, hh = kTH/2;
                    SDL_RenderDrawLine(renderer_, cx-hw, ty-kWallHeight+hh, cx-hw, ty+hh);
                    SDL_RenderDrawLine(renderer_, cx+hw, ty-kWallHeight+hh, cx+hw, ty+hh);
                    SDL_RenderDrawLine(renderer_, cx, ty-kWallHeight+kTH, cx, ty+kTH);
                } else {
                    SDL_Color fill_c = kFloor, line_c = kFloorLine;
                    switch (t) {
                        case game::TileType::Extraction:    fill_c = kExtraction; line_c = kExtrLine;  break;
                        case game::TileType::Terminal:      fill_c = kTerminal;   line_c = kTermLine;  break;
                        case game::TileType::HazardElectric:{
                            fill_c = kHazard;
                            int flicker = (SDL_GetTicks()/80 + x*7 + y*13) % 4;
                            line_c = flicker==0 ? SDL_Color{220,140,255,255} : kHazardLine;
                            break;
                        }
                        case game::TileType::CoverLow:      fill_c = kCoverLow;  line_c = kCoverLine; break;
                        case game::TileType::CoverHigh:     fill_c = {40,45,35,255}; line_c = {100,120,70,255}; break;
                        case game::TileType::Door:          fill_c = kDoor;       line_c = kDoorLine;  break;
                        case game::TileType::Vent:          fill_c = kVent;       line_c = kVentLine;  break;
                        default: break;
                    }
                    if (t == game::TileType::CoverLow || t == game::TileType::CoverHigh) {
                        int h = (t == game::TileType::CoverHigh) ? 12 : 6;
                        fill_tile_extruded(cx, ty-h, kTW, kTH, h, fill_c,
                            {static_cast<Uint8>(fill_c.r/2),   static_cast<Uint8>(fill_c.g/2),
                             static_cast<Uint8>(fill_c.b/2),   255},
                            {static_cast<Uint8>(fill_c.r*2/3), static_cast<Uint8>(fill_c.g*2/3),
                             static_cast<Uint8>(fill_c.b*2/3), 255});
                        SDL_SetRenderDrawColor(renderer_, line_c.r, line_c.g, line_c.b, line_c.a);
                        draw_tile_outline(cx, ty-h, kTW, kTH);
                    } else {
                        fill_tile(cx, ty, kTW, kTH, fill_c);
                        SDL_SetRenderDrawColor(renderer_, line_c.r, line_c.g, line_c.b, line_c.a);
                        draw_tile_outline(cx, ty, kTW, kTH);
                    }
                    draw_tile_lighting(cx, ty, kTW, kTH, t);
                }
                if (t == game::TileType::Extraction && vis == 2)
                    render_text(">> EXTRACT <<", cx - 48, ty - 12, kNeonCyan, font_small_);
            }
            continue;
        }

        // ── Pickup ────────────────────────────────────────────────────────
        if (zi.kind == ZItem::PICKUP) {
            const auto& pickup = state.pickups()[zi.eidx];
            auto sc = game::grid_to_isometric(pickup.position, {kTW, kTH});
            int cx = world_to_screen_x(sc.x);
            int cy = world_to_screen_y(sc.y) + kTH/2;
            draw_pickup_marker(cx, cy, pickup.type);
            render_text(pickup.name, cx-25, cy-20, kPickupCredits, font_small_);
            continue;
        }

        // ── Ennemi ────────────────────────────────────────────────────────
        if (zi.kind == ZItem::ENEMY) {
            const auto& enemy = state.enemies()[zi.eidx];
            auto sc = game::grid_to_isometric(enemy.position, {kTW, kTH});
            int cx = world_to_screen_x(sc.x);
            int cy = world_to_screen_y(sc.y) + kTH/2;

            // Boss: neon ring — orange P1, red/magenta P2 (faster + larger)
            if (enemy.is_boss) {
                bool p2 = (enemy.boss_phase >= 2);
                float speed = p2 ? 0.18f : 0.08f;
                int pulse = 180 + static_cast<int>(55.0f * std::sin(frame_count_ * speed));
                int r_min = p2 ? 30 : 28, r_max = p2 ? 40 : 34;
                SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
                for (int r = r_min; r <= r_max; ++r) {
                    int span = r_max - r_min + 1;
                    Uint8 a = static_cast<Uint8>(pulse * (r_max+1-r) / span);
                    if (p2) SDL_SetRenderDrawColor(renderer_, 255, 0, 120, a);
                    else    SDL_SetRenderDrawColor(renderer_, 255, 80, 0,  a);
                    for (int ag = 0; ag < 72; ++ag) {
                        float ang = ag * 3.14159f * 2.0f / 72.0f;
                        SDL_RenderDrawPoint(renderer_,
                            cx + static_cast<int>(r * std::cos(ang)),
                            cy + static_cast<int>(r * 0.5f * std::sin(ang)));
                    }
                }
                // Phase 2: second inner ring (electric arc effect)
                if (p2) {
                    int arc_r = 22 + static_cast<int>(4.0f * std::sin(frame_count_ * 0.25f));
                    SDL_SetRenderDrawColor(renderer_, 255, 60, 200, 90);
                    for (int ag = 0; ag < 48; ++ag) {
                        float ang = ag * 3.14159f * 2.0f / 48.0f;
                        SDL_RenderDrawPoint(renderer_,
                            cx + static_cast<int>(arc_r * std::cos(ang)),
                            cy + static_cast<int>(arc_r * 0.5f * std::sin(ang)));
                    }
                }
            }
            draw_enemy_sprite(cx, cy, enemy);
            const auto& arch = enemy.archetype();
            // HP bar — use max_hp_at_spawn for correct ratio (fixes base-HP bug)
            int bar_w = enemy.is_boss ? kTW : kTW/2;
            int max_ref = enemy.is_boss && enemy.max_hp_at_spawn > 0
                        ? enemy.max_hp_at_spawn : arch.hp;
            int hp_ratio = max_ref > 0 ? (enemy.current_hp * bar_w) / max_ref : 0;
            hp_ratio = std::max(0, std::min(hp_ratio, bar_w));
            SDL_Rect bg_bar {cx - bar_w/2, cy-42, bar_w, enemy.is_boss ? 7 : 5};
            SDL_Rect hp_bar {cx - bar_w/2, cy-42, hp_ratio, enemy.is_boss ? 7 : 5};
            SDL_SetRenderDrawColor(renderer_, 40, 10, 10, 200);
            SDL_RenderFillRect(renderer_, &bg_bar);
            SDL_Color ecol = enemy.alert ? kEnemyAlert : kEnemy;
            if (enemy.is_boss) {
                bool p2 = enemy.boss_phase >= 2;
                ecol = p2 ? SDL_Color{255, 0, 120, 255} : SDL_Color{255, 80, 0, 255};
            }
            SDL_SetRenderDrawColor(renderer_, ecol.r, ecol.g, ecol.b, 220);
            SDL_RenderFillRect(renderer_, &hp_bar);
            // Phase indicator pip on HP bar
            if (enemy.is_boss && enemy.boss_phase >= 2) {
                int mid = cx - bar_w/2 + bar_w/2;
                SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 180);
                SDL_RenderDrawLine(renderer_, mid, cy-42, mid, cy-42+7);
            }
            // Boss name
            std::string ename;
            SDL_Color name_col = ecol;
            if (enemy.is_boss) {
                if (enemy.boss_phase >= 2)
                    ename = "!! " + std::string(arch.name) + " !!" ;
                else
                    ename = ">> " + std::string(arch.name) + " <<";
            } else {
                ename = std::string(arch.name);
            }
            render_text(ename, cx - (enemy.is_boss ? 48 : 30), cy-54, name_col, font_small_);
            // Phase 2 label
            if (enemy.is_boss && enemy.boss_phase >= 2) {
                bool blink = (SDL_GetTicks() / 250) % 2 == 0;
                if (blink) render_text("PHASE 2", cx - 22, cy - 66, {255, 0, 120, 255}, font_small_);
            }
            continue;
        }

        // ── Joueur ────────────────────────────────────────────────────────
        {
            const auto& player = state.player();
            auto sc = game::grid_to_isometric(player.position, {kTW, kTH});
            int cx = world_to_screen_x(sc.x);
            int cy = world_to_screen_y(sc.y) + kTH/2;
            int dir = player.facing;

            SDL_Texture* sprite = nullptr;
            if (dir >= 0 && dir < 8) {
                if (player_moving_ && tex_player_run_[dir][player_anim_frame_])
                    sprite = tex_player_run_[dir][player_anim_frame_];
                else if (tex_player_[dir])
                    sprite = tex_player_[dir];
            }
            if (sprite) {
                int tex_w = 0, tex_h = 0;
                SDL_QueryTexture(sprite, nullptr, nullptr, &tex_w, &tex_h);
                int draw_h = kTH + 24;
                int draw_w = (tex_w * draw_h) / (tex_h > 0 ? tex_h : 1);
                SDL_Rect dst {cx - draw_w/2, cy - draw_h + 6, draw_w, draw_h};
                draw_shadow(cx, cy + 4, draw_w * 2/3, 8);
                SDL_RenderCopy(renderer_, sprite, nullptr, &dst);
            } else {
                draw_player_sprite(cx, cy, player);
            }
            render_text(player.codename, cx-20, cy-kTH-20, kNeonCyan, font_hud_);
        }
    } // end zitems


    // ── Projectiles ─────────────────────────────────────────────────────────
    draw_projectiles(state);

    // ── Particles ────────────────────────────────────────────────────────────
    draw_particles(state);

    // ── Fog of War overlay ──────────────────────────────────────────────────
    draw_fog_of_war(state);

    // ── HUD ─────────────────────────────────────────────────────────────────
    draw_hud_panel(state);
    draw_stats_panel(state);

    if (!state.is_game_over()) {
        draw_minimap(state);
        draw_controls_legend(state);
    }

    if (state.is_game_over())
        draw_end_state_overlay(state);

    // Post-processing
    draw_scanlines();
    draw_rain();

    // Pause menu overlay (drawn last, on top of everything)
    if (state.phase() == game::GamePhase::Paused)
        draw_pause_menu(pause_selected_);

    // Zone intro overlay (shown for ~3 seconds on level enter)
    if (state.zone_intro_timer() > 0)
        draw_zone_intro(state);

    // OMEGA DIRECTIVE — purge countdown overlay (level 100)
    if (state.purge_countdown() > 0)
        draw_purge_countdown(state);

    SDL_RenderPresent(renderer_);
}

// ============================================================================
// ZONE INTRO OVERLAY
// ============================================================================

void SdlRenderer::draw_zone_intro(const game::GameState& state) {
    int timer = state.zone_intro_timer();
    if (timer <= 0) return;

    // Alpha: full for first 120 ticks, fade out over last 60
    int alpha = 220;
    if (timer < 60) alpha = 220 * timer / 60;
    Uint8 a = static_cast<Uint8>(alpha);

    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 4, a);
    SDL_Rect overlay {0, 0, kW, kH};
    SDL_RenderFillRect(renderer_, &overlay);

    // Zone info
    struct ZoneInfo { const char* level_tag; const char* title; const char* flavor; SDL_Color color; };
    static const ZoneInfo zones[] = {
        { "ZONE A-1", "// STREET ZONE //",     "Territoire de gang. Restez arme.",             {255, 130,  30, 255} },
        { "ZONE A-2", "// LOWER SLUMS //",     "Les oublies du systeme. Survivez.",             {200,  80, 255, 255} },
        { "ZONE B-1", "// CORP LOBBY //",      "Securite corporative de base. Entrez.",         { 50, 160, 255, 255} },
        { "ZONE B-2", "// CORP OFFICES //",    "Etages superieurs. Elite en attente.",          { 20, 120, 220, 255} },
        { "ZONE C-1", "// SERVER FARM //",     "Defenses automatisees actives.",                { 50, 220, 100, 255} },
        { "ZONE C-2", "// SEWER NETWORK //",   "Canaux souterrains. Visibilite reduite.",       {100, 180,  80, 255} },
        { "ZONE D-1", "// MILITARY SECTOR //", "Zone militaire. Armement lourd.",               {220,  60,  60, 255} },
        { "ZONE D-2", "// BIO-LAB //",         "Recherches interdites. Ne touchez rien.",       { 50, 230, 230, 255} },
        { "ZONE E-1", "// DEEP GRID //",       "Aucune extraction. En avant ou mourir.",        {255,  40,  40, 255} },
        { "ZONE E-2", "// CORPORATE CORE //",  "Coeur du systeme. Mission finale. Terminez.",   {255, 255, 255, 255} },
    };

    int idx = static_cast<int>(state.current_theme());
    if (idx < 0 || idx > 9) idx = 0;
    const auto& zi = zones[idx];
    SDL_Color col = zi.color;
    col.a = a;
    SDL_Color dim {180, 180, 180, a};

    // Level number
    std::string lvl_str = "LEVEL " + std::to_string(state.current_level());
    render_text_centered(lvl_str, kH / 2 - 80, dim, font_hud_);

    // Zone title (big)
    render_text_centered(zi.title, kH / 2 - 48, col, font_title_);

    // Separator line
    SDL_SetRenderDrawColor(renderer_, col.r, col.g, col.b, static_cast<Uint8>(alpha / 2));
    SDL_RenderDrawLine(renderer_, kW / 2 - 200, kH / 2 - 10, kW / 2 + 200, kH / 2 - 10);

    // Flavor text
    render_text_centered(zi.flavor, kH / 2 + 10, dim, font_hud_);

    // Boss warning (blink every 20 ticks)
    if (game::is_boss_level(state.current_level()) && (timer / 20) % 2 == 0) {
        SDL_Color red {255, 40, 40, a};
        render_text_centered(">> BOSS INCOMING <<", kH / 2 + 50, red, font_title_);
    }
}

// ============================================================================
// PERK SELECTION SCREEN
// ============================================================================

void SdlRenderer::draw_perk_select(const game::GameState& state, int selected) {
    // Dark background
    SDL_SetRenderDrawColor(renderer_, 2, 4, 10, 255);
    SDL_RenderClear(renderer_);

    // Grid lines
    SDL_SetRenderDrawColor(renderer_, 12, 20, 35, 255);
    for (int y = 0; y < kH; y += 40) SDL_RenderDrawLine(renderer_, 0, y, kW, y);
    for (int x = 0; x < kW; x += 40) SDL_RenderDrawLine(renderer_, x, 0, x, kH);

    // Title
    render_text_centered("// INTERFACE NEURALE — UPGRADE DISPONIBLE //", 55, {255, 80, 0, 255}, font_hud_);
    render_text_centered("CHOISISSEZ UN IMPLANT", 85, {0, 220, 255, 255}, font_title_);

    // Level info
    std::string lvl_info = "NIVEAU " + std::to_string(state.current_level())
        + "  |  HP " + std::to_string(state.player().derived.current_hp)
        + "/" + std::to_string(state.player().derived.max_hp)
        + "  |  PERKS ACTIFS : " + std::to_string(state.active_perks().size());
    render_text_centered(lvl_info, 118, {120, 120, 140, 255}, font_hud_);

    const game::Perk* perks = state.offered_perks();

    // 3 cards
    constexpr int card_w = 280, card_h = 200;
    constexpr int card_y = 200;
    const int card_xs[3] = {
        kW/2 - card_w/2 - card_w - 30,
        kW/2 - card_w/2,
        kW/2 + card_w/2 + 30
    };

    for (int i = 0; i < 3; ++i) {
        int cx = card_xs[i];
        bool sel = (i == selected);

        SDL_Rect card {cx, card_y, card_w, card_h};
        SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

        // Card background
        SDL_SetRenderDrawColor(renderer_, sel ? 0 : 4, sel ? 12 : 8, sel ? 25 : 16, 230);
        SDL_RenderFillRect(renderer_, &card);

        // Card border — corner brackets for pixel look
        SDL_Color border = sel ? SDL_Color{0, 220, 255, 255} : SDL_Color{40, 60, 80, 255};
        SDL_SetRenderDrawColor(renderer_, border.r, border.g, border.b, sel ? 60 : 20);
        SDL_RenderDrawRect(renderer_, &card);
        draw_corner_brackets(card, border, sel ? 18 : 12);
        // Selected: magenta inner frame accent
        if (sel) {
            SDL_Rect inner2 {cx+3, card_y+3, card_w-6, card_h-6};
            SDL_SetRenderDrawColor(renderer_, kNeonMagenta.r, kNeonMagenta.g, kNeonMagenta.b, 30);
            SDL_RenderDrawRect(renderer_, &inner2);
        }

        // Number badge (corner)
        std::string num = std::to_string(i+1);
        render_text("[" + num + "]", cx + 10, card_y + 10, sel ? SDL_Color{0,220,255,255} : SDL_Color{80,100,120,255}, font_hud_);

        // Perk icon (PixelLab 32x32) — centered in card top area
        {
            int icon_idx = -1;
            for (int k = 0; k < game::PERK_POOL_SIZE; ++k)
                if (game::PERK_POOL[k].name == perks[i].name) { icon_idx = k; break; }
            if (icon_idx >= 0 && icon_idx < 12 && tex_icon_perk_[icon_idx]) {
                SDL_Rect icon_dst { cx + card_w/2 - 20, card_y + 8, 40, 40 };
                if (sel) SDL_SetTextureColorMod(tex_icon_perk_[icon_idx], 255, 255, 255);
                else     SDL_SetTextureColorMod(tex_icon_perk_[icon_idx], 160, 180, 200);
                SDL_RenderCopy(renderer_, tex_icon_perk_[icon_idx], nullptr, &icon_dst);
                SDL_SetTextureColorMod(tex_icon_perk_[icon_idx], 255, 255, 255);
            }
        }

        // Perk name
        render_text(std::string(perks[i].name), cx + 14, card_y + 52,
            sel ? SDL_Color{255,255,255,255} : SDL_Color{160,180,200,255}, font_title_);

        // Separator line
        SDL_SetRenderDrawColor(renderer_, border.r, border.g, border.b, 80);
        SDL_RenderDrawLine(renderer_, cx+10, card_y+80, cx+card_w-10, card_y+80);

        // Description
        render_text(std::string(perks[i].description), cx + 14, card_y + 100,
            sel ? SDL_Color{0,220,255,255} : SDL_Color{100,130,160,255}, font_hud_);

        // Effect icon
        const char* icons[] = {"[HP]","[ARM]","[ATK]","[ACC]","[REG]","[AMM]","[XP]"};
        int eff = static_cast<int>(perks[i].effect);
        if (eff >= 0 && eff < 7)
            render_text(icons[eff], cx + 14, card_y + 140,
                sel ? SDL_Color{255,180,0,255} : SDL_Color{80,100,80,255}, font_hud_);

        // Value
        std::string val = "+" + std::to_string(perks[i].value);
        render_text(val, cx + card_w - 60, card_y + 140,
            sel ? SDL_Color{0,255,100,255} : SDL_Color{60,100,60,255}, font_title_);
    }

    // Controls hint
    if ((SDL_GetTicks() / 700) % 2 == 0)
        render_text_centered("< > naviguer   |   ENTREE confirmer   |   1 / 2 / 3 selection directe",
            card_y + card_h + 40, {60, 100, 140, 255}, font_hud_);

    // Active perks list
    if (!state.active_perks().empty()) {
        render_text("IMPLANTS ACTIFS :", kW/2 - 300, card_y + card_h + 90, {255,80,0,200}, font_hud_);
        int px = kW/2 - 300, py = card_y + card_h + 110;
        for (const auto& p : state.active_perks()) {
            render_text(std::string("• ") + p.name, px, py, {120, 160, 180, 255}, font_hud_);
            px += 210;
            if (px > kW - 200) { px = kW/2 - 300; py += 20; }
        }
    }

    draw_scanlines();
    SDL_RenderPresent(renderer_);
}


// ============================================================================
// OMEGA DIRECTIVE — PURGE COUNTDOWN HUD (level 100 instakill)
// ============================================================================

void SdlRenderer::draw_purge_countdown(const game::GameState& state) {
    int t = state.purge_countdown();
    if (t <= 0) return;

    // Seconds left (round up)
    int secs = (t + 59) / 60;

    // Blink fast in last 3 seconds
    bool blink_on = (t > 180) || ((t / 15) % 2 == 0);
    if (!blink_on) return;

    // Alpha: full all the time but pulse with blink
    Uint8 a = (t <= 180) ? 255 : 180;

    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

    // Red strip at top
    SDL_SetRenderDrawColor(renderer_, 180, 0, 0, a);
    SDL_Rect bar {0, 0, kW, 32};
    SDL_RenderFillRect(renderer_, &bar);

    SDL_Color red   {255,  40,  40, 255};
    SDL_Color white {255, 255, 255, 255};

    std::string title = "// OMEGA DIRECTIVE — PURGE NEURALE //";
    render_text_centered(title, 6, red, font_hud_);

    std::string timer_str = "SYSTEME ACTIF DANS : " + std::to_string(secs) + "s";
    if (secs <= 3) timer_str = "!!! PURGE IMMINENTE : " + std::to_string(secs) + "s !!!";

    render_text_centered(timer_str, 16, white, font_hud_);
}


}

namespace cp2027::core {

// ============================================================================
// RUN SUMMARY
// ============================================================================

void SdlRenderer::draw_run_summary(const game::GameState& state) {
    SDL_SetRenderDrawColor(renderer_, 2, 4, 10, 255);
    SDL_RenderClear(renderer_);
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

    // Grid bg
    SDL_SetRenderDrawColor(renderer_, 10, 18, 30, 255);
    for (int y = 0; y < kH; y += 40) SDL_RenderDrawLine(renderer_, 0, y, kW, y);
    for (int x = 0; x < kW; x += 40) SDL_RenderDrawLine(renderer_, x, 0, x, kH);

    // Header
    render_text_centered("// POST-MISSION REPORT //", 50, {255, 60, 60, 255}, font_title_);
    SDL_SetRenderDrawColor(renderer_, 255, 60, 60, 60);
    SDL_RenderDrawLine(renderer_, kW/2-220, 80, kW/2+220, 80);

    // Stats panel
    const auto& pl = state.player();
    const auto& meta = state.meta();

    SDL_Rect box { kW/2-240, 100, 480, 240 };
    SDL_SetRenderDrawColor(renderer_, 5, 10, 20, 230);
    SDL_RenderFillRect(renderer_, &box);
    draw_corner_brackets(box, {255, 60, 60, 255}, 18);

    int ly = 120;
    auto row = [&](const char* label, const std::string& val, SDL_Color vc) {
        render_text(label, kW/2-220, ly, kTextDim, font_hud_);
        render_text(val,   kW/2-80,  ly, vc,       font_hud_);
        ly += 22;
    };
    row("NIVEAU ATTEINT :", std::to_string(state.current_level()), kNeonCyan);
    row("MEILLEUR NIVEAU:", std::to_string(meta.best_level),        {0, 200, 120, 255});
    row("KILLS          :", std::to_string(pl.kills),               kNeonOrange);
    row("TOTAL KILLS    :", std::to_string(meta.total_kills + pl.kills), {180, 180, 60, 255});
    row("RUNS EFFECTUES :", std::to_string(meta.total_runs),        kTextDim);

    // REP earned
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 40);
    SDL_RenderDrawLine(renderer_, kW/2-220, ly+4, kW/2+220, ly+4);
    ly += 14;
    render_text("REP GAGNES     :", kW/2-220, ly, kTextDim, font_hud_);
    render_text("+" + std::to_string(state.last_run_rep()), kW/2-80, ly, {255, 220, 0, 255}, font_title_);
    ly += 26;
    render_text("TOTAL REP      :", kW/2-220, ly, kTextDim, font_hud_);
    render_text(std::to_string(meta.rep), kW/2-80, ly, {255, 220, 0, 255}, font_hud_);

    // Controls
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 35);
    SDL_RenderDrawLine(renderer_, 60, kH-55, kW-60, kH-55);
    render_text_centered("ENTREE  Nouveau run   |   M  Meta-Shop (depenser les REP)", kH-38, kTextDim, font_hud_);

    draw_scanlines();
    SDL_RenderPresent(renderer_);
}

// ============================================================================
// META-PROGRESSION SHOP
// ============================================================================

void SdlRenderer::draw_meta_screen(const game::GameState& state) {
    SDL_SetRenderDrawColor(renderer_, 2, 5, 15, 255);
    SDL_RenderClear(renderer_);
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

    // Fine grid
    SDL_SetRenderDrawColor(renderer_, 0, 30, 50, 38);
    for (int y = 0; y < kH; y += 20) SDL_RenderDrawLine(renderer_, 0, y, kW, y);
    for (int x = 0; x < kW; x += 20) SDL_RenderDrawLine(renderer_, x, 0, x, kH);

    // Hex columns
    draw_hex_column(8, 80, 560, 0xA2, 40);
    draw_hex_column(kW-48, 80, 560, 0x71, 40);

    // Header
    render_text_centered("// NEURAL MARKET — META PROGRESSION //", 22, {255, 220, 0, 200}, font_small_);
    render_text_centered("IMPLANTS PERMANENTS", 42, {255, 220, 0, 255}, font_title_);
    SDL_SetRenderDrawColor(renderer_, 255, 220, 0, 60);
    SDL_RenderDrawLine(renderer_, kW/2-280, 72, kW/2+280, 72);

    // REP balance
    const auto& meta = state.meta();
    std::string rep_str = "REP : " + std::to_string(meta.rep);
    render_text(rep_str, kW-200, 22, {255, 220, 0, 255}, font_title_);

    // Unlock cards — 3 per row
    constexpr int card_w = 340, card_h = 110, cols = 3;
    constexpr int margin_x_base = 30;
    int gap = (kW - cols*card_w - 2*margin_x_base) / (cols-1);

    Uint32 t = SDL_GetTicks();

    for (int i = 0; i < game::META_UNLOCK_COUNT; ++i) {
        const auto& u = game::META_UNLOCKS[i];
        int col = i % cols, row = i / cols;
        int x = margin_x_base + col*(card_w + gap);
        int y = 90 + row*(card_h + 12);
        SDL_Rect box {x, y, card_w, card_h};

        bool owned    = meta.has_unlock(u.id);
        bool can_buy  = !owned && meta.rep >= u.rep_cost;
        bool selected = (meta_shop_selected_ == i);

        SDL_Color accent = owned    ? SDL_Color{0, 160, 60, 255}
                         : can_buy  ? SDL_Color{255, 220, 0, 255}
                                    : SDL_Color{80, 80, 80, 255};

        // Card bg
        SDL_SetRenderDrawColor(renderer_,
            owned ? 2 : (can_buy ? 8 : 3),
            owned ? 16: (can_buy ? 14: 5),
            owned ? 6 : (can_buy ? 4 : 12), 220);
        SDL_RenderFillRect(renderer_, &box);

        // Glow on selected
        if (selected && can_buy) {
            int sweep = (t / 16) % (card_h + 10);
            if (sweep < card_h) {
                SDL_SetRenderDrawColor(renderer_, accent.r, accent.g, accent.b, 18);
                SDL_RenderDrawLine(renderer_, x+2, y+sweep, x+card_w-2, y+sweep);
            }
        }

        draw_corner_brackets(box, accent, selected ? 14 : 10);

        // Name
        SDL_Color nc = owned ? SDL_Color{0,220,100,255} : (can_buy ? SDL_Color{255,220,0,255} : SDL_Color{100,100,100,255});
        render_text(u.name, x+12, y+10, nc, font_title_);

        // Description
        render_text(u.description, x+12, y+34, can_buy || owned ? kTextWhite : SDL_Color{80,80,80,255}, font_hud_);

        // Cost / owned
        if (owned) {
            render_text("[INSTALLE]", x+12, y+58, {0, 220, 100, 255}, font_hud_);
        } else {
            std::string cost_str = std::to_string(u.rep_cost) + " REP";
            render_text(cost_str, x+12, y+58,
                can_buy ? SDL_Color{255,220,0,255} : SDL_Color{120,80,80,255}, font_hud_);
            if (!can_buy) render_text("FONDS INSUFFISANTS", x+card_w-190, y+58, {80,50,50,255}, font_small_);
        }

        // Selection indicator
        if (selected && can_buy) {
            bool blink = (t / 400) % 2 == 0;
            if (blink) render_text(">", x+card_w-22, y+card_h/2-8, accent, font_title_);
        }
    }

    // Controls
    SDL_SetRenderDrawColor(renderer_, 255, 220, 0, 35);
    SDL_RenderDrawLine(renderer_, 60, kH-50, kW-60, kH-50);
    render_text_centered("FLECHES  Naviguer   |   ENTREE  Acheter   |   ESC  Retour", kH-34, kTextDim, font_hud_);

    draw_scanlines();
    SDL_RenderPresent(renderer_);
}

}  // namespace cp2027::core
