#include "graphics/design_elements.h"
#include "io/resource_reader.h"

#include <cstdlib>
#include <cstring>

// An out-of-line left rotation keeps VC8's map insertion call on the stack.
typedef CDesignBase::Index::_Mybase DesignTree;
template __declspec(noinline) void DesignTree::_Lrotate(DesignTree::_Nodeptr);

struct DesignRegion {
    int x, y;
    int width, height;
};

TH123_SIZE(DesignRegion, 0x10);

// Keep the two-argument allocation calls in VC8's vector growth paths.
template __declspec(noinline) TextureHandle* std::_Allocate(size_t, TextureHandle*);
template __declspec(noinline) DesignRegion* std::_Allocate(size_t, DesignRegion*);

// Fill textures use the top-left corner and keep the whole UV span for Draw.
void CGage::SetFillTexture(TextureHandle handle, int w, int h, Direction from) {
    direction = from;
    width = float(w);
    height = float(h);
    texture = handle;
    transform.origin.x = 0;
    transform.origin.y = 0;

    unsigned int texture_width, texture_height;
    g_TextureManager.GetSize(handle, &texture_width, &texture_height);

    uv_width = float(w) / texture_width;
    uv_height = float(h) / texture_height;
    vertices[0].u = 0.0f / texture_width;
    vertices[0].v = 0.0f / texture_height;
    vertices[1].u = float(w) / texture_width;
    vertices[1].v = vertices[0].v;
    vertices[2].u = vertices[0].u;
    vertices[2].v = float(h) / texture_height;
    vertices[3].u = vertices[1].u;
    vertices[3].v = vertices[2].v;
    vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = 0xffffffff;
    vertices[0].z = vertices[1].z = vertices[2].z = vertices[3].z = 0.5f;
    vertices[0].rhw = vertices[1].rhw = vertices[2].rhw = vertices[3].rhw = 1;
    transform.scale.x = transform.scale.y = 1;
    transform.rotation = 0;
}

void CNumber::SetTexture(TextureHandle handle, int left, int top, int right, int bottom,
                         int columns, float spacing, int digits, int decimals, bool show_plus) {
    const int w = right - left;
    const int h = bottom - top;
    width = float(w);
    this->spacing = spacing;
    scale.x = scale.y = 1;
    this->columns = columns;
    this->digits = digits;
    this->decimals = decimals;
    this->show_plus = show_plus;
    tile.SetTexture(handle, left, top, w, h, 0, 0);
}

static __forceinline void ReadPosition(CFileReader& file, CDesignObjectBase& object,
                                       int& coordinate) {
    file.Read(&coordinate, 4);
    object.position.x = float(coordinate);
    file.Read(&coordinate, 4);
    object.position.y = float(coordinate);
}

static __forceinline void ReadFlip(CFileReader& file, CSprite& sprite) {
    unsigned int flags;
    file.Read(&flags, 4);
    if (flags & 1) {
        sprite.SetScale(-1, 1);
    }
}

static __forceinline void AddObject(CDesignBase& design, unsigned int id,
                                    CDesignObjectBase* object) {
    if (id) {
        design.by_id.insert(CDesignBase::Index::value_type(id, object));
        object->visible = false;
    }
    design.objects.push_back(object);
}

void CDesignBase::Load(const char* path) {
    ScopedResource input;
#ifdef TH123_MATCH_RETAIL_LAYOUT
    input.Open(path);
#else
    if (!input.Open(path)) {
        return;
    }
#endif
    char directory[_MAX_PATH];
    {
        char extension[_MAX_EXT];
        _splitpath_s(path, 0, 0, directory, _MAX_PATH, 0, 0, extension, _MAX_EXT);
    }

    CFileReader& file = *input.reader;
    unsigned int version, count;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    count = 0;
#endif
    file.Read(&version, 4);
    file.Read(&count, 4);
    std::vector<DesignRegion> regions(count);
    textures.assign(count, TextureHandle());
    for (unsigned int i = 0; i < count; ++i) {
        char name[_MAX_PATH], filename[_MAX_PATH];
        std::memset(name, 0, sizeof(name));
        unsigned int size;
#ifdef TH123_MATCH_RETAIL_LAYOUT
        file.Read(&size, 4);
#else
        if (!file.Read(&size, 4) || file.GetReadSize() != 4
            || size >= sizeof(name) || std::strlen(directory) + size >= sizeof(filename)) {
            return;
        }
#endif
        file.Read(name, size);
        wsprintfA(filename, "%s%s", directory, name);
        textures.at(i) = g_TextureManager.Load(filename, 0, 0);
        file.Read(&regions.at(i).x, 4);
        file.Read(&regions.at(i).y, 4);
        file.Read(&regions.at(i).width, 4);
        file.Read(&regions.at(i).height, 4);
    }

    // A second count follows the atlas. Nonzero IDs start hidden and can
    // be looked up independently of their order in the drawing list.
    file.Read(&count, 4);
    int coordinate;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int id;
        char kind;
        file.Read(&id, 4);
        file.Read(&kind, 1);
        switch (kind) {
        case 0: {
            CDesignSprite* object = new CDesignSprite;
            unsigned int index;
            file.Read(&index, 4);
            const DesignRegion& r = regions[index];
            object->sprite.SetTexture(textures[index], r.x, r.y, r.width, r.height, -r.x, -r.y);
            ReadPosition(file, *object, coordinate);
            ReadFlip(file, object->sprite);
            AddObject(*this, id, object);
            break;
        }
        case 1: {
            CDesignObjectBase* object = new CDesignObjectBase;
            ReadPosition(file, *object, coordinate);
            AddObject(*this, id, object);
            break;
        }
        case 2:
        case 3:
        case 4:
        case 5: {
            CDesignGage* object = new CDesignGage;
            unsigned int index;
            file.Read(&index, 4);
            const DesignRegion& r = regions[index];
            object->gage.SetFillTexture(textures[index], r.width, r.height,
                                        CGage::Direction(kind - 2));
            ReadPosition(file, *object, coordinate);
            ReadFlip(file, object->gage);
            AddObject(*this, id, object);
            break;
        }
        case 6: {
            CDesignNumber* object = new CDesignNumber;
            unsigned int index;
            file.Read(&index, 4);
            // The number still checks the region index, but takes glyph
            // dimensions and spacing from its own record.
            regions[index];
            ReadPosition(file, *object, coordinate);
            int width, height, columns, spacing, digits, decimals;
            file.Read(&width, 4);
            file.Read(&height, 4);
            file.Read(&columns, 4);
            file.Read(&spacing, 4);
            file.Read(&digits, 4);
            file.Read(&decimals, 4);
            object->number.SetTexture(textures[index], 0, 0, width, height, columns,
                                      float(spacing), digits, decimals, false);
            AddObject(*this, id, object);
            break;
        }
        }
    }
    cursor = objects.begin();
}
