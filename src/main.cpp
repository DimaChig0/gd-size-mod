#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

// Плавность прыжка: 0.5 = мягко, 1.0 = резко по размеру
static constexpr float JUMP_EXPONENT = 0.5f;

// Мягкость падения: меньше — воздушнее, больше — тяжелее
static constexpr double MAX_FALL_SPEED = 15.0;

#ifdef GEODE_IS_WINDOWS
#include <windows.h>
static bool isKeyDown(int key) {
    return (GetAsyncKeyState(key) & 0x8000) != 0;
}
#endif

// Масштабируем коробку: низ на месте (обычная гравитация),
// верх на месте (перевёрнутая) — куб стоит на опоре, а не проваливается
static cocos2d::CCRect scaleBox(cocos2d::CCRect r, float s, bool flipped) {
    float cx = r.origin.x + r.size.width * 0.5f;
    float w = r.size.width * s;
    float h = r.size.height * s;
    r.origin.x = cx - w * 0.5f;
    if (flipped) r.origin.y = r.origin.y + r.size.height - h;
    r.size.width = w;
    r.size.height = h;
    return r;
}

class $modify(SizePlayer, PlayerObject) {
    struct Fields {
        float userScale = 1.0f;
        bool cWasDown = false;
        double baseGravity = 0.0;
        double prevVel = 0.0;
        int cooldown = 0;
        int announced = 0;
    };

    void update(float dt) {
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        auto& f = m_fields;
        if (f->announced++ == 0) log::info("[SizePlayer] v10 активен");
        if (f->baseGravity == 0.0) f->baseGravity = std::fabs(this->m_gravity);

        // Управление размером
        if (isKeyDown('Z')) f->userScale = std::max(0.2f, f->userScale - 0.01f);
        if (isKeyDown('X')) f->userScale = std::min(3.0f, f->userScale + 0.01f);
        if (isKeyDown('C') && !f->cWasDown) f->userScale = 1.0f;
        f->cWasDown = isKeyDown('C');

        float s = f->userScale;
        float k = std::pow(s, JUMP_EXPONENT);

        // Импульс прыжка/орба/трамплина: мягкое масштабирование по корню
        if (f->cooldown > 0) f->cooldown--;
        double vel = this->m_yVelocity;
        if (f->cooldown == 0 && std::fabs(vel - f->prevVel) > 6.0) {
            this->m_yVelocity = vel * k;
            f->cooldown = 2;
        }
        f->prevVel = this->m_yVelocity;

        // Гравитация: тоже по корню — время полёта обычное, один оборот
        double signNow = (this->m_gravity < 0) ? -1.0 : 1.0;
        this->m_gravity = signNow * f->baseGravity * k;

        // Мягкое падение: не даём кубу разгоняться вниз слишком сильно.
        // Порог масштабируется с размером: большой падает тяжелее обычного,
        // но без резкого "бухания", маленький — совсем легко.
        double maxFall = MAX_FALL_SPEED * k;
        if (signNow > 0) {
            if (this->m_yVelocity < -maxFall) this->m_yVelocity = -maxFall;
        } else {
            if (this->m_yVelocity > maxFall) this->m_yVelocity = maxFall;
        }

        // Визуал: масштаб + сохранение переворота (баг проваливания)
        if (auto* main = this->m_mainLayer) {
            float sgn = 1.0f;
            if (this->m_isUpsideDown && this->getScaleY() >= 0) sgn = -1.0f;
            main->setScaleX(s);
            main->setScaleY(s * sgn);
            main->setPositionY((s - 1.0f) * 15.0f * sgn);
        }
    }

    // НАСТОЯЩИЙ ХИТБОКС: игра вызывает это для ВСЕХ проверок —
    // пол, потолок, блоки, стены, шипы. Вернули масштабированную коробку.
    cocos2d::CCRect getOuterBounds() {
        auto r = PlayerObject::getOuterBounds();
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this) {
            float s = m_fields->userScale;
            if (std::fabs(s - 1.0f) > 0.0001f) {
                r = scaleBox(r, s, this->m_isUpsideDown);
            }
        }
        return r;
    }

    // Внутренняя коробка (шипы и опасности) — тоже настоящая
    cocos2d::CCRect getInnerRect() {
        auto r = PlayerObject::getInnerRect();
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this) {
            float s = m_fields->userScale;
            if (std::fabs(s - 1.0f) > 0.0001f) {
                r = scaleBox(r, s, this->m_isUpsideDown);
            }
        }
        return r;
    }
};
