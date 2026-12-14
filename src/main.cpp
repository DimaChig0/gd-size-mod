#include <Geode/modify/PlayerObject.hpp>
#include <Geode/Geode.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/Notification.hpp>

#include <algorithm>
#include <cmath>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifdef GEODE_IS_WINDOWS
#include <Windows.h>
#endif

using namespace geode::prelude;

static float g_size = 1.0f;
static float g_lastShown = 1.0f;

static void changeSize(float delta) {
    g_size = std::clamp(g_size + delta, 0.1f, 10.0f);
    if (std::abs(g_size - g_lastShown) > 0.001f) {
        g_lastShown = g_size;
        Notification::create(
            fmt::format("Size: {:.2f}x", g_size),
            NotificationIcon::None,
            0.4f
        )->show();
    }
}

static void resetSize() {
    if (g_size == 1.0f) return;
    g_size = 1.0f;
    g_lastShown = 1.0f;
    Notification::create("Reset 1.00x", NotificationIcon::None, 0.4f)->show();
}

class $modify(SizePlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

#ifdef GEODE_IS_WINDOWS
        if (GetAsyncKeyState('Z') & 0x8000) changeSize(-dt * 1.5f);
        if (GetAsyncKeyState('X') & 0x8000) changeSize(+dt * 1.5f);
        if (GetAsyncKeyState('C') & 0x8000) resetSize();
#endif

        if (m_player1) m_player1->setScale(g_size);
        if (m_player2) m_player2->setScale(g_size);
    }
};


class $modify(SizePlayer, PlayerObject) {
    bool collidedWithObject(float dt, GameObject* object, cocos2d::CCRect rect, bool skipCheck) {
        float s = this->getScale();
        if (s != 1.0f) {
            float w = rect.size.width * s;
            float h = rect.size.height * s;
            rect.origin.x += (rect.size.width - w) * 0.5f;
            rect.origin.y += (rect.size.height - h) * 0.5f;
            rect.size.width = w;
            rect.size.height = h;
        }
        return SizePlayer::collidedWithObject(dt, object, rect, skipCheck);
    }
};
