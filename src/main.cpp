#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <random>
using namespace geode::prelude;

enum Effect { Speed175, Speed25, Slow05, Slow025, Fps15, Fps10, Saturated, Chipmunk, Demon, GravInv, GravCrazy, AutoJump, Giant, Mini, Invisible, UpsideDown, Vertical, Mirror, Black, Flashbang, TikTok, Quake, Kicked, InstantDeath, COUNT };

struct $modify(CrazyPlayLayer, PlayLayer) {
    struct Fields {
        float timer = 0.f;
        float effectTimer = 0.f;
        bool active = false;
        Effect current = Speed175;
        CCLabelBMFont* label = nullptr;
        CCLayerColor* overlay = nullptr;
        float spam = 0.f;
        float gravFlip = 0.f;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();
        m_fields->label = CCLabelBMFont::create("", "bigFont.fnt");
        m_fields->label->setPosition({win.width/2, win.height - 50});
        m_fields->label->setScale(0.9f);
        m_fields->label->setZOrder(999);
        this->addChild(m_fields->label);
        m_fields->overlay = CCLayerColor::create({0,0,0,0});
        m_fields->overlay->setZOrder(998);
        this->addChild(m_fields->overlay);
        this->scheduleUpdate();
        return true;
    }

    void showText(const char* txt) {
        m_fields->label->setString(txt);
        m_fields->label->stopAllActions();
        m_fields->label->setOpacity(255);
        m_fields->label->runAction(CCSequence::create(CCDelayTime::create(2.f), CCFadeOut::create(0.5f), nullptr));
    }

    void resetEffect() {
        auto dir = CCDirector::sharedDirector();
        dir->getScheduler()->setTimeScale(1.f);
        dir->setAnimationInterval(1.0/60.0);
        if (m_player1) { m_player1->setScale(1.f); m_player1->setOpacity(255); }
        if (m_player2) { m_player2->setScale(1.f); m_player2->setOpacity(255); }
        this->setRotation(0); this->setScaleX(1); this->setScaleY(1); this->setPosition({0,0});
        if (m_fields->overlay) m_fields->overlay->setOpacity(0);
        m_fields->active = false;
    }

    void applyEffect(Effect e) {
        m_fields->current = e;
        m_fields->active = true;
        m_fields->effectTimer = 5.f;
        auto dir = CCDirector::sharedDirector();
        switch(e) {
            case Speed175: showText("VELOCIDAD 1.75"); dir->getScheduler()->setTimeScale(1.75f); break;
            case Speed25: showText("VELOCIDAD EXTREMA 2.5"); dir->getScheduler()->setTimeScale(2.5f); break;
            case Slow05: showText("CAMARA LENTA 0.5"); dir->getScheduler()->setTimeScale(0.5f); break;
            case Slow025: showText("CAMARA SUPER LENTA 0.25"); dir->getScheduler()->setTimeScale(0.25f); break;
            case Fps15: showText("15 FPS"); dir->setAnimationInterval(1.0/15.0); break;
            case Fps10: showText("10 FPS"); dir->setAnimationInterval(1.0/10.0); break;
            case Saturated: showText("AUDIO SATURADO"); FMODAudioEngine::sharedEngine()->setMusicVolume(1.f); break;
            case Chipmunk: showText("MUSICA ARDILLA"); dir->getScheduler()->setTimeScale(1.5f); break;
            case Demon: showText("MUSICA DEMONIACA"); dir->getScheduler()->setTimeScale(0.6f); break;
            case GravInv: showText("GRAVEDAD INVERTIDA"); if(m_player1) m_player1->flipGravity(true, true); break;
            case GravCrazy: showText("GRAVEDAD LOCA"); break;
            case AutoJump: showText("SALTO AUTOMATICO"); break;
            case Giant: showText("ICONOS GIGANTES"); if(m_player1) m_player1->setScale(2.5f); if(m_player2) m_player2->setScale(2.5f); break;
            case Mini: showText("ICONOS MINIS"); if(m_player1) m_player1->setScale(0.4f); if(m_player2) m_player2->setScale(0.4f); break;
            case Invisible: showText("ICONOS INVISIBLES"); if(m_player1) m_player1->setOpacity(0); if(m_player2) m_player2->setOpacity(0); break;
            case UpsideDown: showText("PANTALLA AL REVES"); this->setRotation(180); break;
            case Vertical: showText("MODO VERTICAL"); this->setRotation(90); break;
            case Mirror: showText("MODO ESPEJO"); this->setScaleX(-1); break;
            case Black: showText("PANTALLA NEGRA"); m_fields->overlay->setColor({0,0,0}); m_fields->overlay->setOpacity(255); break;
            case Flashbang: showText("FLASHBANG"); m_fields->overlay->setColor({255,255,255}); m_fields->overlay->setOpacity(255); m_fields->overlay->runAction(CCFadeOut::create(4.f)); break;
            case TikTok: showText("MODO TIKTOK 9:16"); this->setScaleX(0.45f); break;
            case Quake: showText("TERREMOTO"); break;
            case Kicked: showText("KICKED"); this->runAction(CCSequence::create(CCDelayTime::create(0.5f), CCCallFunc::create(this, callfunc_selector(CrazyPlayLayer::leave)), nullptr)); break;
            case InstantDeath: showText("MUERTE INSTANTANEA"); if(m_player1) this->destroyPlayer(m_player1, nullptr); break;
            default: break;
        }
    }
    void leave() { PlayLayer::onQuit(); }

    void update(float dt) {
        PlayLayer::update(dt);
        if (!Mod::get()->getSettingValue<bool>("enabled") || m_isPaused) return;
        float interval = (float)Mod::get()->getSettingValue<double>("interval");
        if (!m_fields->active) {
            m_fields->timer += dt;
            if (m_fields->timer >= interval) {
                m_fields->timer = 0;
                static std::mt19937 rng{std::random_device{}()};
                applyEffect((Effect)std::uniform_int_distribution<int>(0, COUNT-1)(rng));
            }
            return;
        }
        m_fields->effectTimer -= dt;
        if (m_fields->current == AutoJump) {
            m_fields->spam += dt;
            if (m_fields->spam > 0.15f) { m_fields->spam = 0; this->handleButton(true, 1, true); this->handleButton(false, 1, true); }
        }
        if (m_fields->current == GravCrazy) {
            m_fields->gravFlip += dt;
            if (m_fields->gravFlip > 0.7f && m_player1) { m_fields->gravFlip = 0; m_player1->flipGravity(!m_player1->m_isUpsideDown, true); }
        }
        if (m_fields->current == Quake) {
            this->setPosition({(float)(rand()%21-10), (float)(rand()%21-10)});
        }
        if (m_fields->effectTimer <= 0) resetEffect();
    }
    void onQuit() { resetEffect(); PlayLayer::onQuit(); }
};
