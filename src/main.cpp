#include <Geode/Geode.hpp>
#include <Geode/modify/MenuGameLayer.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/HardStreak.hpp>
#include <Geode/binding/ItemInfoPopup.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/utils/random.hpp>
#include <set>
#include <unordered_map>
#include <vector>

#define MORE_ICONS_EVENTS
#include <hiimjustin000.more_icons/MoreIcons.hpp>

using namespace geode::prelude;

namespace {
    void collectText(CCNode* node, std::string& out) {
        if (auto label = typeinfo_cast<CCLabelBMFont*>(node)) {
            out += label->getString();
            out += ' ';
        }
        for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
            collectText(child, out);
        }
    }

    std::map<IconType, std::set<int>> const kUnobtainable = {
        { IconType::Cube,   { 187, 210, 260, 303, 312, 343, 390, 436, 440, 445 } },
        { IconType::Ship,   { 84, 96, 102, 115, 118, 142, 155, 158 } },
        { IconType::Ball,   { 63, 73, 99, 114 } },
        { IconType::Ufo,    { 41, 68, 96, 116, 120, 147 } },
        { IconType::Wave,   { 44, 49, 55, 67, 83, 94 } },
        { IconType::Spider, { 30, 40 } },
    };

    bool isObtainable(int id, IconType type) {
        if (auto it = kUnobtainable.find(type); it != kUnobtainable.end() && it->second.contains(id)) {
            return false;
        }

        static std::map<std::pair<int, IconType>, bool> s_cache;
        auto key = std::make_pair(id, type);
        if (auto it = s_cache.find(key); it != s_cache.end()) return it->second;

        auto popup = ItemInfoPopup::create(id, GameManager::get()->iconTypeToUnlockType(type));
        if (!popup) return true;

        std::string text;
        collectText(popup, text);
        return s_cache[key] = text.find("2.21") == std::string::npos;
    }

    int pickIcon(IconType type) {
        auto mod = Mod::get();
        auto gm = GameManager::get();

        if (mod->getSettingValue<bool>("equipped-only")) {
            return gm->activeIconForType(type);
        }

        auto const status = mod->getSettingValue<std::string>("unlock-status");
        bool const obtainableOnly = mod->getSettingValue<bool>("obtainable-only");

        std::vector<int> ids;
        for (int id = 1; id <= gm->countForType(type); ++id) {
            if (status != "Any" && gm->isIconUnlocked(id, type) != (status == "Unlocked")) continue;
            ids.push_back(id);
        }

        while (!ids.empty()) {
            auto const i = utils::random::generate<size_t>(0, ids.size());
            if (!obtainableOnly || isObtainable(ids[i], type)) return ids[i];
            ids.erase(ids.begin() + i);
        }
        return 0;
    }

    bool applyFilter(PlayerObject* p) {
        auto mod = Mod::get();
        bool const equipped = mod->getSettingValue<bool>("equipped-only");

        if (!equipped
            && !mod->getSettingValue<bool>("obtainable-only")
            && mod->getSettingValue<std::string>("unlock-status") == "Any") return true;

        IconType type = IconType::Cube;
        if (p->m_isShip) type = IconType::Ship;
        else if (p->m_isBall) type = IconType::Ball;
        else if (p->m_isBird) type = IconType::Ufo;
        else if (p->m_isDart) type = IconType::Wave;
        else if (p->m_isRobot) type = IconType::Robot;
        else if (p->m_isSpider) type = IconType::Spider;
        else if (p->m_isSwing) type = IconType::Swing;

        bool const hasRider = type == IconType::Ship || type == IconType::Ufo;

        int const id = pickIcon(type);
        int const rider = hasRider ? pickIcon(IconType::Cube) : 0;
        if (!id || (hasRider && !rider)) return false;

        auto const color1 = p->m_playerColor1;
        auto const color2 = p->m_playerColor2;

        if (hasRider) p->updatePlayerFrame(rider);
        switch (type) {
            case IconType::Ship: p->updatePlayerShipFrame(id); break;
            case IconType::Ball: p->updatePlayerRollFrame(id); break;
            case IconType::Ufo: p->updatePlayerBirdFrame(id); break;
            case IconType::Wave: p->updatePlayerDartFrame(id); break;
            case IconType::Robot: p->updatePlayerRobotFrame(id); break;
            case IconType::Spider: p->updatePlayerSpiderFrame(id); break;
            case IconType::Swing: p->updatePlayerSwingFrame(id); break;
            default: p->updatePlayerFrame(id); break;
        }

        if (equipped) {
            if (Loader::get()->isModLoaded("hiimjustin000.more_icons")) {
                if (hasRider) {
                    if (auto custom = more_icons::activeIcon(IconType::Cube)) {
                        more_icons::updatePlayerObject(p, custom);
                    }
                }
                if (auto custom = more_icons::activeIcon(type)) {
                    more_icons::updatePlayerObject(p, custom);
                }
            }

            auto gm = GameManager::get();
            p->setColor(gm->colorForIdx(gm->getPlayerColor()));
            p->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
            p->m_hasGlow = gm->getPlayerGlow();
            p->enableCustomGlowColor(gm->colorForIdx(gm->getPlayerGlowColor()));
        } else {
            p->setColor(color1);
            p->setSecondColor(color2);
        }
        p->updatePlayerGlow();
        p->updateGlowColor();
        return true;
    }

    void setIconVisible(PlayerObject* p, bool visible) {
        CCNode* const nodes[] = {
            p, p->m_regularTrail, p->m_shipStreak, p->m_waveTrail,
            p->m_playerGroundParticles, p->m_trailingParticles, p->m_shipClickParticles,
            p->m_vehicleGroundParticles, p->m_ufoClickParticles, p->m_robotBurstParticles,
            p->m_dashParticles, p->m_swingBurstParticles1, p->m_swingBurstParticles2,
            p->m_landParticles0, p->m_landParticles1,
        };
        for (auto node : nodes) {
            if (node) node->setVisible(visible);
        }
    }
}


