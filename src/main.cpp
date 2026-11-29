#include "playback/PlaybackController.hpp"
#include "ui/MacroPanel.hpp"

#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>

using namespace geode::prelude;
using namespace peko;

namespace {
uint64_t readAttemptFrame(GJBaseGameLayer* self) {
    // VERIFIED common bot sync field on 2.2; if bindings rename it, adjust here only.
    return static_cast<uint64_t>(self->m_gameState.m_currentProgress);
}
}

class $modify(PekoPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto btnSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
        if (!btnSpr) {
            btnSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        }
        if (btnSpr) {
            btnSpr->setScale(0.55f);
        }
        auto btn = CCMenuItemSpriteExtra::create(
            btnSpr,
            this,
            menu_selector(PekoPauseLayer::onPekoActuator)
        );
        btn->setID("peko-actuator-btn"_spr);

        // Prefer node-ids menu; fall back to creating our own.
        if (auto menu = this->getChildByID("right-button-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        else if (auto menu = this->getChildByID("left-button-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        else {
            auto menu = CCMenu::create();
            menu->setPosition({30.f, CCDirector::sharedDirector()->getWinSize().height - 40.f});
            menu->addChild(btn);
            menu->setID("peko-actuator-menu"_spr);
            this->addChild(menu);
        }
    }

    void onPekoActuator(CCObject*) {
        if (auto panel = MacroPanel::create()) {
            panel->show();
        }
    }
};

class $modify(PekoPlayLayer, PlayLayer) {
    void resetLevel() {
        PlayLayer::resetLevel();
        PlaybackController::get().onLevelReset();
    }

    void loadFromCheckpoint(CheckpointObject* checkpoint) {
        PlayLayer::loadFromCheckpoint(checkpoint);
        auto frame = readAttemptFrame(this);
        PlaybackController::get().onCheckpointLoad(frame);
    }
};

class $modify(PekoGJBaseGameLayer, GJBaseGameLayer) {
    void update(float dt) {
        GJBaseGameLayer::update(dt);

        // Drive serial commands from the attempt frame counter.
        if (typeinfo_cast<PlayLayer*>(this)) {
            PlaybackController::get().onFrame(readAttemptFrame(this));
        }
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        // PlayerButton::Jump == 1 in 2.2
        if (button == 1) {
            PlaybackController::get().onPlayerJump(!isPlayer1, down);
        }
    }
};

$on_mod(Loaded) {
    auto dir = PlaybackController::get().macrosDir();
    log::info("Peko Actuator loaded. Macros folder: {}", dir);
}
