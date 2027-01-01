// Shared with fp/fp_teleport_vision.hpp. Include in the wall fragment stage.
// Vulkan viewport coordinates must be top-left, and origin is the FPS viewport.
const int TELEPORT_WALL_SAMPLES = 2;
const int TELEPORT_WALL_BAYER[16] = int[16](
    0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5
);
void applyTeleportVision(bool teleportVision, bool isWall, ivec2 viewportOrigin)
{
    ivec2 p = ivec2(gl_FragCoord.xy) - viewportOrigin;
    if (teleportVision && isWall && TELEPORT_WALL_BAYER[(p.y & 3) * 4 + (p.x & 3)] >= TELEPORT_WALL_SAMPLES)
        discard;
}
