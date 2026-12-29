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
    uint64_t g_pressCount = 0;
    uint64_t g_releaseCount = 0;
    bool g_havePress = false;
    bool g_haveRelease = false;
    CCLabelBMFont* g_hud = nullptr;

    void resetRunState() {
        g_simFrame = 0;
        g_lastPressFrame = 0;
        g_lastReleaseFrame = 0;
        g_pressCount = 0;
        g_releaseCount = 0;
        g_havePress = false;
        g_haveRelease = false;
        if (g_hud) {
            g_hud->removeFromParent();
            g_hud = nullptr;
        }
    }

    void updateHUD(PlayLayer* layer) {
        if (!layer || !g_enabled) return;
        if (!g_hud) {
            g_hud = CCLabelBMFont::create("FRAME PERFECT COUNTER: READY", "bigFont.fnt");
            if (!g_hud) return;
            g_hud->setScale(0.30f);
            g_hud->setAnchorPoint({0.f, 1.f});
            g_hud->setPosition({12.f, CCDirector::get()->getWinSize().height - 12.f});
            layer->addChild(g_hud, 10000);
        }

        char text[160];
        if (g_havePress || g_haveRelease) {
            const auto hold = (g_havePress && g_haveRelease && g_lastReleaseFrame >= g_lastPressFrame)
                ? g_lastReleaseFrame - g_lastPressFrame : 0;
            snprintf(text, sizeof(text),
                "FPC  PRESS:%llu  RELEASE:%llu  HOLD:%llu  INPUTS:%llu",
                static_cast<unsigned long long>(g_lastPressFrame),
                static_cast<unsigned long long>(g_lastReleaseFrame),
                static_cast<unsigned long long>(hold),
                static_cast<unsigned long long>(g_pressCount + g_releaseCount));
        } else {
            snprintf(text, sizeof(text), "FPC  WAITING FOR INPUT  FRAME:%llu",
                static_cast<unsigned long long>(g_simFrame));
        }
        g_hud->setString(text);
    }
}

class FPCSettingsPopup : public CCLayer {
protected:
    bool init() {
        if (!CCLayer::init()) return false;
        this->setTouchEnabled(true);

        auto win = CCDirector::get()->getWinSize();
        auto panel = CCLayerColor::create({35, 38, 48, 245}, 230.f, 112.f);
        panel->setPosition({(win.width - 230.f) / 2.f, (win.height - 112.f) / 2.f});
        this->addChild(panel);

        auto title = CCLabelBMFont::create("FRAME PERFECT COUNTER", "goldFont.fnt");
        title->setScale(0.42f);
        title->setPosition({115.f, 87.f});
        panel->addChild(title);

        auto state = CCLabelBMFont::create(g_enabled ? "STATUS: ON" : "STATUS: OFF", "bigFont.fnt");
        state->setScale(0.42f);
        state->setPosition({115.f, 59.f});
        state->setTag(701);
        panel->addChild(state);

        auto toggleLabel = CCLabelBMFont::create(g_enabled ? "TURN OFF" : "TURN ON", "goldFont.fnt");
        toggleLabel->setScale(0.48f);
        auto toggleItem = CCMenuItemLabel::create(toggleLabel, this, menu_selector(FPCSettingsPopup::onToggle));
        toggleItem->setTag(702);
        auto closeLabel = CCLabelBMFont::create("CLOSE", "goldFont.fnt");
        closeLabel->setScale(0.42f);
        auto closeItem = CCMenuItemLabel::create(closeLabel, this, menu_selector(FPCSettingsPopup::onClose));

        auto menu = CCMenu::create();
        menu->setPosition({115.f, 27.f});
        toggleItem->setPosition({-42.f, 0.f});
        closeItem->setPosition({65.f, 0.f});
        menu->addChild(toggleItem);
        menu->addChild(closeItem);
        panel->addChild(menu);
        return true;
    }

    void onToggle(CCObject*) {
        g_enabled = !g_enabled;
        if (!g_enabled) resetRunState();
        auto panel = static_cast<CCLayerColor*>(this->getChildren()->objectAtIndex(0));
        if (!panel) return;
        auto state = static_cast<CCLabelBMFont*>(panel->getChildByTag(701));
        if (state) state->setString(g_enabled ? "STATUS: ON" : "STATUS: OFF");
        auto menu = static_cast<CCMenu*>(panel->getChildByTag(0));
        if (!menu) return;
        auto item = static_cast<CCMenuItemLabel*>(menu->getChildByTag(702));
        if (!item) return;
        auto label = static_cast<CCLabelBMFont*>(item->getChildren()->objectAtIndex(0));
        if (label) label->setString(g_enabled ? "TURN OFF" : "TURN ON");
    }

    void onClose(CCObject*) { this->removeFromParent(); }

public:
    static FPCSettingsPopup* create() {
        auto ret = new FPCSettingsPopup();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(FPCPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto sprite = CCSprite::createWithSpriteFrameName("GJ_timeIcon_001.png");
        if (!sprite) sprite = CCSprite::create("GJ_timeIcon_001.png");
        if (!sprite) return;
        sprite->setScale(0.72f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(FPCPauseLayer::onOpenCounterMenu));
        button->setID("frame-perfect-counter-menu"_spr);
        auto menu = this->getChildByID("right-button-menu");
        if (!menu) menu = this->getChildByIDRecursive("right-button-menu");
        if (menu) {
            menu->addChild(button);
            menu->updateLayout();
        }
    }

    void onOpenCounterMenu(CCObject*) {
        if (auto scene = CCDirector::get()->getRunningScene()) {
            scene->addChild(FPCSettingsPopup::create(), 100000);
        }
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
            if (g_hud) { g_hud->removeFromParent(); g_hud = nullptr; }
            return;
        }
        updateHUD(this);
    }
};

class $modify(FPCGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (g_enabled && isPlayer1) {
            if (down) {
                g_lastPressFrame = g_simFrame;
                g_havePress = true;
                ++g_pressCount;
            } else {
                g_lastReleaseFrame = g_simFrame;
                g_haveRelease = true;
                ++g_releaseCount;
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};
