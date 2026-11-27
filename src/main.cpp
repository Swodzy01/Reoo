#include "UI.hpp"

#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

namespace {
	bool isPlayLayer(GJBaseGameLayer* l) {
		auto pl = PlayLayer::get();
		return pl && static_cast<GJBaseGameLayer*>(pl) == l;
	}

	// Corner logo button: dim, breathing hexagon that opens the Lumen panel.
	CCMenuItemSpriteExtra* makeLogoButton(CCNode* parent, CCObject* target, SEL_MenuHandler sel, CCPoint pos) {
		auto menu = CCMenu::create();
		menu->setPosition({0, 0});
		auto logo = lumen::LogoNode::create(40.f);
		auto btn = CCMenuItemSpriteExtra::create(logo, nullptr, target, sel);
		btn->setPosition(pos);
		btn->setScale(0.f);
		btn->runAction(CCSequence::create(
			CCDelayTime::create(0.25f),
			CCEaseBackOut::create(CCScaleTo::create(0.5f, 1.f)), nullptr));
		menu->addChild(btn);
		parent->addChild(menu, 20);
		return btn;
	}
}

// ───────────────────────── gameplay: record / replay / frame analyzer ─────────────────────────

class $modify(LumenBase, GJBaseGameLayer) {
	void handleButton(bool down, int button, bool isPlayer1) {
		auto& s = lumen::S();
		if (isPlayLayer(this)) {
			// while a replay runs, only our own injected inputs are allowed
			if (s.playing && !s.injecting) return;

			auto pl = PlayLayer::get();
			if (s.mode == lumen::Mode::Record && !s.playing && !pl->m_isPracticeMode) {
				s.current.inputs.push_back({s.tick, button, down, isPlayer1});
			}
		}
		GJBaseGameLayer::handleButton(down, button, isPlayer1);
	}

	void processCommands(float dt, bool isHalfTick, bool isLastTick) {
		auto& s = lumen::S();
		bool play = isPlayLayer(this);

		if (play && s.playing && s.selected) {
			auto& in = s.selected->inputs;
			s.injecting = true;
			while (s.cursor < in.size() && in[s.cursor].tick <= s.tick) {
				auto& e = in[s.cursor++];
				GJBaseGameLayer::handleButton(e.down, e.button, e.p1);
			}
			s.injecting = false;
		}

		GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);

		if (play) s.tick++;
	}

	void update(float dt) {
		GJBaseGameLayer::update(dt);
		if (isPlayLayer(this)) lumen::S().an.push(dt); // every rendered frame
	}
};

class $modify(LumenPlay, PlayLayer) {
	struct Fields {
		CCLabelBMFont* hud = nullptr;
		int cnt = 0;
	};

	bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
		if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

		auto& s = lumen::S();
		s.inLevel = true;
		s.levelID = level->m_levelID.value();
		s.levelName = level->m_levelName.c_str();
		s.an.reset();
		lumen::onReset();

		if (s.playing) {
			Notification::create("Lumen: replaying selected macro", NotificationIcon::Success)->show();
		}

		auto win = CCDirector::get()->getWinSize();
		auto hud = CCLabelBMFont::create("", "chatFont.fnt");
		hud->setScale(0.5f);
		hud->setOpacity(120);
		hud->setColor(lumen::ACCENT);
		hud->setAnchorPoint({1, 0});
		hud->setPosition({win.width - 8, 6});
		hud->setVisible(Mod::get()->getSettingValue<bool>("show-hud"));
		this->addChild(hud, 900);
		m_fields->hud = hud;
		return true;
	}

	void resetLevel() {
		PlayLayer::resetLevel();
		lumen::onReset();
	}

	void postUpdate(float dt) {
		PlayLayer::postUpdate(dt);
		auto hud = m_fields->hud;
		if (!hud || !hud->isVisible()) return;
		if (++m_fields->cnt % 4) return;
		auto& s = lumen::S();
		const char* tag = s.playing ? "REPLAY  " : (s.mode == lumen::Mode::Record && !m_isPracticeMode ? "REC  " : "");
		hud->setString(fmt::format("{}F {}   T {}   {:.0f} fps", tag, s.an.frames, s.tick, s.an.avgFps(10)).c_str());
	}

	void levelComplete() {
		auto& s = lumen::S();
		if (s.mode == lumen::Mode::Record && !s.playing && !m_isPracticeMode && !s.current.inputs.empty()) {
			lumen::Macro m = s.current;
			m.levelID = s.levelID;
			m.levelName = s.levelName;
			if (lumen::saveMacro(m)) {
				Notification::create("Lumen: macro saved", NotificationIcon::Success)->show();
			}
		}
		PlayLayer::levelComplete();
	}

	void onQuit() {
		auto& s = lumen::S();
		s.inLevel = false;
		s.playing = false;
		s.current.inputs.clear();
		PlayLayer::onQuit();
	}
};

// ───────────────────────── UI entry points ─────────────────────────

class $modify(LumenPause, PauseLayer) {
	void customSetup() {
		PauseLayer::customSetup();

		if (Mod::get()->getSettingValue<bool>("pause-glow")) {
			auto g = lumen::MouseGlow::create(130.f, lumen::ACCENT, 0.22f);
			this->addChild(g, 5);
		}
		makeLogoButton(this, this, menu_selector(LumenPause::onLumen), {34, 34});
	}

	void onLumen(CCObject*) {
		lumen::LumenPanel::open();
	}
};

class $modify(LumenMenu, MenuLayer) {
	bool init() {
		if (!MenuLayer::init()) return false;
		auto win = CCDirector::get()->getWinSize();
		makeLogoButton(this, this, menu_selector(LumenMenu::onLumen), {win.width - 30, win.height - 30});
		return true;
	}

	void onLumen(CCObject*) {
		lumen::LumenPanel::open();
	}
};
