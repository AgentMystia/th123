#include "battle/attack_object.h"

#include "battle/character.h"
#include "graphics/renderer.h"

namespace {

__forceinline void Line(const int& x1, const int& y1, int x2, int y2, unsigned long color) {
    g_Renderer.DrawLine((x1 + g_Camera.offset.x) * g_Camera.scale,
                        (y1 + g_Camera.offset.y) * g_Camera.scale,
                        (x2 + g_Camera.offset.x) * g_Camera.scale,
                        (y2 + g_Camera.offset.y) * g_Camera.scale, color);
}

__forceinline void Outline(const Box* box, BoxEdges* const& edges, unsigned long color) {
    if (!box) {
        return;
    }
    if (edges) {
        // A rotated box stores its diagonal. Both remaining corners use the
        // same origin, even when drawing the far end of the diagonal.
        int upper_x = edges->upper_x;
        int upper_y = edges->upper_y;
        int lower_x = edges->lower_x;
        int lower_y = edges->lower_y;
        Line(box->x1, box->y1, box->x1 + upper_x, box->y1 + upper_y, color);
        Line(box->x1, box->y1, box->x1 + lower_x, box->y1 + lower_y, color);
        Line(box->x2, box->y2, box->x1 + upper_x, box->y1 + upper_y, color);
        Line(box->x2, box->y2, box->x1 + lower_x, box->y1 + lower_y, color);
    } else {
        Line(box->x1, box->y1, box->x2, box->y1, color);
        Line(box->x2, box->y1, box->x2, box->y2, color);
        Line(box->x2, box->y2, box->x1, box->y2, color);
        Line(box->x1, box->y2, box->x1, box->y1, color);
    }
}

} // namespace

void AttackObject::DrawCollision() {
    Outline(snapshot.pushbox, 0, 0xff00ffff);
    if (attack_frame->hurtboxes.size()) {
        for (int i = 0; i < snapshot.hurt_count; ++i) {
            Outline(&snapshot.hurtboxes[i], snapshot.hurt_edges[i], 0xff0000ff);
        }
    }
    if (attack_frame->hitboxes.size() + (extra_box != 0) && !collision && collision_limit > 0) {
        for (int i = 0; i < snapshot.hit_count; ++i) {
            Outline(&snapshot.hitboxes[i], snapshot.hit_edges[i], 0xffff0000);
        }
    }
    if (this == owner) {
        // A fighter also shows its recovery delay as a four-unit bar.
        // Only rightward widths are capped in the original.
        int width = owner->recovery_delay * direction;
        if (width >= 300) {
            width = 300;
        }
        g_Renderer.DrawRect((position.x + g_Camera.offset.x) * g_Camera.scale,
                            (g_Camera.offset.y - position.y) * g_Camera.scale,
                            (position.x + width + g_Camera.offset.x) * g_Camera.scale,
                            (g_Camera.offset.y + (4.0 - position.y)) * g_Camera.scale,
                            0xffff0000, true);
    }
}
