#pragma once

// Mode-specific entry points called only after the previous managers are gone.
void DestroyBattleManagers();
void CreateStoryManagers();
void CreateArcadeManagers();
void CreateScenarioManagers();
void CreateVersusManagers();
