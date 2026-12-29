#include <cvolton.level-id-api/EditorIDs.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include "layers/LevelIndicatorsList.hpp"
#include "nodes/IndicatorNode.hpp"
#include "GoIndicatorPlayLayer.hpp"

IndicatorNode* GoIndicatorPlayLayer::addIndicator(IndicatorData const &data, float width) const {
    auto indicator = IndicatorNode::create(data, width);
    indicator->setID(fmt::format("indicator-{:.2f}"_spr, width));

    double percentage = data.percentage;
    if (data.isBestMode()) {
        percentage = m_level->m_normalPercent.value();
    }

    auto progress = static_cast<float>(m_progressBar->getContentSize().width * percentage / 100.0);
    m_progressBar->addChildAtPosition(indicator, geode::Anchor::Left, { progress, 0 });
    return indicator;
}

std::string GoIndicatorPlayLayer::getLevelId() const {
    if (m_level->m_levelType == GJLevelType::Editor) {
        return fmt::format("editor-{}", EditorIDs::getID(m_level));
    }
    return fmt::format("level-{}", m_level->m_levelID.value());
}

void GoIndicatorPlayLayer::recreateIndicators() {
    auto fields = m_fields.self();

    for (auto indicator : fields->m_indicators)
        indicator->removeFromParentAndCleanup(true);
    fields->m_indicators.clear();

    auto mod = geode::Mod::get();
    if (!mod->getSettingValue<bool>("show-indicators")) return;
    if (m_isPracticeMode && mod->getSettingValue<bool>("hide-in-practice")) return;
    if (!IndicatorData::hasIndicators(getLevelId())) return;

    auto indicators = IndicatorData::getIndicators(getLevelId());
    auto universalWidth = geode::Mod::get()->getSavedValue<double>(fmt::format("max-width-{}", getLevelId()), 20.0);
    int index = 0;
    for (auto const& indicator : indicators) {
        if (!indicator.enabled) continue;
        auto individualKey = fmt::format("indicator-width-{}-{}", getLevelId(), index);
        double width = geode::Mod::get()->getSavedValue<double>(individualKey, universalWidth);
        fields->m_indicators.push_back(this->addIndicator(indicator, width));
        index++;
    }

    int best = m_level->m_normalPercent.value();
    if (mod->getSettingValue<bool>("auto-best") && best > 0 && best < 100) {
        IndicatorData data {
            .percentage = static_cast<double>(best),
            .label = "Best",
            .font = "bigFont.fnt",
            .color = { 255, 220, 0, 255 },
        };
        fields->m_indicators.push_back(this->addIndicator(data, universalWidth));
    }
}

void GoIndicatorPlayLayer::togglePracticeMode(bool practiceMode) {
    PlayLayer::togglePracticeMode(practiceMode);
    if (m_level->isPlatformer()) return;
    this->recreateIndicators();
}

void GoIndicatorPlayLayer::setupHasCompleted() {
    PlayLayer::setupHasCompleted();
    if (m_level->isPlatformer()) return;
    this->recreateIndicators();
}

void GoIndicatorPlayLayer::resetLevel() {
    PlayLayer::resetLevel();
    if (m_level->isPlatformer()) return;
    this->recreateIndicators();
}

struct GoIndicatorPauseLayer final : geode::Modify<GoIndicatorPauseLayer, PauseLayer> {
    void onAddIndicator(CCObject*) {
        auto pl = static_cast<GoIndicatorPlayLayer*>(PlayLayer::get());
        if (!pl) return;
        LevelIndicatorsList::create(pl->getLevelId())->show();
    }

    void customSetup() override {
        PauseLayer::customSetup();
        auto pl = PlayLayer::get();
        if (!pl || pl->m_level->isPlatformer()) return;

        auto menu = this->getChildByIDRecursive("right-button-menu");
        if (!menu) return;
        auto btnSprite = geode::CircleButtonSprite::createWithSprite("button-icon.png"_spr, 1.f,
            geode::CircleBaseColor::Green, geode::CircleBaseSize::Tiny
        );
        btnSprite->setScale(1.2f); // there is no CircleBaseSize for pause buttons :broken_heart:
        auto btn = CCMenuItemSpriteExtra::create(btnSprite, this, menu_selector(GoIndicatorPauseLayer::onAddIndicator));
        btn->setID("indicators-list"_spr);
        menu->addChild(btn);
        menu->updateLayout();
    }
};
