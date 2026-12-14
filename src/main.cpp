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

class $modify(SizePlayer, PlayerObject) {
    struct Fields {
        float userScale = 1.0f;
        bool cWasDown = false;
        double baseGravity = 0.0;
        double prevVel = 0.0;
        int cooldown = 0;
        int announced = 0;
        int logged = 0;
        bool nativeVisual = false; // масштабирует ли нас родной путь игры
    };

    void update(float dt) {
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        auto& f = m_fields;
        if (f->announced++ == 0) log::info("[SizePlayer] v11 активен");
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

        // Гравитация по корню: время полёта обычное, один оборот за прыжок
        double signNow = (this->m_gravity < 0) ? -1.0 : 1.0;
        this->m_gravity = signNow * f->baseGravity * k;

        // Мягкое падение: не даём разгоняться вниз слишком сильно
        double maxFall = MAX_FALL_SPEED * k;
        if (signNow > 0) {
            if (this->m_yVelocity < -maxFall) this->m_yVelocity = -maxFall;
        } else {
            if (this->m_yVelocity > maxFall) this->m_yVelocity = maxFall;
        }

        // РОДНОЙ ПУТЬ: пишем масштаб в переменную размера игрока
        // и вызываем игровой setScale (его переопределение) — тот же путь,
        // что у порталов размера. Игра сама правит визуал и коллизии.
        if (std::fabs(this->getScale() - s) > 0.001f) {
            this->m_vehicleSize = s;
            this->setScale(s);
            if (f->logged < 1) {
                f->logged = 1;
                log::info("[SizePlayer] setScale({}) применён", s);
            }
        }

        // Проверка: занялся ли визуалом родной путь игры
        auto* main = this->m_mainLayer;
        if (main) {
            float ms = main->getScale();
            if (std::fabs(ms - s) < 0.01f) {
                f->nativeVisual = true;
            } else if (std::fabs(ms - 1.0f) < 0.01f) {
                // игра не масштабировала визуал — подстраховка вручную
                f->nativeVisual = false;
                float sgn = this->m_isUpsideDown ? -1.0f : 1.0f;
                main->setScaleX(s);
                main->setScaleY(s * sgn);
                main->setPositionY((s - 1.0f) * 15.0f * sgn);
            }
        }
    }

    // Подстраховка хитбокса на блоках: если игра отдала НЕмасштабированную
    // коробку (~30 пикселей) — масштабируем её сами, под размер куба.
    static bool tryScaleRect(cocos2d::CCRect& rect, float s, bool flipped) {
        if (std::fabs(rect.size.width - 30.0f) > 2.0f) return false; // уже родная
        float cx = rect.origin.x + rect.size.width * 0.5f;
        if (flipped) {
            rect.origin.y = rect.origin.y + rect.size.height - 30.0f * s;
        }
        rect.origin.x = cx - 15.0f * s;
        rect.size.width = 30.0f * s;
        rect.size.height = 30.0f * s;
        return true;
    }

    bool collidedWithObjectInternal(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this) {
            float s = m_fields->userScale;
            if (std::fabs(s - 1.0f) > 0.0001f) {
                bool scaled = tryScaleRect(rect, s, this->m_isUpsideDown);
                if (scaled && m_fields->logged < 4) {
                    m_fields->logged++;
                    log::info("[hitbox] подстраховали коробку {}x{} (scale={})",
                        rect.size.width, rect.size.height, s);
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
                tryScaleRect(rect, s, this->m_isUpsideDown);
            }
        }
        return PlayerObject::collidedWithObject(dt, obj, rect, skipCheck);
    }
};
