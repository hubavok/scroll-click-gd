#include <Geode/Geode.hpp>
#include <Geode/modify/CCMouseDispatcher.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/utils/random.hpp>

using namespace geode::prelude;

static float s_holdLeft = 0.f;   // time until a normal scroll hold ends
static float s_spamLeft = 0.f;   // time until auto spam ends
static float s_toggleIn = 0.f;   // time until the next spam press or release
static float s_sinceNotch = 1.f; // time since the last scroll notch
static float s_lastDir = 0.f;
static bool s_down = false;      // whether the mod is holding the button

static void setButton(GJBaseGameLayer* level, bool down) {
    if (s_down == down) return;
    s_down = down;
    level->handleButton(down, static_cast<int>(PlayerButton::Jump), true);
}

// Once auto spam is used, GD treats this level session as test mode,
// so no progress is saved until you leave the level and enter it again
static void blockProgress(PlayLayer* level) {
    level->m_isTestMode = true;
    if (level->getChildByID("auto-spam-label"_spr)) return;

    auto label = CCLabelBMFont::create("Auto spam used - no progress", "bigFont.fnt");
    label->setID("auto-spam-label"_spr);
    label->setScale(0.35f);
    label->setOpacity(160);
    auto size = CCDirector::get()->getWinSize();
    label->setPosition({ size.width / 2.f, 12.f });
    level->addChild(label, 1000);
}

class $modify(CCMouseDispatcher) {
    bool dispatchScrollMSG(float y, float x) {
        auto level = PlayLayer::get();
        if (!level || level->m_isPaused || y == 0.f) {
            return CCMouseDispatcher::dispatchScrollMSG(y, x);
        }

        float dir = y > 0.f ? 1.f : -1.f;
        bool flicked = dir != s_lastDir && s_sinceNotch < 0.15f;
        s_lastDir = dir;
        s_sinceNotch = 0.f;

        // Fast up-and-down scrolling starts auto spam
        if (flicked || s_spamLeft > 0.f) {
            blockProgress(level);
            s_spamLeft = 0.15f;
            s_holdLeft = 0.f;
            return true;
        }

        if (dir > 0.f) { // scroll down: let go
            s_holdLeft = 0.f;
            setButton(level, false);
        } else {         // scroll up: hold
            s_holdLeft = Mod::get()->getSettingValue<int64_t>("hold-ms") / 1000.f;
            setButton(level, true);
        }
        return true;
    }
};

class $modify(GJBaseGameLayer) {
    void update(float dt) {
        GJBaseGameLayer::update(dt);
        s_sinceNotch += dt;

        if (s_spamLeft > 0.f) {
            s_spamLeft -= dt;
            s_toggleIn -= dt;
            if (s_spamLeft <= 0.f) {
                s_toggleIn = 0.f;
                setButton(this, false);
            } else if (s_toggleIn <= 0.f) {
                // A press plus a release is one click
                float cps = random::generate(35.f, 45.f);
                s_toggleIn += 0.5f / cps;
                if (s_toggleIn < 0.f) s_toggleIn = 0.f;
                setButton(this, !s_down);
            }
        } else if (s_holdLeft > 0.f) {
            s_holdLeft -= dt;
            if (s_holdLeft <= 0.f) setButton(this, false);
        }
    }
};
