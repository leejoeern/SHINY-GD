#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <random>

using namespace geode::prelude;

constexpr int CHANCE = 100; // 1 in 100. Set to 1 to test.

static bool roll() {
    static std::mt19937 rng{std::random_device{}()};
    return std::uniform_int_distribution<int>(1, CHANCE)(rng) == 1;
}

class $modify(ShinyPlayLayer, PlayLayer) {
    struct Fields {
        Ref<CCNode> effects;
        FMOD::DSP* pitch = nullptr;

        void clear() {
            if (effects) effects->removeFromParent();
            effects = nullptr;
            if (pitch) {
                FMODAudioEngine::sharedEngine()->m_backgroundMusicChannel->removeDSP(pitch);
                pitch->release();
                pitch = nullptr;
            }
        }
        ~Fields() { clear(); }
    };

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->clear();

        bool shiny = roll();
        bool sparkling = roll();
        if (!shiny && !sparkling) return;

        auto size = CCDirector::get()->getWinSize();
        auto root = CCNode::create();
        this->addChild(root, 9);
        m_fields->effects = root;

        auto glow = [&](ccColor4B color) {
            auto layer = CCLayerColor::create(color);
            layer->setBlendFunc({GL_SRC_ALPHA, GL_ONE}); // additive = brighter
            root->addChild(layer);
        };

        auto twinkle = [&](ccColor3B color, int count) {
            for (int i = 0; i < count; i++) {
                auto star = CCSprite::createWithSpriteFrameName("GJ_bigStar_001.png");
                star->setPosition({
                    static_cast<float>(CCRANDOM_0_1() * size.width),
                    static_cast<float>(CCRANDOM_0_1() * size.height)
                });
                star->setScale(0.1f + CCRANDOM_0_1() * 0.2f);
                star->setColor(color);
                star->setOpacity(0);
                star->setBlendFunc({GL_SRC_ALPHA, GL_ONE});
                float t = 0.4f + CCRANDOM_0_1() * 0.8f;
                star->runAction(CCRepeatForever::create(CCSequence::create(
                    CCFadeTo::create(t, 160), CCFadeTo::create(t, 0), nullptr
                )));
                root->addChild(star);
            }
        };

        if (shiny) {
            glow({255, 200, 60, 30});
            twinkle({255, 230, 120}, 25);
        }
        if (sparkling) {
            glow({255, 255, 255, 30});
            twinkle({170, 230, 255}, 25);
        }

        // Raises pitch without changing speed, so the level stays in sync
        auto engine = FMODAudioEngine::sharedEngine();
        if (engine->m_system->createDSPByType(FMOD_DSP_TYPE_PITCHSHIFT, &m_fields->pitch) == FMOD_OK) {
            float amount = (shiny && sparkling) ? 1.2f : 1.1f;
            m_fields->pitch->setParameterFloat(FMOD_DSP_PITCHSHIFT_PITCH, amount);
            engine->m_backgroundMusicChannel->addDSP(0, m_fields->pitch);
        }

        auto text = shiny && sparkling ? "SHINY + SPARKLING!" : shiny ? "SHINY!" : "SPARKLING!";
        Notification::create(text, NotificationIcon::Success)->show();
    }
};
