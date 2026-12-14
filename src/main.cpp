#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cctype>

using namespace geode::prelude;

// Текущий и целевой размер (1.0 = обычный куб)
static float g_scale = 1.0f;

static float clampScale(float s) {
    float mn = (float)Mod::get()->getSettingValue<double>("min-scale");
    float mx = (float)Mod::get()->getSettingValue<double>("max-scale");
    return std::clamp(s, mn, mx);
}

// Название клавиши -> VK-код
static int vkFromName(std::string name) {
    if (name.empty()) return 0;
    std::transform(name.begin(), name.end(), name.begin(), ::toupper);
    char c = name[0];
    if (c >= 'A' && c <= 'Z') return c;
    if (c >= '0' && c <= '9') return c;
    if (name == "SPACE") return VK_SPACE;
    if (name == "SHIFT") return VK_SHIFT;
    if (name == "CTRL")  return VK_CONTROL;
    if (name == "UP")    return VK_UP;
    if (name == "DOWN")  return VK_DOWN;
    if (name == "LEFT")  return VK_LEFT;
    if (name == "RIGHT") return VK_RIGHT;
    return 0;
}

// Реагируем только на нажатие, не на удержание
static void handleKeys() {
    static bool wasGrow = false, wasShrink = false, wasReset = false;

    int vkGrow   = vkFromName(Mod::get()->getSettingValue<std::string>("grow-key"));
    int vkShrink = vkFromName(Mod::get()->getSettingValue<std::string>("shrink-key"));
    int vkReset  = vkFromName(Mod::get()->getSettingValue<std::string>("reset-key"));

    float step = (float)Mod::get()->getSettingValue<double>("step");

    bool grow   = vkGrow   && (GetAsyncKeyState(vkGrow)   & 0x8000);
    bool shrink = vkShrink && (GetAsyncKeyState(vkShrink) & 0x8000);
    bool reset  = vkReset  && (GetAsyncKeyState(vkReset)  & 0x8000);

    if (grow && !wasGrow)     g_scale = clampScale(g_scale + step);
    if (shrink && !wasShrink) g_scale = clampScale(g_scale - step);
    if (reset && !wasReset)   g_scale = 1.0f;

    wasGrow = grow; wasShrink = shrink; wasReset = reset;
}

class $modify(SizePlayer, PlayerObject) {
    struct Fields {
        double lastKnown = 1.0; // последний размер, который видела игра
    };

    void update(float dt) {
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || !this->isPlayer1()) return;

        handleKeys();

        auto& f = m_fields;

        // Если размер поменяла сама игра (мини/большой портал) —
        // принимаем её размер, не спорим с ней
        if (std::fabs(this->m_playerScale - f->lastKnown) > 0.001) {
            g_scale = (float)this->m_playerScale;
            f->lastKnown = this->m_playerScale;
        }
        // Если размер поменяли мы — применяем через механизм игры
        else if (std::fabs((double)g_scale - this->m_playerScale) > 0.001) {
            this->m_playerScale = (double)g_scale;
            this->updatePlayerScale();   // игра сама пересчитает хитбокс
            this->updateJumpVariables(); // и физику прыжка/гравитации
            f->lastKnown = this->m_playerScale;
        }
    }
};

// Сброс размера при старте уровня и после смерти
class $modify(SizePlayLayer, PlayLayer) {
    void resetLevel() {
        PlayLayer::resetLevel();
        g_scale = 1.0f;
    }
};
