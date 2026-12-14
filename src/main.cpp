#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

// Плавность прыжка: 0.5 = мягко (рекомендую), 1.0 = резко по размеру
static constexpr float JUMP_EXPONENT = 0.5f;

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
        double prevVel = 0.0;
        int cooldown = 0;
        int announced = 0;
        int logged = 0;
    };

    void update(float dt) {
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        auto& f = m_fields;
        if (f->announced++ == 0) log::info("[SizePlayer] v8 активен");
        if (f->baseGravity == 0.0) f->baseGravity = std::fabs(this->m_gravity);

        // Управление размером
        if (isKeyDown('Z')) f->userScale = std::max(0.2f, f->userScale - 0.01f);
        if (isKeyDown('X')) f->userScale = std::min(3.0f, f->userScale + 0.01f);
        if (isKeyDown('C') && !f->cWasDown) f->userScale = 1.0f;
        f->cWasDown = isKeyDown('C');

        float s = f->userScale;
        float k = std::pow(s, JUMP_EXPONENT);

        // Импульс прыжка/орба/трамплина — масштабируем один раз, мягко
        if (f->cooldown > 0) f->cooldown--;
        double vel = this->m_yVelocity;
        if (f->cooldown == 0 && std::fabs(vel - f->prevVel) > 6.0) {
            this->m_yVelocity = vel * k;
            f->cooldown = 2;
        }
        f->prevVel = this->m_yVelocity;

        // Гравитация по k: высота и старт мягкие, время полёта обычное
        double signNow = (this->m_gravity < 0) ? -1.0 : 1.0;
        this->m_gravity = signNow * f->baseGravity * k;

        // Визуал: масштаб + СОХРАНЕНИЕ ПЕРЕВОРОТА (баг проваливания был здесь)
        if (auto* main = this->m_mainLayer) {
            float sgn = 1.0f;
            if (this->m_isUpsideDown && this->getScaleY() >= 0) sgn = -1.0f;
            main->setScaleX(s);
            main->setScaleY(s * sgn);
            main->setPositionY((s - 1.0f) * 15.0f * sgn);
        }
    }

    // Хитбокс: пересобираем прямоугольник игрока (низ на месте, растёт вверх)
    bool collidedWithObjectInternal(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this) {
            float s = m_fields->userScale;
            if (std::fabs(s - 1.0f) > 0.0001f) {
                float cx = rect.origin.x + rect.size.width * 0.5f;
                rect.origin.x = cx - 15.0f * s;
                rect.size.width = 30.0f * s;
                rect.origin.y = rect.origin.y;
                rect.size.height = 30.0f * s;
                if (m_fields->logged < 3) {
                    m_fields->logged++;
                    log::info("[hitbox] scale={} box={}x{}", s, rect.size.width, rect.size.height);
                }
            }
        }
        return PlayerObject::collidedWithObjectInternal(dt, obj, rect, skipCheck);
    }

    bool collidedWithObject(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this) {
            float s = m_fields->userScale;
            if (std::fabs(s - 1.0f) > 0.0001f) {
                float cx = rect.origin.x + rect.size.width * 0.5f;
                rect.origin.x = cx - 15.0f * s;
                rect.size.width = 30.0f * s;
                rect.size.height = 30.0f * s;
            }
        }
        return PlayerObject::collidedWithObject(dt, obj, rect, skipCheck);
    }
};
