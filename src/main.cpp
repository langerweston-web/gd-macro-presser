#include "playback/PlaybackController.hpp"
#include "ui/MacroPanel.hpp"

#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/loader/Mod.hpp>

using namespace geode::prelude;
using namespace peko;

namespace {
uint64_t readAttemptFrame(GJBaseGameLayer* self) {
    return static_cast<uint64_t>(self->m_gameState.m_currentProgress);
}

class OpticalFlashLayer : public CCLayerColor {
public:
    static OpticalFlashLayer* create() {
        auto ret = new OpticalFlashLayer();
        if (ret->initWithColor(ccc4(255, 255, 255, 255), 28.f, 28.f)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void updateFlash(float) {
        this->setVisible(PlaybackController::get().opticalFlashActive());
    }
};

void levelIdentity(GJGameLevel* level, int& idOut, std::string& nameOut) {
    idOut = 0;
    nameOut = "level";
    if (!level) return;
    idOut = static_cast<int>(level->m_levelID);
    nameOut = std::string(level->m_levelName);
}
} // namespace

class $modify(PekoPauseLayer, PauseLayer) {
    struct Fields {
        bool sentPause = false;
    };

    void customSetup() {
        PauseLayer::customSetup();
        if (!m_fields->sentPause) {
            m_fields->sentPause = true;
            PlaybackController::get().onPause(true);
        }

        auto btnSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
        if (!btnSpr) {
            btnSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        }
        if (btnSpr) btnSpr->setScale(0.55f);
        auto btn = CCMenuItemSpriteExtra::create(
            btnSpr, this, menu_selector(PekoPauseLayer::onPekoActuator)
        );
        btn->setID("peko-actuator-btn"_spr);

        // if-init scopes cover else-if/else in C++17 — use distinct names.
        if (auto rightMenu = this->getChildByID("right-button-menu")) {
            rightMenu->addChild(btn);
            rightMenu->updateLayout();
        }
        else if (auto leftMenu = this->getChildByID("left-button-menu")) {
            leftMenu->addChild(btn);
            leftMenu->updateLayout();
        }
        else {
            auto fallbackMenu = CCMenu::create();
            fallbackMenu->setPosition({30.f, CCDirector::sharedDirector()->getWinSize().height - 40.f});
            fallbackMenu->addChild(btn);
            fallbackMenu->setID("peko-actuator-menu"_spr);
            this->addChild(fallbackMenu);
        }
    }

    void onPekoActuator(CCObject*) {
        if (auto panel = MacroPanel::create()) {
            panel->show();
        }
    }

    void onExit() {
        PlaybackController::get().onPause(false);
        PauseLayer::onExit();
    }
};

class SyncStatusHud : public CCNode {
public:
    CCLabelBMFont* label = nullptr;

    static SyncStatusHud* create() {
        auto ret = new SyncStatusHud();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool init() {
        if (!CCNode::init()) return false;
        label = CCLabelBMFont::create("UDP: …", "chatFont.fnt");
        if (!label) return false;
        label->setScale(0.45f);
        label->setAnchorPoint({1.f, 1.f});
        label->setPosition({0.f, 0.f});
        this->addChild(label);
        this->schedule(schedule_selector(SyncStatusHud::tick), 0.35f);
        return true;
    }

    void tick(float) {
        if (!label) return;
        auto& ctl = PlaybackController::get();
        label->setString(ctl.wirelessStatusLine().c_str());
        if (ctl.wirelessConnected()) {
            label->setColor({120, 220, 140});
        }
        else {
            label->setColor({200, 180, 100});
        }
    }
};

class $modify(PekoPlayLayer, PlayLayer) {
    struct Fields {
        OpticalFlashLayer* flash = nullptr;
        SyncStatusHud* syncHud = nullptr;
        bool entered = false;
    };

    // GD 2.2091 / Geode 6.1.0 bindings: init(level, dontCreateObjects) — two args.
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        if (Mod::get()->getSettingValue<bool>("optical-sync")) {
            auto flash = OpticalFlashLayer::create();
            if (flash) {
                flash->setID("peko-optical-flash"_spr);
                flash->setAnchorPoint({0.f, 1.f});
                auto win = CCDirector::sharedDirector()->getWinSize();
                flash->setPosition({4.f, win.height - 4.f});
                flash->setVisible(false);
                flash->schedule(schedule_selector(OpticalFlashLayer::updateFlash), 0.016f);
                this->addChild(flash, 999);
                m_fields->flash = flash;
            }
        }

        if (Mod::get()->getSettingValue<bool>("wireless-sync")) {
            auto hud = SyncStatusHud::create();
            if (hud) {
                hud->setID("peko-sync-status"_spr);
                auto win = CCDirector::sharedDirector()->getWinSize();
                hud->setPosition({win.width - 6.f, win.height - 6.f});
                this->addChild(hud, 998);
                m_fields->syncHud = hud;
            }
        }

        int id = 0;
        std::string name;
        levelIdentity(level, id, name);
        PlaybackController::get().onLevelEnter(id, name);
        m_fields->entered = true;
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        PlaybackController::get().onLevelReset();
    }

    void loadFromCheckpoint(CheckpointObject* checkpoint) {
        PlayLayer::loadFromCheckpoint(checkpoint);
        PlaybackController::get().onCheckpointLoad(readAttemptFrame(this));
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        PlaybackController::get().onPlayerDeath();
    }

    void onQuit() {
        PlaybackController::get().onLevelExit();
        PlayLayer::onQuit();
    }
};

class $modify(PekoGJBaseGameLayer, GJBaseGameLayer) {
    void update(float dt) {
        GJBaseGameLayer::update(dt);
        if (typeinfo_cast<PlayLayer*>(this)) {
            PlaybackController::get().onFrame(readAttemptFrame(this));
        }
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (button == 1) {
            PlaybackController::get().onPlayerJump(!isPlayer1, down);
        }
    }
};

$on_mod(Loaded) {
    auto dir = PlaybackController::get().macrosDir();
    log::info("Peko Actuator loaded. Macros folder: {}", dir);
}
