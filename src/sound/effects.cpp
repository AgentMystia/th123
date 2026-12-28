#include "sound/manager.h"

#include "core/handle_manager_impl.h"
#include "sound/gain.h"

ResourceHandle SoundManager::Load(const char* path) {
    ResourceHandle id;
    CDSBuffer** slot = effects.Allocate(&id);
    *slot = new CDSBuffer;
    if (!(*slot)->LoadFile(path)) {
        delete *slot;
        effects.Free(id);
        return 0;
    }
    float combined = master * gain;
    __declspec(align(8)) LONG setting = BufferVolume(combined);
    (*slot)->SetVolume(setting);
    return id;
}

bool SoundManager::Release(ResourceHandle id) {
    if (!id)
        return false;
    // The original validates the slot, then looks it up again to delete the voice.
    if (effects.Lookup(id)) {
        delete *effects.Lookup(id);
        effects.Free(id);
        return true;
    }
    return false;
}
