#include "MacroPanel.hpp"

#include "../macro/MacroLoader.hpp"
#include "../macro/PamFormat.hpp"
#include "../playback/PlaybackController.hpp"

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/FLAlertLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/file.hpp>

#include <asp/fs.hpp>

using namespace geode::prelude;
using namespace peko;

bool MacroPanel::init() {
    if (!Popup::init(380.f, 300.f)) {
        return false;
    }

    this->setTitle("Peko Actuator");

    auto winSize = m_mainLayer->getContentSize();

    m_detail = CCLabelBMFont::create("…", "chatFont.fnt");
    m_detail->setScale(0.5f);
    m_detail->setAnchorPoint({0.5f, 1.f});
    m_detail->setPosition(winSize.width / 2.f, winSize.height - 42.f);
    m_detail->setAlignment(kCCTextAlignmentCenter);
    m_detail->setID("status-detail"_spr);
    m_mainLayer->addChild(m_detail);

    auto btnMenu = CCMenu::create();
    btnMenu->setContentSize({winSize.width - 30.f, 36.f});
    btnMenu->setPosition(winSize.width / 2.f, 48.f);
    btnMenu->setLayout(
        RowLayout::create()
            ->setGap(5.f)
            ->setAxisAlignment(AxisAlignment::Center)
            ->setCrossAxisAlignment(AxisAlignment::Center)
    );
    m_mainLayer->addChild(btnMenu);

    auto addBtn = [&](char const* text, SEL_MenuHandler sel) {
        auto spr = ButtonSprite::create(text, "bigFont.fnt", "GJ_button_01.png", .55f);
        spr->setScale(.65f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, sel);
        btnMenu->addChild(btn);
    };

    addBtn("Refresh", menu_selector(MacroPanel::onRefresh));
    addBtn("Play", menu_selector(MacroPanel::onTogglePlay));
    addBtn("Serial", menu_selector(MacroPanel::onConnect));
    addBtn("UDP", menu_selector(MacroPanel::onDiscover));
    addBtn("Test", menu_selector(MacroPanel::onTest));
    addBtn("Calib", menu_selector(MacroPanel::onCalibrate));
    addBtn("PAM", menu_selector(MacroPanel::onExportPam));
    addBtn("Upload", menu_selector(MacroPanel::onUploadPam));
    addBtn("Folder", menu_selector(MacroPanel::onOpenFolder));
    btnMenu->updateLayout();

    m_list = ScrollLayer::create({winSize.width - 36.f, winSize.height - 130.f});
    m_list->setPosition(18.f, 78.f);
    m_list->setID("macro-list"_spr);
    m_mainLayer->addChild(m_list);

    this->refreshList();
    this->refreshStatus();
    this->schedule(schedule_selector(MacroPanel::onStatusTick), 0.4f);
    return true;
}

void MacroPanel::onStatusTick(float) {
    this->refreshStatus();
}

void MacroPanel::refreshStatus() {
    auto& ctl = PlaybackController::get();
    ctl.pollWireless();
    std::string play = ctl.enabled() ? "PLAY ON" : "PLAY OFF";
    std::string ser = ctl.serialConnected() ? "SERIAL OK" : "SERIAL OFF";
    auto text = fmt::format(
        "{} | {} | {}\n{}\n{}",
        play, ser, ctl.channelMap().describe(),
        ctl.wirelessStatusLine(),
        ctl.statusText()
    );
    if (ctl.accuracyLogEnabled() && ctl.lastAccuracy().total > 0) {
        text += "\n" + ctl.lastAccuracy().summary();
    }
    if (!ctl.lastError().empty()) {
        text += "\nERR: " + ctl.lastError();
    }
    if (m_detail) {
        m_detail->setString(text.c_str());
    }
}

void MacroPanel::refreshList() {
    auto& ctl = PlaybackController::get();
    auto files = MacroLoader::listMacros(ctl.macrosDir());

    m_list->m_contentLayer->removeAllChildren();

    auto menu = CCMenu::create();
    menu->setContentWidth(m_list->getContentSize().width);
    menu->setLayout(
        ColumnLayout::create()
            ->setAxisReverse(true)
            ->setAutoGrowAxis(m_list->getContentSize().height)
            ->setGap(4.f)
            ->setAxisAlignment(AxisAlignment::End)
            ->setCrossAxisAlignment(AxisAlignment::Start)
            ->setCrossAxisLineAlignment(AxisAlignment::Start)
    );

    if (files.empty()) {
        auto empty = CCLabelBMFont::create(
            "No macros yet. Use Folder, then drop\n.xd / .gdr / .gdr.json / .gdr2 files in.",
            "chatFont.fnt"
        );
        empty->setScale(0.55f);
        empty->setAnchorPoint({0.f, 1.f});
        auto wrap = CCNode::create();
        wrap->setContentSize({m_list->getContentSize().width, 50.f});
        empty->setPosition({6.f, 46.f});
        wrap->addChild(empty);
        menu->addChild(wrap);
    }

    for (auto const& path : files) {
        auto row = CCNode::create();
        row->setContentSize({m_list->getContentSize().width - 6.f, 26.f});

        auto fileLabel = std::string(path.filename().value_or(path.string()));
        auto label = CCLabelBMFont::create(fileLabel.c_str(), "bigFont.fnt");
        label->setScale(0.32f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({4.f, 13.f});
        if (label->getScaledContentWidth() > row->getContentSize().width - 70.f) {
            label->setScale(0.28f);
        }
        row->addChild(label);

        auto spr = ButtonSprite::create("Load", "bigFont.fnt", "GJ_button_02.png", .45f);
        spr->setScale(0.6f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MacroPanel::onPickMacro));
        btn->setID(path.string());
        btn->setPosition({row->getContentSize().width - 36.f, 13.f});

        auto rowMenu = CCMenu::create();
        rowMenu->setPosition({0.f, 0.f});
        rowMenu->setContentSize(row->getContentSize());
        rowMenu->addChild(btn);
        row->addChild(rowMenu);
        menu->addChild(row);
    }

    menu->updateLayout();
    m_list->m_contentLayer->setContentSize(menu->getContentSize());
    m_list->m_contentLayer->addChild(menu);
    menu->setPosition({0.f, 0.f});
    m_list->scrollToTop();
}

