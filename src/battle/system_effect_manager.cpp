#include "battle/system_effect.h"
#include "battle/object_manager_impl.h"

template <class T>
SystemEffectObjectBase* SystemEffectManager<T>::Create(const char* path, short id,
                                                        float x, float y) {
    SystemEffectObjectBase* object = this->Acquire();
    unsigned int width, height;
    object->texture = g_TextureManager.Load(path, &width, &height);
    object->sprite.SetTexture(object->texture, 0, 0, width, height, 0, 0);
    object->position.x = x;
    object->position.y = y;
    object->action = id;
    object->Initialize();
    return object;
}

template class SystemEffectManager<SystemEffectObject>;
template class TObjectManagerBase<SystemEffectObject, SystemEffectObjectBase>;
