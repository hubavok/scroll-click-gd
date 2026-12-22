#include <Geode/Geode.hpp>
#include <Geode/modify/CCMouseDispatcher.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

// True while a scroll "click" is being held, waiting to be released
static bool s_scrollHeld = false;

class $modify(CCMouseDispatcher) {
    bool dispatchScrollMSG(float y, float x) {
        auto level = PlayLayer::get();

        // Only take over the wheel during active gameplay,
        // so scrolling in menus and the pause screen still works
        if (level && !level->m_isPaused && y != 0.f) {
            if (!s_scrollHeld) {
                s_scrollHeld = true;
                level->handleButton(true, static_cast<int>(PlayerButton::Jump), true);
            }
            return true;
        }

        return CCMouseDispatcher::dispatchScrollMSG(y, x);
    }
};

class $modify(GJBaseGameLayer) {
    void update(float dt) {
        GJBaseGameLayer::update(dt);

        // Release after the game has had one update with the button down
        if (s_scrollHeld) {
            s_scrollHeld = false;
            this->handleButton(false, static_cast<int>(PlayerButton::Jump), true);
        }
    }
};
