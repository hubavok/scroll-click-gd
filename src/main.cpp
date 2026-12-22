#include <Geode/Geode.hpp>
#include <Geode/modify/CCMouseDispatcher.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

// Seconds left before the scroll "button" is released (0 = not held)
static float s_holdLeft = 0.f;

class $modify(CCMouseDispatcher) {
    bool dispatchScrollMSG(float y, float x) {
        auto level = PlayLayer::get();

        // Only take over the wheel during active gameplay,
        // so scrolling in menus and the pause screen still works
        if (level && !level->m_isPaused && y != 0.f) {
            // Scrolling down (positive y) lets go at once
            if (y > 0.f) {
                if (s_holdLeft > 0.f) {
                    s_holdLeft = 0.f;
                    level->handleButton(false, static_cast<int>(PlayerButton::Jump), true);
                }
                return true;
            }

            if (s_holdLeft <= 0.f) {
                level->handleButton(true, static_cast<int>(PlayerButton::Jump), true);
            }
            // Every notch restarts the timer, so fast scrolling keeps holding
            s_holdLeft = Mod::get()->getSettingValue<int64_t>("hold-ms") / 1000.f;
            return true;
        }

        return CCMouseDispatcher::dispatchScrollMSG(y, x);
    }
};

class $modify(GJBaseGameLayer) {
    void update(float dt) {
        GJBaseGameLayer::update(dt);

        // Let go once the scrolling has paused for long enough
        if (s_holdLeft > 0.f) {
            s_holdLeft -= dt;
            if (s_holdLeft <= 0.f) {
                this->handleButton(false, static_cast<int>(PlayerButton::Jump), true);
            }
        }
    }
};
