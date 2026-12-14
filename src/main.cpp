#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <algorithm>

using namespace geode::prelude;

#ifdef GEODE_IS_WINDOWS
#include <windows.h>
static bool isKeyDown(int key) {
    return (GetAsyncKeyState(key) & 0x8000) != 0;
}
#endif

class $modify(SizePlayer, PlayerObject) {
    struct Fields {
        float userScale = 1.0f;
        bool cWasDown = false;
        bool showedAlert = false;
    };

    void update(float dt) {
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        if (!m_fields->showedAlert) {
            m_fields->showedAlert = true;
            FLAlertLayer::create("SizeMod", "Mod works! Z = smaller, X = bigger, C = reset", "OK")->show();
        }

        auto& s = m_fields->userScale;
        if (isKeyDown('Z')) s = std::max(0.05f, s - 0.01f);
        if (isKeyDown('X')) s = std::min(20.0f, s + 0.01f);
        if (isKeyDown('C') && !m_fields->cWasDown) s = 1.0f;
        m_fields->cWasDown = isKeyDown('C');

        // Ставим масштаб напрямую, без перехватов и умножений
        PlayerObject::setScale(s);
    }
};
