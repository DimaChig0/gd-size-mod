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
        double prevVelY = 0.0;
    };

    void update(float dt) {
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        auto& f = m_fields;
        float s = f->userScale;

        if (f->baseGravity == 0.0) {
            f->baseGravity = std::fabs(this->m_gravity);
        }

        // 1) Прыжок: поймали толчок от земли — масштабируем его под размер
        double vel = this->m_yVelocity;
        if (std::fabs(f->prevVelY) < 1.0 && std::fabs(vel) > 5.0) {
            this->m_yVelocity = vel * s;
        }
        f->prevVelY = this->m_yVelocity;

        // 2) Гравитация: масштаб x размер (сохраняем знак для порталов).
        //    Толчок и гравитация растут одинаково -> время полёта обычное,
        //    значит один оборот за прыжок, а высота прыжка равна размеру.
        double sign = this->m_gravity < 0 ? -1.0 : 1.0;
        this->m_gravity = sign * f->baseGravity * s;

        // 3) Управление
        if (isKeyDown('Z')) f->userScale = std::max(0.2f, f->userScale - 0.01f);
        if (isKeyDown('X')) f->userScale = std::min(3.0f, f->userScale + 0.01f);
        if (isKeyDown('C') && !f->cWasDown) f->userScale = 1.0f;
        f->cWasDown = isKeyDown('C');

        // 4) Визуал: масштаб внутреннего слоя + выравнивание низа по хитбоксу
        if (auto* main = this->m_mainLayer) {
            main->setScale(s);
            float offset = (s - 1.0f) * 15.0f;
            if (this->m_isUpsideDown) offset = -offset;
            main->setPositionY(offset);
        }
    }
};
