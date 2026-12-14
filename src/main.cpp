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
        double baseRotation = 0.0;
        double prevVel = 0.0;
        int cooldown = 0;
        int logged = 0;
    };

    void update(float dt) {
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        auto& f = m_fields;

        if (f->baseGravity == 0.0)  f->baseGravity  = std::fabs(this->m_gravity);
        if (f->baseRotation == 0.0) f->baseRotation = std::fabs(this->m_rotationSpeed);

        // Управление размером
        if (isKeyDown('Z')) f->userScale = std::max(0.2f, f->userScale - 0.01f);
        if (isKeyDown('X')) f->userScale = std::min(3.0f, f->userScale + 0.01f);
        if (isKeyDown('C') && !f->cWasDown) f->userScale = 1.0f;
        f->cWasDown = isKeyDown('C');
        float s = f->userScale;

        // Импульс: нормируем к эталонному прыжку при любом размере.
        // Резкий скачок скорости за кадр = прыжок/орб/трамплин.
        if (f->cooldown > 0) f->cooldown--;
        double vel = this->m_yVelocity;
        if (f->cooldown == 0 && std::fabs(vel - f->prevVel) > 7.0) {
            double dir = (vel > f->prevVel) ? 1.0 : -1.0;
            this->m_yVelocity = dir * v0Jump();
            f->cooldown = 2;
        }
        f->prevVel = this->m_yVelocity;

        // Гравитация: делится на размер (знак порталов сохраняем).
        // Высота и дальность прыжка автоматически пропорциональны размеру.
        double gsign = (this->m_gravity < 0) ? -1.0 : 1.0;
        this->m_gravity = gsign * f->baseGravity / s;

        // Вращение: тоже делится на размер -> ровно один оборот за прыжок
        double rsign = (this->m_rotationSpeed < 0) ? -1.0 : 1.0;
        this->m_rotationSpeed = rsign * f->baseRotation / s;

        // ВИЗУАЛ И ХИТБОКС: нативный путь игры (как мини-порталы).
        // Сначала пишем в переменную игры, потом пересчитываем —
        // именно этот порядок был сломан раньше.
        if (std::fabs(this->m_playerScale - s) > 0.0001f) {
            this->m_playerScale = s;
            this->updatePlayerScale();
        }
    }

    double v0Jump() {
        return 11.180032; // эталонный импульс прыжка куба
    }

    // Диагностика хитбокса: в логе должно быть size ~ 30*s
    bool collidedWithObject(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this && m_fields->userScale != 1.0f && m_fields->logged < 5) {
            m_fields->logged++;
            log::info("[rect] scale={} size={}x{}", m_fields->userScale, rect.size.width, rect.size.height);
        }
        return PlayerObject::collidedWithObject(dt, obj, rect, skipCheck);
    }
};
