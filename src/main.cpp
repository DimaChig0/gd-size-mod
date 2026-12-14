#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <algorithm>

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
    };

    void update(float dt) {
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        auto& f = m_fields;

        // Запоминаем обычную гравитацию уровня один раз
        if (f->baseGravity <= 0.0) {
            f->baseGravity = this->m_gravity;
        }

        auto& s = f->userScale;
        if (isKeyDown('Z')) s = std::max(0.2f, s - 0.01f);
        if (isKeyDown('X')) s = std::min(3.0f, s + 0.01f);
        if (isKeyDown('C') && !f->cWasDown) s = 1.0f;
        f->cWasDown = isKeyDown('C');

        // Визуальный размер
        PlayerObject::setScale(s);

        // Чем больше игрок — тем слабее гравитация
        this->m_gravity = f->baseGravity / std::max(1.0f, s);
    }

    // Хитбокс: подгоняем прямоугольник препятствия под размер игрока
    bool collidedWithObject(float dt, GameObject* obj, cocos2d::CCRect rect, bool skipCheck, bool skipPre) {
        auto pl = PlayLayer::get();
        if (pl && pl->m_player1 == this) {
            float s = m_fields->userScale;
            if (s != 1.0f) {
                float delta = (s - 1.0f) * 15.0f; // 15 = половина базового размера игрока
                rect.origin.x -= delta;
                rect.origin.y -= delta;
                rect.size.width += delta * 2.0f;
                rect.size.height += delta * 2.0f;
            }
        }
        return PlayerObject::collidedWithObject(dt, obj, rect, skipCheck, skipPre);
    }
};
