#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <algorithm>
#include <cmath>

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
        double baseGravity = 0.0;
        int loggedA = 0;
        int loggedB = 0;
    };

    void update(float dt) {
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        auto& f = m_fields;

        if (f->baseGravity == 0.0) {
            f->baseGravity = this->m_gravity;
        }

        auto& s = f->userScale;
        if (isKeyDown('Z')) s = std::max(0.2f, s - 0.01f);
        if (isKeyDown('X')) s = std::min(3.0f, s + 0.01f);
        if (isKeyDown('C') && !f->cWasDown) s = 1.0f;
        f->cWasDown = isKeyDown('C');

        // Визуал: масштабируем внутренний слой и выравниваем низ по низу хитбокса
        if (auto* main = this->m_mainLayer) {
            main->setScale(s);
            float offset = (s - 1.0f) * 15.0f;
            if (this->m_isUpsideDown) offset = -offset;
            main->setPositionY(offset);
        }

        // Гравитация: высота прыжка пропорциональна размеру.
        // Маленький прыгает ниже, большой — выше. Знак сохраняем для порталов.
        double sign = this->m_gravity < 0 ? -1.0 : 1.0;
        this->m_gravity = sign * std::fabs(f->baseGravity) / s;
    }

    // Диагностика: какой путь коллизий вообще вызывается и с каким ректом
    bool collidedWithObjectInternal(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this && m_fields->loggedA < 10) {
            m_fields->loggedA++;
            log::info("[A internal] scale={} rect={}x{}", m_fields->userScale, rect.size.width, rect.size.height);
        }
        return PlayerObject::collidedWithObjectInternal(dt, obj, rect, skipCheck);
    }

    bool collidedWithObject(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this && m_fields->loggedB < 10) {
            m_fields->loggedB++;
            log::info("[B outer] scale={} rect={}x{}", m_fields->userScale, rect.size.width, rect.size.height);
        }
        return PlayerObject::collidedWithObject(dt, obj, rect, skipCheck);
    }
};
