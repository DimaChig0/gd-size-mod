#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

// Текущий размер — глобальный, меняется клавишами из настроек мода
static float g_userScale = 1.0f;
static int g_announced = 0;

static float clampToSettings(float s) {
    float mn = (float)Mod::get()->getSettingValue<double>("min-scale");
    float mx = (float)Mod::get()->getSettingValue<double>("max-scale");
    return std::clamp(s, mn, mx);
}

// Регистрация клавиш — значение берётся из настроек мода,
// пользователь может переназначить их в меню Geode
$on_mod(Loaded) {
    listenForKeybindSettingPresses("shrink-key",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat)
                g_userScale = clampToSettings(g_userScale - 0.15f);
        });
    listenForKeybindSettingPresses("grow-key",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat)
                g_userScale = clampToSettings(g_userScale + 0.15f);
        });
    listenForKeybindSettingPresses("reset-key",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) g_userScale = 1.0f;
        });
}

// Масштабируем хитбокс: низ на месте (обычная гравитация),
// верх на месте (перевёрнутая) — куб всегда стоит на опоре
static void scaleRect(cocos2d::CCRect& r, float s, bool flipped) {
    float cx = r.origin.x + r.size.width * 0.5f;
    float w = r.size.width * s;
    float h = r.size.height * s;
    r.origin.x = cx - w * 0.5f;
    if (flipped) r.origin.y = r.origin.y + r.size.height - h;
    r.size.width = w;
    r.size.height = h;
}

class $modify(SizePlayer, PlayerObject) {
    struct Fields {
        double baseGravity = 0.0;
        double prevVel = 0.0;
        int cooldown = 0;
        int logged = 0;
    };

    void update(float dt) {
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        auto& f = m_fields;
        if (g_announced++ == 0) log::info("[SizePlayer] 1.0 запущен");
        if (f->baseGravity == 0.0) f->baseGravity = std::fabs(this->m_gravity);

        float s = clampToSettings(g_userScale);
        bool smooth = Mod::get()->getSettingValue<bool>("smooth-jump");
        float k = std::pow(s, smooth ? 0.5f : 1.0f);

        // Импульс прыжка/орба/трамплина — масштабируем один раз за событие
        if (f->cooldown > 0) f->cooldown--;
        double vel = this->m_yVelocity;
        if (f->cooldown == 0 && std::fabs(vel - f->prevVel) > 6.0) {
            this->m_yVelocity = vel * k;
            f->cooldown = 2;
        }
        f->prevVel = this->m_yVelocity;

        // Гравитация по размеру: время полёта обычное, один оборот за прыжок
        double signNow = (this->m_gravity < 0) ? -1.0 : 1.0;
        if (std::fabs(this->m_gravity) < 0.0001) signNow = 1.0;
        this->m_gravity = signNow * f->baseGravity * k;

        // Мягкое падение
        if (Mod::get()->getSettingValue<bool>("soft-fall")) {
            double maxFall = 15.0 * k;
            if (signNow > 0) {
                if (this->m_yVelocity < -maxFall) this->m_yVelocity = -maxFall;
            } else {
                if (this->m_yVelocity > maxFall) this->m_yVelocity = maxFall;
            }
        }

        // Визуал: масштаб от центра, переворот игры сохраняем,
        // сдвиг вниз держит куб на земле (или на потолке при перевороте)
        if (auto* main = this->m_mainLayer) {
            float sgnY = (main->getScaleY() < 0) ? -1.0f : 1.0f;
            main->setScaleX(s);
            main->setScaleY(s * sgnY);
            float sgn = this->m_isUpsideDown ? -1.0f : 1.0f;
            main->setPositionY((s - 1.0f) * 15.0f * sgn);
        }
    }

    // Хитбокс для столкновений с объектами — масштабируется под размер
    bool collidedWithObjectInternal(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this) {
            float s = clampToSettings(g_userScale);
            if (std::fabs(s - 1.0f) > 0.0001f) {
                scaleRect(rect, s, this->m_isUpsideDown);
                if (m_fields->logged < 3) {
                    m_fields->logged++;
                    log::info("[hitbox] {}x{} при размере {}",
                        rect.size.width, rect.size.height, s);
                }
            }
        }
        return PlayerObject::collidedWithObjectInternal(dt, obj, rect, skipCheck);
    }

    bool collidedWithObject(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this) {
            float s = clampToSettings(g_userScale);
            if (std::fabs(s - 1.0f) > 0.0001f) {
                scaleRect(rect, s, this->m_isUpsideDown);
            }
        }
        return PlayerObject::collidedWithObject(dt, obj, rect, skipCheck);
    }
};
