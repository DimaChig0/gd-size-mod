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
        double prevRawVel = 0.0;
        int cooldown = 0;
        int logged = 0;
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

        // 1) Импульс: большой скачок скорости за кадр = прыжок/орб/трамплин.
        //    Знак-независимо, один раз, с кулдауном от повторов.
        if (f->cooldown > 0) f->cooldown--;
        double vel = this->m_yVelocity;
        if (f->cooldown == 0 && std::fabs(vel - f->prevRawVel) > 7.0) {
            this->m_yVelocity = vel * s;
            f->cooldown = 2;
        }
        f->prevRawVel = this->m_yVelocity;

        // 2) Гравитация пропорциональна размеру (знак сохраняем для порталов).
        //    Толчок и гравитация растут одинаково -> высота ~ размеру,
        //    время полёта обычное -> один оборот за прыжок.
        double sign = this->m_gravity < 0 ? -1.0 : 1.0;
        this->m_gravity = sign * f->baseGravity * s;

        // 3) Управление
        if (isKeyDown('Z')) f->userScale = std::max(0.2f, f->userScale - 0.01f);
        if (isKeyDown('X')) f->userScale = std::min(3.0f, f->userScale + 0.01f);
        if (isKeyDown('C') && !f->cWasDown) f->userScale = 1.0f;
        f->cWasDown = isKeyDown('C');

        // 4) Нативный путь: масштаб игрока + пересчёт хитбокса самой игрой
        //    (тот же механизм, что у мини-порталов)
        if (std::fabs(this->getScale() - f->userScale) > 0.0001f) {
            this->setScale(f->userScale);
            this->updatePlayerScale();
        }
    }

    // Диагностика: проверяем, что игра передаёт нам увеличенный рект
    bool collidedWithObject(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this && m_fields->userScale != 1.0f && m_fields->logged < 5) {
            m_fields->logged++;
            log::info("[rect] scale={} size={}x{}", m_fields->userScale, rect.size.width, rect.size.height);
        }
        return PlayerObject::collidedWithObject(dt, obj, rect, skipCheck);
    }
};
