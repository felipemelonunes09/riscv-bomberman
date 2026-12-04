#include "engine.h"
#include "assets.h"
#include "context.h"
#include "game/game.h"
#include "definition.h"
#include "game/render.h"
#include <stdint.h>

static const uint32_t FRAMEBUFFERS[2] = {
    0xA080u,
    0x18180u
};

static const uint32_t DARK_BLUE     = 0xFF080C18u;
static unsigned display_buffer      = 0;
static unsigned draw_buffer         = 1;
static const Asset *cached_asset;

Context* engine_createContext() {
    return context_create();
}

void process_pixelUnit(uint32_t rs1, uint32_t rs2)
{
    __asm__ volatile(
        ".insn r 0x2B, 0x0, 0x00, x0, %0, %1" : : "r"(rs1), "r"(rs2) : "memory"
    );
}


void wait_pixelUnit(void) {
    process_pixelUnit(0x50000000u, 0);
    __asm__ volatile(".insn r 0x2B, 0x1, 0x00, x0, x0, x0" : : : "memory");
}

static void select_Framebuffer(uint32_t FRAMEBUFFERS)
{
    uint32_t offset = 0;
    __asm__ volatile(".insn r 0x2B, 0x0, 0x01, x0, %0, %1": : "r"(FRAMEBUFFERS), "r"(offset) : "memory");
}

static void process_pixelUnitEnd(void)
{
    process_pixelUnit(0x50000000u, 0);
    __asm__ volatile(".insn r 0x2B, 0x1, 0x00, x0, x0, x0" : : : "memory");
}

static void engine_drawAsset(const Asset* asset, int x, int y)
{
    uint32_t pixel_count;
    uint32_t destination;

    uint32_t palette_command;
    uint32_t copy_command;
    uint32_t render_command;
    uint32_t copy_parameters;
    uint32_t render_parameters;

    if (asset == 0 ||
        x >= SCREEN_W ||
        y >= SCREEN_H ||
        x + asset->width <= 0 ||
        y + asset->height <= 0)
        return;

    if (asset != cached_asset)
    {
        palette_command = 0x10000000u | (asset->palette << 7);
        process_pixelUnit(palette_command, 0);

        pixel_count = (uint32_t)asset->width * asset->height;
        copy_command = asset->pixels << 7;
        copy_parameters = pixel_count << 2;

        process_pixelUnit(copy_command, copy_parameters);
        cached_asset = asset;
    }

    destination = FRAMEBUFFERS[draw_buffer] + (uint32_t)(y * 320) + (uint32_t)x;

    render_command = 0x20000000u | (destination << 7) | (2u << 3) | ((asset->width & 0x70u) >> 4);
    render_parameters = ((uint32_t)(asset->width & 0x0Fu) << 28) | ((uint32_t)asset->height << 21) | (((uint32_t)x & 0x3FFu) << 11) | (((uint32_t)y & 0x1FFu) << 2);

    process_pixelUnit(render_command, render_parameters);
}

static unsigned tile_to_asset(char tile) 
{
    switch (tile)
    {
        case 'B'    : return ASSET_TILE_BRICK;
        case 'W'    : return ASSET_TILE_WALL;
        case 'S'    : return ASSET_TILE_STONE;
        case 'G'    : 
        default     : return ASSET_TILE_GRASS;
    }
}

static void engine_mapTile(TileAsset asset_id, int x, int y)
{
    if ((unsigned)asset_id >= TILE_ASSET_COUNT)
        return;

    engine_drawAsset(&tile_assets[asset_id], x, y);
}

static void engine_drawMap(const Map *map)
{
    for (int y = 0; y < MAP_HEIGHT; y++)
    {
        for (int x = 0; x < MAP_WIDTH; x++)
        {
            TileAsset asset_id =
                tile_to_asset(map->tiles[y][x]);

            engine_mapTile(
                asset_id,
                x * TILE_SIZE,
                MAP_OFFSET_Y + y * TILE_SIZE
            );
        }
    }
}


void engine_draw(Engine *engine) 
{
    const RenderItem* render_items;
    uint32_t fill_command;
    uint32_t target;
    unsigned previous_display;
    unsigned i;
    unsigned render_count;
    uint32_t background_color;

    render_items = game_getRender(engine->ctx, &render_count);

    cached_asset = 0;
    target = FRAMEBUFFERS[draw_buffer];
    fill_command = 0x30000000u | (target << 7);

    background_color =
        engine->ctx->state == GAME_STATE_TITLE ||
        engine->ctx->state == GAME_STATE_TITLE_TRANSITION ||
        engine->ctx->state == GAME_STATE_STAGE_INTRO ||
        engine->ctx->state == GAME_STATE_VICTORY
        ? 0xFF000000u
        : DARK_BLUE;
    process_pixelUnit(fill_command, background_color);

    for (i = 0; i < render_count; i++)
    {
        engine_drawAsset(render_items[i].asset, render_items[i].x, render_items[i].y);
    }

    if (engine->ctx->state == GAME_STATE_GAME_OVER ||
        engine->ctx->state == GAME_STATE_TITLE_TRANSITION)
    {
        unsigned fade_level =
            engine->ctx->state_timer / DEATH_FADE_STEP_MS;
        int x;
        int y;

        if (fade_level >= DEATH_FADE_LEVEL_COUNT)
            fade_level = DEATH_FADE_LEVEL_COUNT - 1u;

        for (y = 0; y < SCREEN_H; y += FADE_OVERLAY_TILE_SIZE)
        {
            for (x = 0; x < SCREEN_W; x += FADE_OVERLAY_TILE_SIZE)
            {
                engine_drawAsset(
                    &ui_assets[ASSET_UI_FADE_1 + fade_level],
                    x,
                    y
                );
            }
        }

        if (engine->ctx->state == GAME_STATE_GAME_OVER &&
            engine->ctx->state_timer >= GAME_OVER_TEXT_DELAY_MS)
        {
            const Asset *game_over = &ui_assets[ASSET_UI_GAME_OVER];

            engine_drawAsset(
                game_over,
                (SCREEN_W - game_over->width) / 2,
                (SCREEN_H - game_over->height) / 2
            );
        }
    }

    wait_pixelUnit();
    select_Framebuffer(target);

    previous_display    = display_buffer;
    display_buffer      = draw_buffer;
    draw_buffer         = previous_display; 
}

static uint16_t engine_input(void)
{
    uint32_t value;
    __asm__ volatile("lw %0, 12(x0)" : "=r"(value));
    return (uint16_t)((~value >> 16) & 0xFFFFu);
}


void engine_tick(Engine *engine) {
    engine->ctx->input = engine_input();
    game_tick(engine->ctx);

}

void engine_init(Engine *engine) {
    engine->ctx = engine_createContext();
    uint32_t fill_command;
    
    display_buffer  = 0;
    draw_buffer     = 1;

    // Cleaning both buffers
    fill_command = 0x30000000u | (FRAMEBUFFERS[display_buffer] << 7);
    process_pixelUnit(fill_command, DARK_BLUE);

    fill_command = 0x30000000u | (FRAMEBUFFERS[draw_buffer] << 7);
    process_pixelUnit(fill_command, DARK_BLUE);

    process_pixelUnitEnd();

    wait_pixelUnit();
    select_Framebuffer(FRAMEBUFFERS[display_buffer]);
}