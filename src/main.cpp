#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>

using namespace geode::prelude;

#ifdef GEODE_IS_WINDOWS
#include <windows.h>
static bool isKeyDown(int key) {
    return (GetAsyncKeyState(key) & 0x8000) != 0;
}
#endif

class $modify(SizeMod, PlayLayer) {
    struct Fields {
        float scale = 1.0f;
        bool cWasDown = false;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        m_fields->scale = 1.0f;
        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
#ifdef GEODE_IS_WINDOWS
        auto p = m_player1;
        if (!p) return;

        auto& s = m_fields->scale;
        if (isKeyDown('Z')) s = std::max(0.05f, s - 0.01f);
        if (isKeyDown('X')) s = std::min(10.0f, s + 0.01f);
        if (isKeyDown('C') && !m_fields->cWasDown) s = 1.0f;
        m_fields->cWasDown = isKeyDown('C');

        if (p->getScale() != s) {
            p->setScale(s);
            p->m_playerScale = s;
        }
#endif
    }
};