static void collectPlayers(CCNode* node, PlayerObject* skip, std::vector<PlayerObject*>& out) {
    if (!node || !node->getChildrenCount()) return;
    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
        if (auto p = typeinfo_cast<PlayerObject*>(child)) {
            if (p != skip) out.push_back(p);
        } else {
            collectPlayers(child, skip, out);
        }
    }
}


class $modify(FixedStepMenuGameLayer, MenuGameLayer) {
    struct Fields {
        double m_accumulator = 0.0;
        float m_scanTimer = 0.f;
        std::unordered_map<PlayerObject*, float> m_lastX;
    };


    void filterExtraIcons() {
        std::vector<PlayerObject*> players;
        collectPlayers(this, m_playerObject, players);

        std::unordered_map<PlayerObject*, float> next;
        next.reserve(players.size());
        for (auto p : players) {
            float const x = p->getPositionX();
            auto it = m_fields->m_lastX.find(p);
            bool const fresh = it == m_fields->m_lastX.end() || x < it->second - 100.f;
            if (fresh) applyFilter(p);
            next[p] = x;
        }
        m_fields->m_lastX = std::move(next);
    }

    static void onModify(auto& self) {
        if (!self.setHookPriorityPost("MenuGameLayer::resetPlayer", Priority::VeryLate)) {
            log::warn("Failed to set resetPlayer hook priority");
        }
    }

    void resetPlayer() {
        MenuGameLayer::resetPlayer();

        auto mod = Mod::get();
        if (!m_playerObject || !mod->getSettingValue<bool>("enabled")) return;

        if (mod->getSettingValue<bool>("disable")) {
            setIconVisible(m_playerObject, false);
            return;
        }


        bool found = applyFilter(m_playerObject);
        for (int i = 0; !found && i < 40; ++i) {
            MenuGameLayer::resetPlayer();
            found = applyFilter(m_playerObject);
        }
        setIconVisible(m_playerObject, found);
    }

    void destroyPlayer() {
        if (m_playerObject && !m_playerObject->isVisible()) return;
        MenuGameLayer::destroyPlayer();
    }

    void update(float dt) {
        updateInner(dt);

        auto mod = Mod::get();
        if (!mod->getSettingValue<bool>("enabled") || mod->getSettingValue<bool>("disable")) return;

        m_fields->m_scanTimer += dt;
        if (m_fields->m_scanTimer >= 0.05f) {
            m_fields->m_scanTimer = 0.f;
            filterExtraIcons();
        }
    }

    void updateInner(float dt) {
        auto mod = Mod::get();

        bool const enabled = mod->getSettingValue<bool>("enabled");

        if (enabled && m_playerObject && !m_playerObject->isVisible()) {
            setIconVisible(m_playerObject, false);
        }

        if (!enabled || !mod->getSettingValue<bool>("fix-physics")) {
            MenuGameLayer::update(dt);
            return;
        }

        double const step = 1.0 / 240.0;

        constexpr int kMaxStepsPerFrame = 32; 

        m_fields->m_accumulator += dt;

        int steps = 0;
        while (m_fields->m_accumulator >= step && steps < kMaxStepsPerFrame) {
            MenuGameLayer::update(static_cast<float>(step));
            m_fields->m_accumulator -= step;
            ++steps;
        }

        if (steps == kMaxStepsPerFrame) {
            m_fields->m_accumulator = 0.0;
        }
    }
};
