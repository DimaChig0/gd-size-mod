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
        bool showedAlert = false;
    };

    void update(float dt) {
        PlayerObject::update(dt);

        // Работаем только с первым игроком в уровне (не в меню, не в dual)
        auto pl = PlayLayer::get();
        if (!pl || pl->m_player1 != this) return;

        // Диагностика: окно один раз при входе в уровень
        if (!m_fields->showedAlert) {
            m_fields->showedAlert = true;
            FLAlertLayer::create("SizeMod", "Mod works! Z = smaller, X = bigger, C = reset", "OK")->show();
            log::info("SizeMod: hook is alive");
        }

        auto& s = m_fields->userScale;
        float old = s;
        if (isKeyDown('Z')) s = std::max(0.05f, s - 0.01f);
        if (isKeyDown('X')) s = std::min(10.0f, s + 0.01f);
        if (isKeyDown('C') && !m_fields->cWasDown) s = 1.0f;
        m_fields->cWasDown = isKeyDown('C');

        if (s != old) {
            // базовый масштаб игры = текущий видимый / наш старый коэффициент
            float base = this->getScale() / old;
            // ставим напрямую в оригинал (без повторного умножения)
            PlayerObject::setScale(base * s);
        }
    }

    // Любой вызов setScale от самой игры тоже умножаем на наш коэффициент,
    // чтобы мод не слетал после респауна и работал вместе с мини-порталами
    void setScale(float scale) {
        PlayerObject::setScale(scale * m_fields->userScale);
    }
};
