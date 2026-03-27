#include "cp2027/core/sdl_renderer.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>

#include "cp2027/game/isometric.hpp"
#include "cp2027/rpg/cyberware.hpp"

namespace cp2027::core {

namespace {

constexpr int kW  = 1280;
constexpr int kH = 720;
constexpr int kTW    = 56;
constexpr int kTH   = 28;
constexpr int kWallHeight = 18; // 2.5D wall extrusion height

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

SdlRenderer::~SdlRenderer() {
    if (font_hud_) TTF_CloseFont(font_hud_);
    if (font_title_) TTF_CloseFont(font_title_);
    if (font_small_) TTF_CloseFont(font_small_);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    TTF_Quit();
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool SdlRenderer::initialize() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return false;
    if (TTF_Init() != 0) return false;

    constexpr int nFont = sizeof(kFontPaths) / sizeof(kFontPaths[0]);
    constexpr int nBold = sizeof(kFontBoldPaths) / sizeof(kFontBoldPaths[0]);
    font_hud_   = try_load_font(kFontPaths, nFont, 13);
    font_title_ = try_load_font(kFontBoldPaths, nBold, 19);
    font_small_ = try_load_font(kFontPaths, nFont, 11);

    window_ = SDL_CreateWindow("CYBERPUNK 2027 — MERGED v2.0 (2.5D)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, kW, kH, SDL_WINDOW_SHOWN);
    if (!window_) return false;

    renderer_ = SDL_CreateRenderer(window_, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) return false;

    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    return true;
}

bool SdlRenderer::poll_events(bool& should_quit) {
    SDL_Event event;
    while (SDL_PollEvent(&event))
        if (event.type == SDL_QUIT) should_quit = true;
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
    return static_cast<int>(kH / 2 - cam_y_ + wy - 60 + shake_y_);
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
    SDL_Color body_color = enemy.alert ? kEnemyAlert : kEnemy;
    bool is_drone = (arch.type == rpg::EnemyType::SentinelDrone
                  || arch.type == rpg::EnemyType::TurretBot);

    if (is_drone) {
        // Drone: diamond/angular shape
        SDL_SetRenderDrawColor(renderer_, body_color.r, body_color.g, body_color.b, 255);
        for (int y = -10; y <= 0; ++y) {
            int half = (10 + y); // Diamond
            if (half < 0) half = -half;
            half = 6 - half / 2;
            if (half < 1) half = 1;
            SDL_RenderDrawLine(renderer_, cx - half, cy + y, cx + half, cy + y);
        }
        // Eye
        SDL_SetRenderDrawColor(renderer_, 255, 50, 50, 255);
        SDL_RenderDrawPoint(renderer_, cx, cy - 6);
        SDL_RenderDrawPoint(renderer_, cx + 1, cy - 6);
        // Antenna
        SDL_SetRenderDrawColor(renderer_, 150, 150, 150, 200);
        SDL_RenderDrawLine(renderer_, cx, cy - 10, cx, cy - 15);
    } else {
        // Humanoid enemy
        SDL_SetRenderDrawColor(renderer_, body_color.r, body_color.g, body_color.b, 255);
        for (int y = -16; y <= -2; ++y) {
            float t = static_cast<float>(y + 16) / 14.0f;
            int half_w = static_cast<int>(2 + t * 4);
            SDL_RenderDrawLine(renderer_, cx - half_w, cy + y, cx + half_w, cy + y);
        }
        // Head
        for (int dy = -3; dy <= 3; ++dy)
            for (int dx = -3; dx <= 3; ++dx)
                if (dx*dx + dy*dy <= 9)
                    SDL_RenderDrawPoint(renderer_, cx + dx, cy - 19 + dy);
        // Legs
        SDL_RenderDrawLine(renderer_, cx - 2, cy - 2, cx - 4, cy + 4);
        SDL_RenderDrawLine(renderer_, cx + 2, cy - 2, cx + 4, cy + 4);
    }

    // Alert indicator
    if (enemy.alert) {
        Uint32 t = SDL_GetTicks();
        if ((t / 300) % 2 == 0) {
            render_text("!", cx - 2, cy - 30, {255, 50, 50, 255}, font_hud_);
        }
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
            if (cx < -kTW || cx > kW + kTW || ty < -50 || ty > kH + 50) continue;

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

void SdlRenderer::draw_title_screen() {
    SDL_SetRenderDrawColor(renderer_, kBg.r, kBg.g, kBg.b, 255);
    SDL_RenderClear(renderer_);

    SDL_SetRenderDrawColor(renderer_, 18, 30, 48, 255);
    for (int y = 0; y < kH; y += 40)
        SDL_RenderDrawLine(renderer_, 0, y, kW, y);
    for (int x = 0; x < kW; x += 40)
        SDL_RenderDrawLine(renderer_, x, 0, x, kH);

    SDL_Rect frame {kW / 2 - 380, 140, 760, 420};
    SDL_SetRenderDrawColor(renderer_, 4, 6, 16, 230);
    SDL_RenderFillRect(renderer_, &frame);
    draw_neon_border(frame, kNeonCyan, 3);

    render_text_centered("CYBERPUNK 2027", 165, kNeonCyan, font_title_);
    render_text_centered("//  M E R G E D   2 . 5 D   E D I T I O N  //", 195, kNeonOrange, font_hud_);

    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 80);
    SDL_RenderDrawLine(renderer_, kW / 2 - 300, 225, kW / 2 + 300, 225);

    render_text_centered("Murs extrudes 2.5D | Camera dynamique | Fog of War", 245, kTextWhite, font_hud_);
    render_text_centered("Projectiles visibles | Screen Shake | Sprites 2.5D", 265, kTextWhite, font_hud_);
    render_text_centered("Systeme CP2020 complet | 16 armes | 13 cyberware", 285, kTextWhite, font_hud_);
    render_text_centered("Generation procedurale BSP infinie", 305, kTextWhite, font_hud_);
    render_text_centered("Eclairage neon dynamique | Pluie | Scanlines CRT", 325, kTextWhite, font_hud_);

    SDL_SetRenderDrawColor(renderer_, kNeonMagenta.r, kNeonMagenta.g, kNeonMagenta.b, 60);
    SDL_RenderDrawLine(renderer_, kW / 2 - 300, 355, kW / 2 + 300, 355);

    render_text_centered("ZQSD: Move  ESPACE: Attack  TAB: Switch Weapon  ESC: Quit", 370, kTextDim, font_hud_);

    if ((SDL_GetTicks() / 600) % 2 == 0)
        render_text_centered("[ ENTREE pour choisir votre ROLE ]", 430, kNeonCyan, font_title_);

    render_text_centered("ESAIP B2 - Projet Applicatif 2025-2026 - MERGED 2.5D EDITION",
        kH - 40, kTextDim, font_hud_);
    render_text_centered("Tristan MEHANDIA | Hugo VAVASSEUR | Alexandre PINAULT | Arthur LE FLOCH",
        kH - 22, kTextDim, font_hud_);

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

    SDL_SetRenderDrawColor(renderer_, 12, 20, 35, 255);
    for (int y = 0; y < kH; y += 40)
        SDL_RenderDrawLine(renderer_, 0, y, kW, y);
    for (int x = 0; x < kW; x += 40)
        SDL_RenderDrawLine(renderer_, x, 0, x, kH);

    render_text_centered("// SELECTION DU ROLE //", 30, kNeonCyan, font_title_);

    const auto selected = state.selected_role();
    for (int i = 0; i < static_cast<int>(rpg::Role::COUNT); ++i) {
        auto role = static_cast<rpg::Role>(i);
        const auto& info = rpg::role_info(role);
        bool is_sel = (role == selected);

        int x = 80 + (i % 3) * 400;
        int y = 80 + (i / 3) * 260;
        SDL_Rect box {x, y, 360, 230};

        if (is_sel) {
            SDL_SetRenderDrawColor(renderer_, 10, 25, 40, 240);
            SDL_RenderFillRect(renderer_, &box);
            draw_neon_border(box, kNeonCyan, 3);
        } else {
            SDL_SetRenderDrawColor(renderer_, 6, 10, 20, 200);
            SDL_RenderFillRect(renderer_, &box);
            SDL_SetRenderDrawColor(renderer_, 40, 50, 65, 200);
            SDL_RenderDrawRect(renderer_, &box);
        }

        render_text(std::string(info.name), x + 15, y + 10, is_sel ? kNeonCyan : kTextDim, font_title_);
        render_text(std::string(info.description), x + 15, y + 38, kTextWhite, font_hud_);
        render_text("Ability: " + std::string(info.ability), x + 15, y + 60, kNeonOrange, font_hud_);
        render_text("Primary: " + std::string(rpg::stat_name(info.primary_stat))
            + "  Secondary: " + std::string(rpg::stat_name(info.secondary_stat)),
            x + 15, y + 90, kTextDim, font_small_);

        std::ostringstream bonus;
        bonus << "HP+" << info.hp_bonus << "  ATK+" << info.attack_bonus
              << "  DEF+" << info.defense_bonus << "  TECH+" << info.tech_bonus;
        render_text(bonus.str(), x + 15, y + 110, kTextDim, font_small_);

        const char* equip = "";
        switch (role) {
            case rpg::Role::Solo: equip = "Monokatana + Heavy Pistol"; break;
            case rpg::Role::Netrunner: equip = "Light Pistol + Knife"; break;
            case rpg::Role::Techie: equip = "Medium SMG + Stun Baton"; break;
            case rpg::Role::Fixer: equip = "Heavy Pistol + Knife"; break;
            case rpg::Role::Nomad: equip = "Assault Rifle + Monoblade"; break;
            case rpg::Role::MedTech: equip = "Light Pistol + Stun Baton"; break;
            default: equip = "Monoblade + Pistol"; break;
        }
        render_text("Equip: " + std::string(equip), x + 15, y + 135, kNeonGreen, font_small_);

        if (is_sel)
            render_text(">> SELECTED <<", x + 15, y + 170,
                ((SDL_GetTicks() / 400) % 2 == 0) ? kNeonCyan : kNeonMagenta, font_hud_);
    }

    render_text_centered("Gauche/Droite: Changer  |  ENTREE: Confirmer  |  ESC: Retour",
        kH - 30, kTextDim, font_hud_);

    draw_scanlines();
    SDL_RenderPresent(renderer_);
}

// ============================================================================
// HUD
// ============================================================================

void SdlRenderer::draw_hud_panel(const game::GameState& state) {
    const auto& player = state.player();
    const auto& ri = rpg::role_info(player.role);

    SDL_Rect panel {16, 16, 340, 190};
    SDL_SetRenderDrawColor(renderer_, kPanelBg.r, kPanelBg.g, kPanelBg.b, kPanelBg.a);
    SDL_RenderFillRect(renderer_, &panel);
    draw_neon_border(panel, kNeonCyan, 1);

    render_text("// " + player.codename + " — " + std::string(ri.name)
        + " [N" + std::to_string(state.current_level()) + "]", 26, 22, kNeonCyan, font_title_);

    // HP
    render_text("HP", 26, 50, kTextDim, font_hud_);
    SDL_Rect hp_bg {55, 50, 220, 14};
    int hp_w = player.derived.max_hp > 0
        ? std::max(0, (player.derived.current_hp * 220) / player.derived.max_hp) : 0;
    SDL_Rect hp_bar {55, 50, hp_w, 14};
    SDL_SetRenderDrawColor(renderer_, 20, 20, 30, 200);
    SDL_RenderFillRect(renderer_, &hp_bg);
    if (player.derived.current_hp > player.derived.max_hp * 0.6f)
        SDL_SetRenderDrawColor(renderer_, 0, 210, 130, 255);
    else if (player.derived.current_hp > player.derived.max_hp * 0.3f)
        SDL_SetRenderDrawColor(renderer_, 255, 140, 0, 255);
    else
        SDL_SetRenderDrawColor(renderer_, 210, 30, 30, 255);
    SDL_RenderFillRect(renderer_, &hp_bar);
    render_text(std::to_string(player.derived.current_hp) + "/"
        + std::to_string(player.derived.max_hp), 282, 50, kTextWhite, font_hud_);

    // Humanity
    render_text("HUM", 26, 68, kTextDim, font_hud_);
    SDL_Rect hum_bg {55, 68, 220, 14};
    int hum_w = player.derived.max_humanity > 0
        ? std::max(0, (player.derived.humanity * 220) / player.derived.max_humanity) : 220;
    SDL_Rect hum_bar {55, 68, hum_w, 14};
    SDL_SetRenderDrawColor(renderer_, 20, 20, 30, 200);
    SDL_RenderFillRect(renderer_, &hum_bg);
    auto cs = rpg::get_cyberpsychosis_state(player.derived.humanity, player.derived.max_humanity);
    switch (cs) {
        case rpg::CyberpsychosisState::Stable:    SDL_SetRenderDrawColor(renderer_, 40, 110, 255, 255); break;
        case rpg::CyberpsychosisState::Stressed:   SDL_SetRenderDrawColor(renderer_, 200, 200, 0, 255); break;
        case rpg::CyberpsychosisState::Unstable:   SDL_SetRenderDrawColor(renderer_, 255, 140, 0, 255); break;
        case rpg::CyberpsychosisState::Borderline: SDL_SetRenderDrawColor(renderer_, 255, 50, 50, 255); break;
        case rpg::CyberpsychosisState::Cyberpsycho:SDL_SetRenderDrawColor(renderer_, 255, 0, 0, 255); break;
    }
    SDL_RenderFillRect(renderer_, &hum_bar);
    render_text(std::to_string(player.derived.humanity) + "/"
        + std::to_string(player.derived.max_humanity), 282, 68, kTextWhite, font_hud_);

    auto wid = player.active_weapon();
    const auto& wpn = rpg::weapon_data(wid);
    std::string ws = "WPN: " + std::string(wpn.name);
    if (wpn.mag_size > 0) ws += " [" + std::to_string(player.active_ammo()) + "]";
    render_text(ws, 26, 90, kNeonOrange, font_hud_);

    if (player.attack_cooldown > 0)
        render_text("COOLDOWN " + std::to_string(player.attack_cooldown), 26, 108, kNeonOrange, font_hud_);
    else
        render_text(std::string(wpn.name) + " READY", 26, 108, kNeonGreen, font_hud_);

    render_text("eb:" + std::to_string(player.credits) + " XP:" + std::to_string(player.xp)
        + " LVL:" + std::to_string(player.level) + " SP:" + std::to_string(player.armor_sp),
        26, 128, kPickupCredits, font_hud_);

    render_text("KILLS:" + std::to_string(player.kills), 26, 146, kNeonOrange, font_hud_);
    if (!player.cyberware.empty())
        render_text("CYBER:" + std::to_string(player.cyberware.size()), 140, 146, kPickupCyber, font_hud_);

    const char* wound_str = "OK";
    SDL_Color wc = kNeonGreen;
    switch (player.derived.wound_state) {
        case rpg::WoundState::Serious: wound_str = "SERIOUS"; wc = kNeonOrange; break;
        case rpg::WoundState::Critical: wound_str = "CRITICAL"; wc = kEnemy; break;
        case rpg::WoundState::Mortal: wound_str = "MORTAL"; wc = {255,0,0,255}; break;
        case rpg::WoundState::Dead: wound_str = "DEAD"; wc = {255,0,0,255}; break;
        default: break;
    }
    render_text(std::string("STATE:") + wound_str, 220, 146, wc, font_hud_);

    // Event log
    SDL_Rect eb {16, 212, 600, 26};
    SDL_SetRenderDrawColor(renderer_, 6, 8, 18, 200);
    SDL_RenderFillRect(renderer_, &eb);
    SDL_SetRenderDrawColor(renderer_, kNeonCyan.r, kNeonCyan.g, kNeonCyan.b, 80);
    SDL_RenderDrawRect(renderer_, &eb);
    render_text("> " + state.event_log(), 24, 217, kTextWhite, font_hud_);

    SDL_Rect ob {16, 244, 600, 22};
    SDL_SetRenderDrawColor(renderer_, 6, 8, 18, 160);
    SDL_RenderFillRect(renderer_, &ob);
    render_text("OBJ: " + state.objective_text(), 24, 248, kNeonCyan, font_hud_);
}

void SdlRenderer::draw_stats_panel(const game::GameState& state) {
    const auto& player = state.player();
    int alive = 0;
    for (const auto& e : state.enemies()) if (e.alive) ++alive;

    SDL_Rect rp {kW - 200, 16, 185, 180};
    SDL_SetRenderDrawColor(renderer_, kPanelBg.r, kPanelBg.g, kPanelBg.b, kPanelBg.a);
    SDL_RenderFillRect(renderer_, &rp);
    draw_neon_border(rp, kEnemy, 1);

    render_text("HOSTILES", kW - 190, 22, kTextDim, font_hud_);
    render_text(std::to_string(alive) + " / " + std::to_string(state.enemies().size()),
        kW - 175, 38, alive > 0 ? kEnemy : kNeonGreen, font_title_);

    int secs = state.tick_count() / 60;
    std::ostringstream timer;
    timer << "T+ " << secs / 60 << ":" << (secs % 60 < 10 ? "0" : "") << secs % 60;
    render_text(timer.str(), kW - 190, 68, kTextDim, font_hud_);

    render_text("--- STATS ---", kW - 190, 88, kTextDim, font_small_);
    for (int i = 0; i < 9; ++i) {
        auto s = static_cast<rpg::Stat>(i);
        int v = player.base_stats.get(s);
        SDL_Color c = v >= 8 ? kNeonGreen : (v >= 5 ? kTextWhite : kNeonOrange);
        render_text(std::string(rpg::stat_name(s)) + ":" + std::to_string(v),
            kW - 190, 102 + i * 14, c, font_small_);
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
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 180);
    SDL_Rect full {0, 0, kW, kH};
    SDL_RenderFillRect(renderer_, &full);

    SDL_Rect frame {kW / 2 - 380, kH / 2 - 120, 760, 240};
    if (state.phase() == game::GamePhase::Victory) {
        SDL_SetRenderDrawColor(renderer_, 0, 60, 45, 240);
        SDL_RenderFillRect(renderer_, &frame);
        draw_neon_border(frame, kNeonCyan, 3);
        render_text_centered("NIVEAU " + std::to_string(state.current_level())
            + " — MISSION COMPLETE", kH / 2 - 90, kNeonCyan, font_title_);
        render_text_centered("Extraction reached. Data secured.", kH / 2 - 55, kTextWhite, font_hud_);
        auto& p = state.player();
        std::ostringstream stats;
        stats << "Kills:" << p.kills << "  Credits:" << p.credits
              << "eb  XP:" << p.xp << "  Level:" << p.level;
        render_text_centered(stats.str(), kH / 2 - 30, kTextDim, font_hud_);
        if ((SDL_GetTicks() / 600) % 2 == 0)
            render_text_centered("[ ENTREE : Niveau suivant ]", kH / 2 + 30, kNeonCyan, font_hud_);
        render_text_centered("ESC : Quitter", kH / 2 + 55, kTextDim, font_hud_);
    } else {
        SDL_SetRenderDrawColor(renderer_, 80, 10, 10, 240);
        SDL_RenderFillRect(renderer_, &frame);
        draw_neon_border(frame, kNeonOrange, 3);
        render_text_centered("F L A T L I N E D", kH / 2 - 90, kNeonOrange, font_title_);
        render_text_centered(state.event_log(), kH / 2 - 50, kTextWhite, font_hud_);
        render_text_centered("R : Recommencer  |  ESC : Quitter", kH / 2 + 30, kTextDim, font_hud_);
    }
}

// ============================================================================
// MAIN RENDER
// ============================================================================

void SdlRenderer::render(const game::GameState& state) {
    ++frame_count_;

    if (state.phase() == game::GamePhase::Menu) { draw_title_screen(); return; }
    if (state.phase() == game::GamePhase::RoleSelect) { draw_role_select(state); return; }

    // Update camera to follow player
    update_camera(state);

    SDL_SetRenderDrawColor(renderer_, kBg.r, kBg.g, kBg.b, 255);
    SDL_RenderClear(renderer_);

    const auto& map = state.map();
    const auto& fog = state.fog();

    // ── Isometric grid with 2.5D walls ──────────────────────────────────────
    // Draw back-to-front (painter's algorithm: top-left to bottom-right)
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            // Skip unseen tiles
            uint8_t vis = fog.at(x, y);
            if (vis == 0) continue;

            auto sc = game::grid_to_isometric({x, y}, {kTW, kTH});
            int cx = world_to_screen_x(sc.x);
            int ty = world_to_screen_y(sc.y);

            // Frustum culling
            if (cx < -kTW * 2 || cx > kW + kTW * 2 || ty < -80 || ty > kH + 80) continue;

            auto t = state.tile_at({x, y});

            if (t == game::TileType::Wall) {
                // 2.5D extruded wall!
                fill_tile_extruded(cx, ty - kWallHeight, kTW, kTH, kWallHeight,
                    kWallTop, kWallLeft, kWallRight);
                SDL_SetRenderDrawColor(renderer_, kWallLine.r, kWallLine.g, kWallLine.b, 255);
                draw_tile_outline(cx, ty - kWallHeight, kTW, kTH);
                // Vertical edges
                int hw = kTW / 2, hh = kTH / 2;
                SDL_RenderDrawLine(renderer_, cx - hw, ty - kWallHeight + hh, cx - hw, ty + hh);
                SDL_RenderDrawLine(renderer_, cx + hw, ty - kWallHeight + hh, cx + hw, ty + hh);
                SDL_RenderDrawLine(renderer_, cx, ty - kWallHeight + kTH, cx, ty + kTH);
            } else {
                SDL_Color fill_c = kFloor, line_c = kFloorLine;
                switch (t) {
                    case game::TileType::Extraction: fill_c = kExtraction; line_c = kExtrLine; break;
                    case game::TileType::Terminal: fill_c = kTerminal; line_c = kTermLine; break;
                    case game::TileType::HazardElectric: {
                        fill_c = kHazard;
                        int flicker = (SDL_GetTicks() / 80 + x * 7 + y * 13) % 4;
                        line_c = flicker == 0 ? SDL_Color{220, 140, 255, 255} : kHazardLine;
                        break;
                    }
                    case game::TileType::CoverLow: fill_c = kCoverLow; line_c = kCoverLine; break;
                    case game::TileType::CoverHigh: fill_c = {40,45,35,255}; line_c = {100,120,70,255}; break;
                    case game::TileType::Door: fill_c = kDoor; line_c = kDoorLine; break;
                    case game::TileType::Vent: fill_c = kVent; line_c = kVentLine; break;
                    default: break;
                }

                // Low cover gets a mini extrusion (half wall height)
                if (t == game::TileType::CoverLow || t == game::TileType::CoverHigh) {
                    int h = (t == game::TileType::CoverHigh) ? 12 : 6;
                    fill_tile_extruded(cx, ty - h, kTW, kTH, h,
                        fill_c, {static_cast<Uint8>(fill_c.r/2), static_cast<Uint8>(fill_c.g/2),
                        static_cast<Uint8>(fill_c.b/2), 255},
                        {static_cast<Uint8>(fill_c.r*2/3), static_cast<Uint8>(fill_c.g*2/3),
                        static_cast<Uint8>(fill_c.b*2/3), 255});
                    SDL_SetRenderDrawColor(renderer_, line_c.r, line_c.g, line_c.b, line_c.a);
                    draw_tile_outline(cx, ty - h, kTW, kTH);
                } else {
                    fill_tile(cx, ty, kTW, kTH, fill_c);
                    SDL_SetRenderDrawColor(renderer_, line_c.r, line_c.g, line_c.b, line_c.a);
                    draw_tile_outline(cx, ty, kTW, kTH);
                }

                // Dynamic lighting glow
                draw_tile_lighting(cx, ty, kTW, kTH, t);
            }
        }
    }

    // Extraction label
    for (int y = 0; y < map.height; ++y)
        for (int x = 0; x < map.width; ++x)
            if (state.tile_at({x, y}) == game::TileType::Extraction && fog.at(x, y) == 2) {
                auto sc = game::grid_to_isometric({x, y}, {kTW, kTH});
                render_text(">> EXTRACT <<",
                    world_to_screen_x(sc.x) - 48, world_to_screen_y(sc.y) - 12, kNeonCyan, font_small_);
            }

    // ── Pickups ─────────────────────────────────────────────────────────────
    for (const auto& pickup : state.pickups()) {
        if (pickup.collected || fog.at(pickup.position.x, pickup.position.y) != 2) continue;
        auto sc = game::grid_to_isometric(pickup.position, {kTW, kTH});
        int cx = world_to_screen_x(sc.x);
        int cy = world_to_screen_y(sc.y) + kTH / 2;
        draw_pickup_marker(cx, cy, pickup.type);
        render_text(pickup.name, cx - 25, cy - 20, kPickupCredits, font_small_);
    }

    // ── Enemies ─────────────────────────────────────────────────────────────
    for (const auto& enemy : state.enemies()) {
        if (!enemy.alive || fog.at(enemy.position.x, enemy.position.y) != 2) continue;
        auto sc = game::grid_to_isometric(enemy.position, {kTW, kTH});
        int cx = world_to_screen_x(sc.x);
        int cy = world_to_screen_y(sc.y) + kTH / 2;

        draw_enemy_sprite(cx, cy, enemy);

        // HP bar
        const auto& arch = enemy.archetype();
        int bar_w = 40;
        int hp_ratio = arch.hp > 0 ? (enemy.current_hp * bar_w) / arch.hp : 0;
        SDL_Rect bg_bar {cx - bar_w / 2, cy - 28, bar_w, 4};
        SDL_Rect hp_bar {cx - bar_w / 2, cy - 28, hp_ratio, 4};
        SDL_SetRenderDrawColor(renderer_, 40, 10, 10, 200);
        SDL_RenderFillRect(renderer_, &bg_bar);
        SDL_Color ecol = enemy.alert ? kEnemyAlert : kEnemy;
        SDL_SetRenderDrawColor(renderer_, ecol.r, ecol.g, ecol.b, 220);
        SDL_RenderFillRect(renderer_, &hp_bar);

        render_text(std::string(arch.name), cx - 30, cy - 38, ecol, font_small_);
    }

    // ── Player ──────────────────────────────────────────────────────────────
    {
        const auto& player = state.player();
        auto sc = game::grid_to_isometric(player.position, {kTW, kTH});
        int cx = world_to_screen_x(sc.x);
        int cy = world_to_screen_y(sc.y) + kTH / 2;

        draw_player_sprite(cx, cy, player);
        render_text(player.codename, cx - 20, cy - 36, kNeonCyan, font_hud_);
    }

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

    SDL_RenderPresent(renderer_);
}

}  // namespace cp2027::core
