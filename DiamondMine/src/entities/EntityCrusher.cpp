#include "EntityCrusher.h"

static void entityCrusherUpdate(Entity &entity) {
    // Crusher logic: take ore from the input and output crushed ore.
    // Not implemented yet.
}

// Placeholder until there is a crusher sprite (sprites/crusher.png -> SPR_CRUSHER):
// a frame with an X inside.
static void entityCrusherDraw(Entity &entity) {
    int x = entity.x * GRID_SIZE;
    int y = entity.y * GRID_SIZE;
    gfx_rect(x + 1, y + 1, GRID_SIZE - 2, GRID_SIZE - 2, WHITE);
    gfx_line(x + 4, y + 4, x + GRID_SIZE - 5, y + GRID_SIZE - 5, WHITE);
    gfx_line(x + GRID_SIZE - 5, y + 4, x + 4, y + GRID_SIZE - 5, WHITE);
}

const EntityBehavior entityCrusherBehavior = {
    .init = nullptr,
    .update = entityCrusherUpdate,
    .draw = entityCrusherDraw,
    .action = nullptr, // Crusher has no action
    .onDestroy = nullptr,
    .accept = nullptr, // takes nothing yet: ioDirection stays NONE
    .drawOverlay = nullptr,
};
