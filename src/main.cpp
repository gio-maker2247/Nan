#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

namespace {
    bool g_enabled = true;
    int g_frame = 0;
    CCLabelBMFont* g_counter = nullptr;

    void showToggleState() {
        FLAlertLayer::create(
            "Frame Perfect Counter",
            g_enabled ? "Frame Perfect Counter: <cg>ON</c>" : "Frame Perfect Counter: <cr>OFF</c>",
            "Close"
        )->show();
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
        showToggleState();
    }
};

class $modify(FPCPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay) {
        if (!PlayLayer::init(level, useReplay)) return false;
        g_frame = 0;
        g_counter = nullptr;
        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);
        ++g_frame;

        if (!g_enabled) {
            if (g_counter) {
                g_counter->removeFromParent();
                g_counter = nullptr;
            }
            return;
        }

        if (!g_counter) {
            g_counter = CCLabelBMFont::create("FRAME 0", "bigFont.fnt");
            if (g_counter) {
                g_counter->setScale(0.32f);
                g_counter->setAnchorPoint({0.f, 1.f});
                g_counter->setPosition({12.f, CCDirector::get()->getWinSize().height - 12.f});
                this->addChild(g_counter, 9999);
            }
        }

        if (g_counter) {
            auto value = "FRAME " + std::to_string(g_frame);
            g_counter->setString(value.c_str());
        }
    }
};
