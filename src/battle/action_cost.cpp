#include "battle/character.h"
#include "battle/info_manager.h"

short CharacterEx::ActionLock(short id) {
    return patterns->find(id)->second->action_lock;
}

void CharacterEx::ReduceCardWeather() {
    if (weather == kEndOnCardUse) {
        g_WeatherTimer = 1;
    }
    if (weather == kCheaperCards) {
        g_WeatherTimer = 1;
    }
    if (weather == kShortenOnCardUse) {
        g_WeatherTimer = static_cast<short>(g_WeatherTimer * 0.75);
    }
}

void Character::SpendSpirit(int amount, int delay) {
    if (action >= 500 && action <= kLastSkill && skill_chain_count > 0) {
        amount >>= skill_chain_count - 1;
    }
    spirit -= static_cast<short>(amount);
    if (spirit < 0) {
        spirit = 0;
    }
    if (recharge_delay < delay) {
        recharge_delay = static_cast<short>(delay);
    }
}

void CharacterEx::ReduceSkillWeather() {
    if (weather == 3) {
        g_WeatherTimer = static_cast<short>(g_WeatherTimer * 0.9f);
    }
    if (weather == kFastRecharge) {
        g_WeatherTimer = static_cast<short>(g_WeatherTimer * 0.9f);
    }
    if (weather == 9) {
        g_WeatherTimer = static_cast<short>(g_WeatherTimer * 0.9f);
    }
}

void CharacterEx::SetTimeStop(short frames) {
    pending_time_stop = frames;
}

void CharacterEx::AdvanceWeather() {
    if (g_WeatherId != kNoWeather) {
        return;
    }
    // The original dispatch table advances the twenty forecast entries in order.
    switch (g_ForecastId) {
    case 0: SetForecast(1); break;
    case 1: SetForecast(2); break;
    case 2: SetForecast(3); break;
    case 3: SetForecast(4); break;
    case 4: SetForecast(5); break;
    case 5: SetForecast(6); break;
    case 6: SetForecast(7); break;
    case 7: SetForecast(8); break;
    case 8: SetForecast(9); break;
    case 9: SetForecast(10); break;
    case 10: SetForecast(11); break;
    case 11: SetForecast(12); break;
    case 12: SetForecast(13); break;
    case 13: SetForecast(14); break;
    case 14: SetForecast(15); break;
    case 15: SetForecast(16); break;
    case 16: SetForecast(17); break;
    case 17: SetForecast(18); break;
    case 18: SetForecast(19); break;
    case 19: SetForecast(0); break;
    }
}
