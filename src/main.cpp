#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <algorithm>
#include <cmath>
#include <windows.h>

using namespace geode::prelude;

static float g_scale = 1.0f;
static int g_cooldown = 0;

// Превращает название клавиши ("X", "Z", "C", цифры) в VK-код
static int vkFromName(std::string name) {
    if (name.empty()) return 0;
    std::transform(name.begin(), name.end(), name.begin(), ::toupper);
    char c = name[0];
    if (c >= 'A' && c <= 'Z') return c;          // A..Z = 0x41..0x5A
    if (c >= '0' && c <= '9') return c;          // 0..9 = 0x30..0x39
    if (name == "SPACE") return VK_SPACE;
    if (name == "SHIFT") return VK_SHIFT;
    if (name == "CTRL") return VK_CONTROL;
    if (name == "UP") return VK_UP;
    if (name == "DOWN") return VK_DOWN;
    if (name == "LEFT") return VK_LEFT;
    if (name == "RIGHT") return VK_RIGHT;
    return 0;
}

static float clampToSettings(float s) {
    float mn = (float)Mod::get()->getSettingValue<double>("min-scale");
    float mx = (float)Mod::get()->getSettingValue<double>("max-scale");
    return std::clamp(s, mn, mx);
}

static void handleKeys() {
    static bool wasGrow = false;
    static bool wasShrink = false;
    static bool wasReset = false;

    int vkGrow = vkFromName(Mod::get()->getSettingValue<std::string>("grow-key"));
    int vkShrink = vkFromName(Mod::get()->getSettingValue<std::string>("shrink-key"));
    int vkReset = vkFromName(Mod::get()->getSettingValue<std::string>("reset-key"));

    float step = (float)Mod::get()->getSettingValue<double>("step");

    bool grow = vkGrow && (GetAsyncKeyState(vkGrow) & 0x8000);
    bool shrink = vkShrink && (GetAsyncKeyState(vkShrink) & 0x8000);
    bool reset = vkReset && (GetAsyncKeyState(vkReset) & 0x8000);

    // Реагируем только на само нажатие, не на удержание
    if (grow && !wasGrow) g_scale = clampToSettings(g_scale + step);
    if (shrink && !wasShrink) g_scale = clampToSettings(g_scale - step);
    if (reset && !wasReset) g_scale = 1.0f;

    wasGrow = grow;
    wasShrink = shrink;
    wasReset = reset;
}

// Масштабируем хитбокс: низ на месте при обычной гравитации,
// верх на месте при перевёрнутой — куб всегда стоит на опоре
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
        int started = 0;
    };

    void update(float dt) {
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        auto& f = m_fields;
        if (f->started++ == 0) log::info("[SizePlayer] запущен");
        if (f->baseGravity == 0.0) f->baseGravity = std::fabs(this->m_gravity);

        handleKeys();

        float s = clampToSettings(g_scale);
        float k = std::pow(s, 0.5f); // корень размера: один оборот за прыжок сохраняется

        // Импульс прыжка/орба/трамплина — один раз за событие
        if (g_cooldown > 0) g_cooldown--;
        if (g_cooldown == 0 && std::fabs(this->m_yVelocity) > 5.0) {
            this->m_yVelocity *= k;
            g_cooldown = 2;
        }

        // Гравитация по размеру, если включено в настройках
        if (Mod::get()->getSettingValue<bool>("size-physics")) {
            double sign = (this->m_gravity < 0) ? -1.0 : 1.0;
            this->m_gravity = sign * f->baseGravity * k;
        }

        // Мягкое падение
        if (Mod::get()->getSettingValue<bool>("soft-fall")) {
            double maxFall = 15.0 * k;
            if (this->m_gravity > 0) {
                if (this->m_yVelocity < -maxFall) this->m_yVelocity = -maxFall;
            } else {
                if (this->m_yVelocity > maxFall) this->m_yVelocity = maxFall;
            }
        }

        // Визуал: масштаб от центра, переворот сохраняем, куб держится на земле
        if (auto* main = this->m_mainLayer) {
            float sgnY = (main->getScaleY() < 0) ? -1.0f : 1.0f;
            main->setScaleX(s);
            main->setScaleY(s * sgnY);
            float sgn = this->m_isUpsideDown ? -1.0f : 1.0f;
            main->setPositionY((s - 1.0f) * 15.0f * sgn);
        }
    }

    // Хитбокс для столкновений — масштабируется под размер куба
    bool collidedWithObjectInternal(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this) {
            float s = clampToSettings(g_scale);
            if (std::fabs(s - 1.0f) > 0.0001f) {
                scaleRect(rect, s, this->m_isUpsideDown);
            }
        }
        return PlayerObject::collidedWithObjectInternal(dt, obj, rect, skipCheck);
    }

    bool collidedWithObject(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this) {
            float s = clampToSettings(g_scale);
            if (std::fabs(s - 1.0f) > 0.0001f) {
                scaleRect(rect, s, this->m_isUpsideDown);
            }
        }
        return PlayerObject::collidedWithObject(dt, obj, rect, skipCheck);
    }
};
