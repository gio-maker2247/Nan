#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

namespace {
    bool g_enabled = false;
    uint64_t g_simFrame = 0;
    uint64_t g_lastPressFrame = 0;
    uint64_t g_lastReleaseFrame = 0;
    bool g_havePress = false;
    bool g_haveRelease = false;
    bool g_lastWasPress = false;
    CCLabelBMFont* g_hud = nullptr;

    void resetRunState() {
        g_simFrame = 0;
        g_lastPressFrame = 0;
        g_lastReleaseFrame = 0;
        g_havePress = false;
        g_haveRelease = false;
        g_lastWasPress = false;
        if (g_hud) {
            g_hud->removeFromParent();
            g_hud = nullptr;
        }
    }

    void updateHUD(PlayLayer* layer) {
        if (!layer || !g_enabled) return;

        if (!g_hud) {
            g_hud = CCLabelBMFont::create("FPC: waiting for input", "bigFont.fnt");
            if (!g_hud) return;
            g_hud->setScale(0.28f);
            g_hud->setAnchorPoint({0.f, 1.f});
            g_hud->setPosition({12.f, CCDirector::get()->getWinSize().height - 12.f});
            layer->addChild(g_hud, 10000);
        }

        char text[96];
        if (g_havePress && g_haveRelease) {
            auto delta = g_lastReleaseFrame >= g_lastPressFrame
                ? g_lastReleaseFrame - g_lastPressFrame : 0;
            snprintf(text, sizeof(text), "FPC INPUT  P:%llu  R:%llu  HOLD:%llu",
                static_cast<unsigned long long>(g_lastPressFrame),
                static_cast<unsigned long long>(g_lastReleaseFrame),
                static_cast<unsigned long long>(delta));
        }
        else if (g_havePress) {
            snprintf(text, sizeof(text), "FPC INPUT  PRESS:%llu",
                static_cast<unsigned long long>(g_lastPressFrame));
        }
        else {
            snprintf(text, sizeof(text), "FPC: waiting for input");
        }
        g_hud->setString(text);
    }
}

class $modify(FPCPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_timeIcon_001.png");
        if (!sprite) return;
        sprite->setScale(0.72f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(FPCPauseLayer::onToggleCounter)
        );
        button->setID("frame-perfect-counter-toggle"_spr);

        auto menu = this->getChildByID("right-button-menu");
        if (!menu) menu = this->getChildByIDRecursive("right-button-menu");
        if (menu) {
            menu->addChild(button);
            menu->updateLayout();
        }
    }

    void onToggleCounter(CCObject*) {
        g_enabled = !g_enabled;
        if (!g_enabled) resetRunState();
        FLAlertLayer::create(
            "Frame Perfect Counter",
            g_enabled ? "Frame Perfect Counter: <cg>ON</c>" : "Frame Perfect Counter: <cr>OFF</c>",
            "Close"
        )->show();
    }
};

class $modify(FPCPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay) {
        if (!PlayLayer::init(level, useReplay)) return false;
        resetRunState();
        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);
        ++g_simFrame;
        if (!g_enabled) {
            if (g_hud) {
                g_hud->removeFromParent();
                g_hud = nullptr;
            }
            return;
        }
        updateHUD(this);
    }
};

class $modify(FPCGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (g_enabled) {
            if (down) {
                g_lastPressFrame = g_simFrame;
                g_havePress = true;
            }
            else {
                g_lastReleaseFrame = g_simFrame;
                g_haveRelease = true;
            }
            g_lastWasPress = down;
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};
