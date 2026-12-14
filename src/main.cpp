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
        bool groundBefore = true;
        int cooldown = 0;
        double prevRawVel = 0.0;
    };

    void update(float dt) {
        // Состояние ДО игрового шага: был ли куб на земле
        bool wasGround = this->m_isOnGround;

        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        auto& f = m_fields;
        float s = f->userScale;

        if (f->baseGravity == 0.0) {
            f->baseGravity = std::fabs(this->m_gravity);
        }

        // Знак гравитации: "вверх" всегда против неё
        double gsign = (this->m_gravity < 0) ? -1.0 : 1.0;

        double vel = this->m_yVelocity;
        bool jumped = false;

        if (f->cooldown > 0) {
            f->cooldown--;
        } else if (wasGround) {
            // Прыжок с земли / трамплин: был на земле, теперь большой толчок вверх
            if (std::fabs(vel) > 5.0 && vel * gsign < 0 && std::fabs(f->prevRawVel) < 5.0) {
                this->m_yVelocity = vel * s;
                jumped = true;
            }
        } else {
            // Орб в воздухе: резкий прирост скорости против гравитации
            if ((vel - f->prevRawVel) * gsign > 8.0) {
                this->m_yVelocity = vel * s;
                jumped = true;
            }
        }
        f->prevRawVel = vel;
        if (jumped) f->cooldown = 2;

        // Гравитация пропорциональна размеру: вместе с масштабированным толчком
        // это даёт высоту прыжка ~ размеру, а время полёта — как у обычного куба,
        // то есть ровно 1 оборот за прыжок при любом размере.
        this->m_gravity = gsign * f->baseGravity * s;

        // Управление размером
        if (isKeyDown('Z')) f->userScale = std::max(0.2f, f->userScale - 0.01f);
        if (isKeyDown('X')) f->userScale = std::min(3.0f, f->userScale + 0.01f);
        if (isKeyDown('C') && !f->cWasDown) f->userScale = 1.0f;
        f->cWasDown = isKeyDown('C');

        // Визуал: масштаб + выравнивание низа куба по низу хитбокса
        if (auto* main = this->m_mainLayer) {
            main->setScale(s);
            float offset = (s - 1.0f) * 15.0f;
            if (this->m_isUpsideDown) offset = -offset;
            main->setPositionY(offset);
        }
    }
};
