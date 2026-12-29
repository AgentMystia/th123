#include "fighters/object_trail.h"

#include "battle/animation.h"
#include "battle/environment.h"

ObjectTrail::ObjectTrail() : vertices(0) {}

void ObjectTrail::Draw() {
    unsigned int count = points.size();
    if (count <= 2) {
        return;
    }
    const float x = g_Camera.offset.x;
    const float y = g_Camera.offset.y;
    const float scale = g_Camera.scale;
    for (unsigned int i = 0; i < count; ++i) {
        vertices[i].x = (points[i].x + x) * scale;
        vertices[i].y = (y - points[i].y) * scale;
    }
    // Both edges share a V coordinate. The final pair stops short of the texture boundary.
    for (unsigned int i = 0; i < count; i += 2) {
        vertices[i].v = vertices[i + 1].v = float(i) / count * uv_height;
    }
    g_Renderer.SetBlendMode(blend);
    g_Renderer.SetFilterMode(kFilterLinear);
    g_Renderer.Draw(texture, D3DPT_TRIANGLESTRIP, count - 2, vertices, sizeof(SpriteVertex),
                    D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    g_Renderer.SetFilterMode(kFilterPoint);
}

ObjectTrail::~ObjectTrail() {
    if (vertices) {
        delete[] vertices;
        vertices = 0;
    }
}

void ObjectTrail::Initialize(AnimationObject* object, FrameData* frame, float half_width,
                             int length, int subdivisions, BlendMode mode) {
    owner = object;
    radius = half_width;
    max_samples = length;
    steps = subdivisions;
    blend = mode;
    path.clear();
    points.clear();

    // Before the first movement the strip consists of one coincident pair.
    D3DXVECTOR2 position;
    position.x = owner->position.x;
    position.y = owner->position.y;
    path.push_front(position);
    points.push_front(path.front());
    points.push_front(path.front());
    unknown_0c = -1;

    texture = owner->textures->at(frame->texture);
    unsigned int texture_width, texture_height;
    g_TextureManager.GetSize(texture, &texture_width, &texture_height);
    uv_width = float(frame->width) / texture_width;
    uv_height = float(frame->height) / texture_height;

    const int count = steps * max_samples * 2 + 2;
    vertices = new SpriteVertex[count];
    for (int i = 0; i < count; ++i) {
        vertices[i].z = 0;
        vertices[i].rhw = 1;
        vertices[i].color = 0xffffffff;
    }
    for (int i = 0; i < count; i += 2) {
        vertices[i].u = 0;
        vertices[i + 1].u = uv_width;
    }
    sampling = true;
    decay = 0;
}

static __forceinline void UnitNormal(D3DXVECTOR2& normal, const D3DXVECTOR2& edge) {
    D3DXVec2Normalize(&normal, &edge);
}

static __forceinline void AppendPair(ObjectTrail& trail, D3DXVECTOR2& normal,
                                      D3DXVECTOR2& previous, D3DXVECTOR2& current,
                                      const D3DXVECTOR2& edge) {
    UnitNormal(normal, edge);
    normal *= trail.radius;
    trail.points.push_front(current + normal);
    trail.points.push_front(current - normal);
    previous = current;
}

void ObjectTrail::Advance() {
    // The original drops one path sample even when several vertex pairs are discarded.
    int remove;
    if (path.size() > max_samples) {
        remove = decay < 1 ? 1 : decay;
    } else {
        remove = decay;
    }
    if (remove) {
        if (int(path.size()) > remove) {
            path.pop_back();
            points.erase(points.end() - remove * steps * 2, points.end());
        } else {
            path.clear();
            points.clear();
        }
    }

    if (sampling) {
        path.push_front(D3DXVECTOR2(owner->position.x, owner->position.y));

        D3DXVECTOR2 tangent0(0, 0);
        D3DXVECTOR2 tangent1, tangent2;
        D3DXVECTOR2 previous, current, normal;
        D3DXVECTOR2* first;
        D3DXVECTOR2* second;
        D3DXVECTOR2* third;
        switch (path.size()) {
        case 0:
            break;
        case 1:
            points.clear();
            points.push_front(path.front());
            points.push_front(path.front());
            break;
        case 2:
            // Expand the initial pair, then interpolate the first segment with zero tangents.
            first = &path[0];
            second = &path[1];
            UnitNormal(normal, D3DXVECTOR2(path[0].y - path[1].y, path[1].x - path[0].x));
            points[0] += normal * radius;
            points[1] -= normal * radius;
            tangent1 = D3DXVECTOR2(0, 0);
            previous = *second;
            for (int i = steps - 1; i >= 0; --i) {
                D3DXVec2Hermite(&current, first, &tangent0, second, &tangent1, float(i) / steps);
                UnitNormal(normal, D3DXVECTOR2(previous.y - current.y, current.x - previous.x));
                normal *= radius;
                points.push_front(current + normal);
                points.push_front(current - normal);
                previous = current;
            }
            break;
        case 3:
            // Refit the previous segment now that its inner tangent can use both neighbors.
            first = &path[0];
            second = &path[1];
            third = &path[2];
            tangent1 = path[2] - path[0];
            tangent2 = D3DXVECTOR2(0, 0);
            points.erase(points.begin(), points.begin() + steps * 2);
            previous = *third;
            for (int i = steps - 1; i >= 0; --i) {
                D3DXVec2Hermite(&current, second, &tangent1, third, &tangent2, float(i) / steps);
                AppendPair(*this, normal, previous, current,
                           D3DXVECTOR2(previous.y - current.y, current.x - previous.x));
            }
            for (int i = steps - 1; i >= 0; --i) {
                D3DXVec2Hermite(&current, first, &tangent0, second, &tangent1, float(i) / steps);
                AppendPair(*this, normal, previous, current,
                           D3DXVECTOR2(previous.y - current.y, current.x - previous.x));
            }
            break;
        default:
            // Both inner tangents are known. Regenerate the two newest segments.
            first = &path[0];
            second = &path[1];
            third = &path[2];
            tangent1 = path[2] - path[0];
            tangent2 = path[3] - path[1];
            points.erase(points.begin(), points.begin() + steps * 2);
            previous = *third;
            for (int i = steps - 1; i >= 0; --i) {
                D3DXVec2Hermite(&current, second, &tangent1, third, &tangent2, float(i) / steps);
                AppendPair(*this, normal, previous, current,
                           D3DXVECTOR2(previous.y - current.y, current.x - previous.x));
            }
            for (int i = steps - 1; i >= 0; --i) {
                D3DXVec2Hermite(&current, first, &tangent0, second, &tangent1, float(i) / steps);
                AppendPair(*this, normal, previous, current,
                           D3DXVECTOR2(previous.y - current.y, current.x - previous.x));
            }
            break;
        }
    }
}

void ObjectTrail::SetColor(unsigned long color) {
    const int count = steps * max_samples * 2 + 2;
    for (int i = 0; i < count; ++i) {
        vertices[i].color = color;
    }
}
