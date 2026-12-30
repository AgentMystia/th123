#pragma once

#include "graphics/sprite.h"

#include <list>
#include <map>
#include <vector>

class CDesignSprite;
class CDesignGage;
class CDesignNumber;

// A plain object marks a location in the design. Drawable subclasses supply the content.
class CDesignObjectBase : public IColor {
public:
    CDesignObjectBase() : visible(true) {
        offset.x = 0;
        offset.y = 0;
    }

    virtual void SetColor(unsigned long) {}
    virtual void SetColors(const unsigned long*) {}
    virtual void MultiplyColor(unsigned long) {}
    virtual void Draw() {}
    virtual void Draw(float, float) {}
    virtual void SetScale(float, float, float) {}

    Vec2 offset;
    Vec2 position;
    bool visible;
};

TH123_SIZE(CDesignObjectBase, 0x18);
TH123_OFFSET(CDesignObjectBase, offset, 0x04);
TH123_OFFSET(CDesignObjectBase, position, 0x0c);
TH123_OFFSET(CDesignObjectBase, visible, 0x14);

class CDesignBase : public IColor {
public:
    typedef std::list<CDesignObjectBase*> Objects;

    class Index : public std::map<unsigned int, CDesignObjectBase*> {
    public:
        std::pair<iterator, bool> __stdcall Add(const value_type& entry);
    };

    CDesignBase();
    virtual void SetColor(unsigned long color);
    virtual void SetColors(const unsigned long* colors);
    virtual void MultiplyColor(unsigned long color);
    virtual void Load(const char* path);
    // Releases the object list and textures. The index and cursor are then invalid.
    virtual void Clear();

    // The overloads with a stop ID draw through that element and keep the next cursor.
    // Reaching the end resets the cursor to the first element.
    virtual void Draw();
    virtual void Draw(int stop_id);
    virtual void Draw(float x, float y);
    virtual void Draw(float x, float y, int stop_id);

    void Find(CDesignObjectBase*& object, int id);
    void Find(CDesignSprite*& sprite, int id) throw();
    void Find(CDesignGage*& gage, int id);
    void Find(CDesignNumber*& number, int id);

    std::vector<TextureHandle> textures;
    Objects objects;
    Index by_id;
    Objects::iterator cursor;

private:
    CDesignBase(const CDesignBase&);
    CDesignBase& operator=(const CDesignBase&);
};

TH123_SIZE(CDesignBase, 0x34);
TH123_OFFSET(CDesignBase, textures, 0x04);
TH123_OFFSET(CDesignBase, objects, 0x14);
TH123_OFFSET(CDesignBase, by_id, 0x20);
TH123_OFFSET(CDesignBase, cursor, 0x2c);