void MacroPanel::onRefresh(CCObject*) {
    this->refreshList();
    this->refreshStatus();
}

void MacroPanel::onTogglePlay(CCObject*) {
    auto& ctl = PlaybackController::get();
    ctl.setEnabled(!ctl.enabled());
    this->refreshStatus();
}

void MacroPanel::onConnect(CCObject*) {
    auto& ctl = PlaybackController::get();
    if (ctl.serialConnected()) {
        ctl.disconnectSerial();
    }
    else {
        ctl.connectSerial();
    }
    this->refreshStatus();
}

void MacroPanel::onDiscover(CCObject*) {
    auto& ctl = PlaybackController::get();
    bool ok = ctl.discoverWireless();
    FLAlertLayer::create(
        "UDP sync",
        ok
            ? fmt::format("Found device:\n{}", ctl.wirelessStatusLine())
            : "No ESP32 answered. Same Wi-Fi? Host = pekopresser.local or broadcast.",
        "OK"
    )->show();
    this->refreshStatus();
}

void MacroPanel::onTest(CCObject*) {
    PlaybackController::get().sendTestPress();
    this->refreshStatus();
}

void MacroPanel::onCalibrate(CCObject*) {
    PlaybackController::get().startCalibration();
    FLAlertLayer::create(
        "Calibration",
        "Test press on the selected calib channel. When that key registers in-game, the delay is saved as that channel's latency.",
        "OK"
    )->show();
    this->refreshStatus();
}

void MacroPanel::onOpenFolder(CCObject*) {
    file::openFolder(PlaybackController::get().macrosDir());
}

void MacroPanel::onPickMacro(CCObject* sender) {
    auto btn = static_cast<CCMenuItemSpriteExtra*>(sender);
    PlaybackController::get().loadMacro(asp::fs::Path(std::string(btn->getID())));
    this->refreshStatus();
}

void MacroPanel::onExportPam(CCObject*) {
    auto& ctl = PlaybackController::get();
    auto macro = ctl.macro();
    if (!macro) {
        FLAlertLayer::create("PAM", "Load a macro first.", "OK")->show();
        return;
    }
    auto stem = std::string(asp::fs::Path(macro->sourcePath).stem().value_or("macro")) + ".pam";
    auto out = ctl.macrosDir() / stem;
    if (!PamFormat::writeFile(*macro, out)) {
        FLAlertLayer::create("PAM", "Failed to write .pam file.", "OK")->show();
        return;
    }
    FLAlertLayer::create(
        "PAM",
        fmt::format("Wrote compact SD macro:\n{}", std::string(out.filename().value_or(out.string()))),
        "OK"
    )->show();
    this->refreshList();
    this->refreshStatus();
}

void MacroPanel::onUploadPam(CCObject*) {
    auto& ctl = PlaybackController::get();
    auto macro = ctl.macro();
    if (!macro) {
        FLAlertLayer::create("Upload", "Load a macro first, then PAM/Upload.", "OK")->show();
        return;
    }
    auto stem = std::string(asp::fs::Path(macro->sourcePath).stem().value_or("macro")) + ".pam";
    auto pam = ctl.macrosDir() / stem;
    if (!pam.exists()) {
        if (!PamFormat::writeFile(*macro, pam)) {
            FLAlertLayer::create("Upload", "Could not build .pam locally.", "OK")->show();
            return;
        }
    }
    if (!ctl.uploadPamToDevice(pam)) {
        FLAlertLayer::create(
            "Upload",
            "Upload failed. Check COM port + SD card, then Serial connect.",
            "OK"
        )->show();
    }
    else {
        FLAlertLayer::create("Upload", "Macro saved to Arduino SD /macros/.", "OK")->show();
    }
    this->refreshStatus();
}

MacroPanel* MacroPanel::create() {
    auto ret = new MacroPanel();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}
