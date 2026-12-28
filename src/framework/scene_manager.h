#pragma once

#include "framework/application.h"

class CSceneManager : public ISceneManager {
public:
    virtual void Initialize();
    virtual void Shutdown();
    virtual void Update();
    virtual bool Draw();
    virtual IScene* Create(int id);
};
