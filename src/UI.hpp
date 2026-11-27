#pragma once
#include "Lumen.hpp"
#include <cmath>
#include <cstdlib>

namespace lumen {

constexpr float PI = 3.14159265f;

inline const ccColor3B ACCENT = {112, 140, 255};
inline const ccColor3B GREEN = {90, 240, 170};
inline const ccColor3B RED = {255, 90, 110};
inline const ccColor3B AMBER = {255, 196, 90};
inline const ccColor3B TXT = {236, 240, 255};
inline const ccColor3B DIM = {125, 138, 180};

// ───────────────────────── helpers ─────────────────────────

inline float rnd() { return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX); }

inline ccColor4F c4f(ccColor3B c, float a) { return {c.r / 255.f, c.g / 255.f, c.b / 255.f, a}; }

inline ccColor3B mix(ccColor3B a, ccColor3B b, float t) {
	auto f = [&](GLubyte x, GLubyte y) { return static_cast<GLubyte>(x + (y - x) * t); };
	return {f(a.r, b.r), f(a.g, b.g), f(a.b, b.b)};
}

inline CCPoint mousePos() {
#ifdef GEODE_IS_DESKTOP
	return geode::cocos::getMousePos();
#else
	auto w = CCDirector::get()->getWinSize();
	return {w.width / 2, w.height / 2};
#endif
}

inline void toast(std::string const& t, NotificationIcon ic = NotificationIcon::Info) {
	Notification::create(t, ic)->show();
}

inline void fillRect(CCDrawNode* d, float x1, float y1, float x2, float y2, ccColor4F col) {
	CCPoint v[4] = {{x1, y1}, {x2, y1}, {x2, y2}, {x1, y2}};
	d->drawPolygon(v, 4, col, 0.f, {0, 0, 0, 0});
}

inline CCScale9Sprite* box(CCNode* parent, CCSize sz, ccColor3B col, GLubyte op, CCPoint pos, int z = 0) {
	auto s = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
	s->setContentSize(sz);
	s->setColor(col);
	s->setOpacity(op);
	s->setPosition(pos);
	parent->addChild(s, z);
	return s;
}

inline CCLabelBMFont* label(CCNode* parent, std::string const& text, char const* font, float scale,
							ccColor3B col, CCPoint pos, CCPoint anchor = CCPoint{0.5f, 0.5f}, int z = 1) {
	auto l = CCLabelBMFont::create(text.c_str(), font);
	l->setScale(scale);
	l->setColor(col);
	l->setAnchorPoint(anchor);
	l->setPosition(pos);
	parent->addChild(l, z);
	return l;
}

inline void setText(CCLabelBMFont* l, std::string const& s) {
	if (l && s != l->getString()) l->setString(s.c_str());
}

inline void setVal(CCLabelBMFont* l, std::string const& s, float width) {
	if (l && s != l->getString()) {
		l->setString(s.c_str());
		l->limitLabelWidth(width, 0.5f, 0.15f);
	}
}

// ───────────────────────── mouse glow ─────────────────────────
// Soft additive light that follows the mouse inside its parent.

class MouseGlow : public CCNode {
protected:
	CCDrawNode* m_draw = nullptr;
	CCPoint m_pos{0, 0};
	float m_cur = 0.f, m_t = 0.f;
	bool m_started = false;

	bool init(float radius, ccColor3B col, float strength) {
		if (!CCNode::init()) return false;
		m_draw = CCDrawNode::create();
		m_draw->setBlendFunc({GL_SRC_ALPHA, GL_ONE});
		const int N = 26;
		for (int i = 0; i < N; i++) {
			float r = radius * (1.f - static_cast<float>(i) / N);
			m_draw->drawDot({0, 0}, r, c4f(col, strength / N));
		}
		this->addChild(m_draw);
		this->setScale(0.f);
		this->scheduleUpdate();
		return true;
	}

	void update(float dt) override {
		auto parent = this->getParent();
		if (!parent) return;
		m_t += dt;
		auto local = parent->convertToNodeSpace(mousePos());
		auto sz = parent->getContentSize();
		bool inside = local.x >= 0 && local.y >= 0 && local.x <= sz.width && local.y <= sz.height;
		if (!m_started) {
			m_pos = local;
			m_started = true;
		}
		m_pos = ccpAdd(m_pos, ccpMult(ccpSub(local, m_pos), std::min(1.f, dt * 12.f)));
		float target = inside ? 1.f + 0.07f * std::sin(m_t * 2.2f) : 0.f;
		m_cur += (target - m_cur) * std::min(1.f, dt * 8.f);
		this->setScale(m_cur);
		this->setPosition(m_pos);
	}

public:
	static MouseGlow* create(float radius, ccColor3B col, float strength) {
		auto p = new MouseGlow();
		if (p && p->init(radius, col, strength)) {
			p->autorelease();
			return p;
		}
		CC_SAFE_DELETE(p);
		return nullptr;
	}
};

// ───────────────────────── logo ─────────────────────────
// Dim hexagon logo that breathes and lights up when hovered.

class LogoNode : public CCNode {
protected:
	CCDrawNode* m_glow = nullptr;
	CCLabelBMFont* m_lbl = nullptr;
	float m_size = 36.f, m_t = 0.f, m_hv = 0.f;

	bool init(float size) {
		if (!CCNode::init()) return false;
		m_size = size;
		this->setContentSize({size, size});
		this->setAnchorPoint({0.5f, 0.5f});
		CCPoint c{size / 2, size / 2};

		m_glow = CCDrawNode::create();
		m_glow->setBlendFunc({GL_SRC_ALPHA, GL_ONE});
		m_glow->setPosition(c);
		for (int i = 0; i < 14; i++) {
			float r = size * 0.95f * (1.f - static_cast<float>(i) / 14.f);
			m_glow->drawDot({0, 0}, r, c4f(ACCENT, 0.03f));
		}
		this->addChild(m_glow, 0);

		auto ring = CCDrawNode::create();
		ring->setPosition(c);
		CCPoint v[6], v2[6];
		for (int i = 0; i < 6; i++) {
			float a = (60.f * i + 30.f) * PI / 180.f;
			v[i] = CCPoint{std::cos(a) * size * 0.42f, std::sin(a) * size * 0.42f};
            v2[i] = CCPoint{std::cos(a) * size * 0.28f, std::sin(a) * size * 0.28f};
		}
		ring->drawPolygon(v, 6, c4f({6, 8, 18}, 0.92f), 1.4f, c4f(ACCENT, 0.9f));
		ring->drawPolygon(v2, 6, {0, 0, 0, 0}, 0.8f, c4f(ACCENT, 0.35f));
		this->addChild(ring, 1);

		m_lbl = CCLabelBMFont::create("L", "bigFont.fnt");
		m_lbl->setScale(size / 36.f * 0.55f);
		m_lbl->setColor(ACCENT);
		m_lbl->setOpacity(120);
		m_lbl->setPosition(c);
		this->addChild(m_lbl, 2);

		this->scheduleUpdate();
		return true;
	}

	void update(float dt) override {
		m_t += dt;
		bool over = false;
#ifdef GEODE_IS_DESKTOP
		auto p = this->convertToNodeSpace(mousePos());
		over = p.x >= 0 && p.y >= 0 && p.x <= m_size && p.y <= m_size;
#endif
		m_hv += ((over ? 1.f : 0.f) - m_hv) * std::min(1.f, dt * 10.f);
		float br = 0.5f + 0.5f * std::sin(m_t * 1.8f);
		m_lbl->setOpacity(static_cast<GLubyte>(std::min(255.f, 100.f + 40.f * br + 115.f * m_hv)));
		m_glow->setScale(0.85f + 0.25f * br + 0.5f * m_hv);
	}

public:
	static LogoNode* create(float size) {
		auto p = new LogoNode();
		if (p && p->init(size)) {
			p->autorelease();
			return p;
		}
		CC_SAFE_DELETE(p);
		return nullptr;
	}
};

// ───────────────────────── main panel ─────────────────────────
// Own touch handling + own buttons (no CCMenu / Popup) so it works across Geode versions.

class LumenPanel : public CCLayer {
protected:
	static constexpr float W = 470.f, H = 318.f;

	struct Widget {
		CCNode* node = nullptr;
		CCScale9Sprite* bg = nullptr;
		CCLabelBMFont* lbl = nullptr;
		std::function<void()> cb;
		float hv = 0.f;
		GLubyte op = 200;
		bool dyn = false;
	};

	std::vector<Widget> m_widgets;
	int m_pressed = -1;
	bool m_outside = false, m_closing = false;
	float m_t = 0.f;

	CCLayerColor* m_dim = nullptr;
	CCNode* m_panel = nullptr;
	CCNode* m_page[3] = {nullptr, nullptr, nullptr};
	int m_cur = -1;
	size_t m_tabBtn[3] = {0, 0, 0};
	CCScale9Sprite* m_indicator = nullptr;
	CCScale9Sprite* m_pillBg = nullptr;
	CCLabelBMFont* m_pillTxt = nullptr;

	// macros page
	std::vector<Macro> m_macros;
	int m_listPage = 0;
	CCNode* m_listLayer = nullptr;
	CCLabelBMFont* m_pageLbl = nullptr;
	CCLabelBMFont* m_emptyLbl = nullptr;
	std::string m_delArm;

	// record page
	size_t m_modeBtn[3] = {0, 0, 0};
	CCLabelBMFont *m_recDesc = nullptr, *m_recSel = nullptr, *m_recCur = nullptr, *m_recLvl = nullptr;

	// analysis page
	int m_sub = 0;
	size_t m_subBtn[2] = {0, 0};
	CCDrawNode* m_chart = nullptr;
	CCLabelBMFont* m_cardTitle[4] = {nullptr, nullptr, nullptr, nullptr};
	CCLabelBMFont* m_cardVal[4] = {nullptr, nullptr, nullptr, nullptr};
	CCLabelBMFont *m_cap = nullptr, *m_cap2 = nullptr, *m_cap3 = nullptr;
	float m_barDisp[20] = {};

	// ── widgets ──

	size_t addButton(CCNode* parent, std::string const& text, CCPoint c, CCSize sz, ccColor3B col,
					 std::function<void()> cb, bool dyn = false, float fs = 0.36f, GLubyte op = 200) {
		auto n = CCNode::create();
		n->setContentSize(sz);
		n->setAnchorPoint({0.5f, 0.5f});
		n->setPosition(c);
		auto bg = box(n, sz, col, op, {sz.width / 2, sz.height / 2}, 0);
		auto l = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
		l->limitLabelWidth(sz.width - 10.f, fs, 0.1f);
		l->setPosition({sz.width / 2, sz.height / 2});
		n->addChild(l, 1);
		parent->addChild(n, 2);

		Widget w;
		w.node = n;
		w.bg = bg;
		w.lbl = l;
		w.cb = std::move(cb);
		w.op = op;
		w.dyn = dyn;
		m_widgets.push_back(std::move(w));
		return m_widgets.size() - 1;
	}

	static CCRect rectOf(CCNode* n) {
		auto cs = n->getContentSize();
		auto p = n->getPosition();
		return CCRect(p.x - cs.width / 2, p.y - cs.height / 2, cs.width, cs.height);
	}

	bool shown(CCNode* n) const {
		for (auto p = n; p && p != this; p = p->getParent()) {
			if (!p->isVisible()) return false;
		}
		return true;
	}

	int hit(CCPoint worldLoc) {
		for (int i = static_cast<int>(m_widgets.size()) - 1; i >= 0; --i) {
			auto& w = m_widgets[i];
			if (!w.node || !w.node->getParent() || !shown(w.node)) continue;
			auto p = w.node->getParent()->convertToNodeSpace(worldLoc);
			if (rectOf(w.node).containsPoint(p)) return i;
		}
		return -1;
	}

	// ── touch ──

	void registerWithTouchDispatcher() override {
		CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -9990, true);
	}

	bool ccTouchBegan(CCTouch* t, CCEvent*) override {
		if (m_closing) return true;
		m_outside = false;
		m_pressed = hit(t->getLocation());
		if (m_pressed >= 0) {
			auto n = m_widgets[m_pressed].node;
			n->stopAllActions();
			n->runAction(CCEaseSineOut::create(CCScaleTo::create(0.07f, 0.9f)));
		} else if (!m_panel->boundingBox().containsPoint(this->convertToNodeSpace(t->getLocation()))) {
			m_outside = true;
		}
		return true;
	}

	void ccTouchEnded(CCTouch* t, CCEvent*) override {
		if (m_closing) return;
		int h = hit(t->getLocation());
		if (m_pressed >= 0 && m_pressed < static_cast<int>(m_widgets.size())) {
			auto n = m_widgets[m_pressed].node;
			n->stopAllActions();
			n->runAction(CCEaseBackOut::create(CCScaleTo::create(0.3f, 1.f)));
			if (h == m_pressed) {
				auto cb = m_widgets[m_pressed].cb;
				m_pressed = -1;
				if (cb) cb();
				return;
			}
		} else if (m_outside && h < 0 &&
				   !m_panel->boundingBox().containsPoint(this->convertToNodeSpace(t->getLocation()))) {
			this->close();
		}
		m_pressed = -1;
		m_outside = false;
	}

	void ccTouchCancelled(CCTouch*, CCEvent*) override {
		if (m_pressed >= 0 && m_pressed < static_cast<int>(m_widgets.size())) {
			auto n = m_widgets[m_pressed].node;
			n->stopAllActions();
			n->runAction(CCEaseBackOut::create(CCScaleTo::create(0.3f, 1.f)));
		}
		m_pressed = -1;
	}

	void keyBackClicked() override { this->close(); }

	// ── build ──

	bool init() override {
		if (!CCLayer::init()) return false;
		auto win = CCDirector::get()->getWinSize();
		this->setTouchEnabled(true);
		this->setKeypadEnabled(true);

		m_dim = CCLayerColor::create(ccc4(2, 3, 10, 0));
		this->addChild(m_dim, 0);
		m_dim->runAction(CCFadeTo::create(0.3f, 185));

		m_panel = CCNode::create();
		m_panel->setContentSize({W, H});
		m_panel->setAnchorPoint({0.5f, 0.5f});
		m_panel->setPosition({win.width / 2, win.height / 2});
		m_panel->setScale(0.82f);
		m_panel->runAction(CCEaseBackOut::create(CCScaleTo::create(0.45f, 1.f)));
		this->addChild(m_panel, 1);

		// chrome: soft shadow, accent border, dark body, vignette
		box(m_panel, {W + 18, H + 18}, {0, 0, 0}, 110, {W / 2, H / 2}, -6);
		box(m_panel, {W + 2, H + 2}, ACCENT, 70, {W / 2, H / 2}, -5);
		box(m_panel, {W, H}, {9, 11, 22}, 244, {W / 2, H / 2}, -4);
		auto vig = CCLayerGradient::create(ccc4(0, 0, 0, 0), ccc4(0, 0, 0, 110));
		vig->setContentSize({W - 12, H - 12});
		vig->setPosition({6, 6});
		m_panel->addChild(vig, -3);

		addDust();

		auto glow = MouseGlow::create(125.f, ACCENT, 0.34f);
		m_panel->addChild(glow, -1);

		// header
		auto logo = LogoNode::create(42.f);
		logo->setPosition({38, H - 28});
		m_panel->addChild(logo, 3);
		label(m_panel, "LUMEN", "bigFont.fnt", 0.62f, TXT, {66, H - 24}, {0, 0.5f}, 3);
		label(m_panel, "MACRO STUDIO  -  GD 2.2081", "chatFont.fnt", 0.5f, DIM, {68, H - 43}, {0, 0.5f}, 3);

		auto line = CCLayerGradient::create(ccc4(112, 140, 255, 150), ccc4(112, 140, 255, 0));
		line->setContentSize({W - 12, 1.5f});
		line->setVector({1, 0});
		line->setPosition({6, H - 53});
		m_panel->addChild(line, 2);

		auto shimmer = CCLayerGradient::create(ccc4(255, 255, 255, 0), ccc4(160, 185, 255, 230));
		shimmer->setContentSize({90, 2.f});
		shimmer->setVector({1, 0});
		shimmer->setPosition({6, H - 53.5f});
		shimmer->runAction(CCRepeatForever::create(CCSequence::create(
			CCPlace::create({6, H - 53.5f}),
			CCEaseSineInOut::create(CCMoveTo::create(2.2f, {W - 96, H - 53.5f})),
			CCDelayTime::create(0.6f), nullptr)));
		m_panel->addChild(shimmer, 3);

		m_pillBg = box(m_panel, {112, 22}, {30, 34, 60}, 230, {W - 98, H - 28}, 3);
		m_pillTxt = label(m_panel, "IDLE", "bigFont.fnt", 0.3f, DIM, {W - 98, H - 28}, {0.5f, 0.5f}, 4);
		addButton(m_panel, "X", {W - 22, H - 28}, {26, 24}, {120, 40, 62}, [this] { this->close(); }, false, 0.4f);

		// tabs
		const char* names[3] = {"Macros", "Record", "Analysis"};
		for (int i = 0; i < 3; i++) {
			m_tabBtn[i] = addButton(m_panel, names[i], {82.f + 110.f * i, H - 70}, {102, 26}, {20, 24, 44},
									[this, i] { this->showPage(i); }, false, 0.34f, 220);
		}
		m_indicator = box(m_panel, {64, 3}, ACCENT, 255, {82, H - 86}, 3);

		for (int i = 0; i < 3; i++) {
			m_page[i] = CCNode::create();
			m_page[i]->setContentSize({W, H});
			m_page[i]->setVisible(false);
			m_panel->addChild(m_page[i], 2);
		}
		buildMacros();
		buildRecord();
		buildAnalysis();

		this->showPage(0);
		this->scheduleUpdate();
		return true;
	}

	void addDust() {
		for (int i = 0; i < 16; i++) {
			auto d = CCDrawNode::create();
			d->drawDot({0, 0}, 0.8f + rnd() * 1.6f, c4f(ACCENT, 0.55f));
			d->setBlendFunc({GL_SRC_ALPHA, GL_ONE});
			float x = rnd() * W, y = rnd() * H * 0.8f, dur = 3.5f + rnd() * 4.f;
			d->setPosition({x, y});
			d->setScale(0.f);
			auto move = CCMoveBy::create(dur, {(rnd() - 0.5f) * 30.f, 40.f + rnd() * 30.f});
			auto pulse = CCSequence::create(CCScaleTo::create(dur * 0.5f, 1.f), CCScaleTo::create(dur * 0.5f, 0.f), nullptr);
			d->runAction(CCRepeatForever::create(CCSequence::create(
				CCPlace::create({x, y}), CCSpawn::create(move, pulse, nullptr), nullptr)));
			m_panel->addChild(d, -2);
		}
	}

	// ── pages ──

	void showPage(int i) {
		if (i == m_cur) return;
		int old = m_cur;
		m_cur = i;
		for (int k = 0; k < 3; k++) {
			if (k != i) m_page[k]->setVisible(false);
		}
		auto p = m_page[i];
		p->stopAllActions();
		p->setVisible(true);
		CCPoint target = {82.f + 110.f * i, H - 86};
		m_indicator->stopAllActions();
		if (old < 0) {
			p->setPosition({0, 0});
			m_indicator->setPosition(target);
		} else {
			float dir = old < i ? 1.f : -1.f;
			p->setPosition({dir * 30.f, 0});
			p->runAction(CCEaseExponentialOut::create(CCMoveTo::create(0.38f, {0, 0})));
			m_indicator->runAction(CCEaseExponentialOut::create(CCMoveTo::create(0.35f, target)));
		}
		m_delArm.clear();
		if (i == 0) reloadMacros();
	}

	// ---- Macros ----

	void buildMacros() {
		auto pg = m_page[0];
		m_listLayer = CCNode::create();
		pg->addChild(m_listLayer, 1);
		m_emptyLbl = label(pg, "No macros yet - record one in the Record tab.", "chatFont.fnt", 0.6f, DIM, {W / 2, 140});
		addButton(pg, "<", {45, 24}, {46, 24}, {30, 38, 84}, [this] {
			if (m_listPage > 0) { m_listPage--; m_delArm.clear(); rebuildList(); }
		}, false, 0.4f);
		addButton(pg, ">", {W - 45, 24}, {46, 24}, {30, 38, 84}, [this] {
			m_listPage++; m_delArm.clear(); rebuildList();
		}, false, 0.4f);
		m_pageLbl = label(pg, "", "chatFont.fnt", 0.55f, DIM, {W / 2, 24});
	}

	void reloadMacros() {
		m_macros = listMacros();
		rebuildList();
	}

	void rebuildList() {
		m_widgets.erase(std::remove_if(m_widgets.begin(), m_widgets.end(), [](Widget const& w) { return w.dyn; }),
						m_widgets.end());
		m_pressed = -1;
		m_listLayer->removeAllChildrenWithCleanup(true);

		const int per = 4;
		int n = static_cast<int>(m_macros.size());
		int pages = std::max(1, (n + per - 1) / per);
		m_listPage = std::clamp(m_listPage, 0, pages - 1);
		auto& s = S();

		for (int i = 0; i < per; i++) {
			int idx = m_listPage * per + i;
			if (idx >= n) break;
			auto& m = m_macros[idx];
			float cy = 208.f - i * 48.f;

			auto row = CCNode::create();
			row->setContentSize({440, 44});
			row->setPosition({55, cy - 22});
			m_listLayer->addChild(row);
			row->runAction(CCSequence::create(
				CCDelayTime::create(0.05f * i),
				CCEaseExponentialOut::create(CCMoveTo::create(0.45f, {15, cy - 22})), nullptr));

			bool sel = s.selected && s.selected->path == m.path;
			box(row, {440, 44}, sel ? ccColor3B{34, 48, 110} : ccColor3B{18, 22, 40}, 235, {220, 22}, 0);
			if (sel) box(row, {4, 44}, ACCENT, 255, {2, 22}, 1);

			auto nm = label(row, m.levelName.empty() ? "Unnamed level" : m.levelName, "bigFont.fnt", 0.4f, TXT, {14, 30}, {0, 0.5f});
			nm->limitLabelWidth(240.f, 0.4f, 0.15f);
			auto sub = label(row, fmt::format("ID {}  |  {} inputs  |  {}f  |  {}", m.levelID, m.inputs.size(), m.length(), m.date),
							 "chatFont.fnt", 0.42f, DIM, {14, 12}, {0, 0.5f});
			sub->limitLabelWidth(240.f, 0.42f, 0.1f);

			bool armed = m_delArm == m.path.string();
			addButton(row, armed ? "Sure?" : "Del", {419, 22}, {44, 26}, armed ? RED : ccColor3B{80, 32, 52},
					  [this, idx] { onDelete(idx); }, true, 0.34f);
			addButton(row, "Play", {364, 22}, {58, 26}, {26, 110, 80}, [this, idx] { onPlay(idx); }, true, 0.34f);
			addButton(row, sel ? "Selected" : "Select", {298, 22}, {68, 26}, sel ? ccColor3B{70, 90, 200} : ccColor3B{40, 52, 110},
					  [this, idx] { onSelect(idx); }, true, 0.32f);
		}

		m_emptyLbl->setVisible(n == 0);
		setText(m_pageLbl, fmt::format("Page {}/{}   -   {} macros", m_listPage + 1, pages, n));
	}

	void onSelect(int idx) {
		if (idx < 0 || idx >= static_cast<int>(m_macros.size())) return;
		S().selected = m_macros[idx];
		m_delArm.clear();
		rebuildList();
		toast("Macro selected", NotificationIcon::Success);
	}

	void onDelete(int idx) {
		if (idx < 0 || idx >= static_cast<int>(m_macros.size())) return;
		auto p = m_macros[idx].path;
		if (m_delArm != p.string()) {
			m_delArm = p.string();
			rebuildList();
			return;
		}
		std::error_code ec;
		fs::remove(p, ec);
		if (S().selected && S().selected->path == p) S().selected.reset();
		m_delArm.clear();
		reloadMacros();
	}

	void onPlay(int idx) {
		if (idx < 0 || idx >= static_cast<int>(m_macros.size())) return;
		auto& s = S();
		auto m = m_macros[idx];
		s.selected = m;
		s.mode = Mode::Replay;
		m_delArm.clear();

		if (s.inLevel) {
			if (levelMatches(m, s)) {
				if (auto pl = PlayLayer::get()) pl->resetLevel();
				toast("Replay armed - press Resume", NotificationIcon::Success);
				this->close();
			} else {
				toast("This macro belongs to another level", NotificationIcon::Error);
				rebuildList();
			}
			return;
		}
		if (m.levelID <= 0) {
			toast("Local level: open it yourself, the replay starts automatically", NotificationIcon::Info);
			rebuildList();
			return;
		}
		auto lvl = GameLevelManager::sharedState()->getSavedLevel(m.levelID);
		if (!lvl) {
			toast("Level not saved locally. Open it once; replay will auto-start", NotificationIcon::Warning);
			rebuildList();
			return;
		}
		CCDirector::get()->replaceScene(CCTransitionFade::create(0.5f, PlayLayer::scene(lvl, false, false)));
	}

	// ---- Record ----

	void buildRecord() {
		auto pg = m_page[1];
		const char* names[3] = {"Idle", "Record", "Replay"};
		for (int i = 0; i < 3; i++) {
			m_modeBtn[i] = addButton(pg, names[i], {95.f + 140.f * i, 206}, {130, 30}, {22, 26, 46},
									 [this, i] { this->setMode(static_cast<Mode>(i)); }, false, 0.38f, 230);
		}
		m_recDesc = label(pg, "", "chatFont.fnt", 0.5f, DIM, {W / 2, 172});

		box(pg, {410, 78}, {14, 18, 36}, 235, {W / 2, 112}, 0);
		m_recSel = label(pg, "", "chatFont.fnt", 0.55f, TXT, {40, 134}, {0, 0.5f});
		m_recCur = label(pg, "", "chatFont.fnt", 0.55f, TXT, {40, 112}, {0, 0.5f});
		m_recLvl = label(pg, "", "chatFont.fnt", 0.55f, TXT, {40, 90}, {0, 0.5f});

		addButton(pg, "Save attempt", {95, 40}, {130, 28}, {40, 52, 110}, [this] { this->saveAttempt(); });
		addButton(pg, "Clear attempt", {235, 40}, {130, 28}, {80, 40, 60}, [this] {
			S().current.inputs.clear();
			toast("Attempt cleared");
		});
		addButton(pg, "Disarm macro", {375, 40}, {130, 28}, {60, 44, 90}, [this] {
			auto& s = S();
			s.selected.reset();
			s.playing = false;
			if (s.mode == Mode::Replay) s.mode = Mode::Idle;
			toast("Macro disarmed");
		});
	}

	void setMode(Mode m) {
		auto& s = S();
		if (s.mode == m) return;
		s.mode = m;
		if (m != Mode::Replay) s.playing = false;
		if (m == Mode::Replay && s.inLevel) toast("Replay starts on the next restart");
		if (m == Mode::Replay && !s.selected) toast("Pick a macro in the Macros tab first", NotificationIcon::Warning);
	}

	void saveAttempt() {
		auto& s = S();
		if (!s.inLevel || s.current.inputs.empty()) {
			toast("Nothing to save (be in a level and record some inputs)", NotificationIcon::Warning);
			return;
		}
		Macro m = s.current;
		m.levelID = s.levelID;
		m.levelName = s.levelName;
		if (saveMacro(m)) toast("Attempt saved", NotificationIcon::Success);
		else toast("Could not write macro file", NotificationIcon::Error);
	}

	// ---- Analysis ----

	void buildAnalysis() {
		auto pg = m_page[2];
		m_subBtn[0] = addButton(pg, "Frames", {80, 222}, {116, 24}, {20, 24, 44}, [this] { this->setSub(0); }, false, 0.34f, 230);
		m_subBtn[1] = addButton(pg, "Input gaps", {204, 222}, {116, 24}, {20, 24, 44}, [this] { this->setSub(1); }, false, 0.34f, 230);
		m_cap3 = label(pg, "", "chatFont.fnt", 0.45f, DIM, {W - 24, 222}, {1, 0.5f});

		for (int i = 0; i < 4; i++) {
			float cx = 67.f + i * 112.f;
			box(pg, {104, 42}, {14, 18, 36}, 235, {cx, 184}, 0);
			m_cardTitle[i] = label(pg, "", "chatFont.fnt", 0.42f, DIM, {cx, 195});
			m_cardVal[i] = label(pg, "0", "bigFont.fnt", 0.5f, TXT, {cx, 175});
		}

		m_chart = CCDrawNode::create();
		pg->addChild(m_chart, 0);
		m_cap = label(pg, "", "chatFont.fnt", 0.45f, DIM, {28, 140}, {0, 0.5f});
		m_cap2 = label(pg, "", "chatFont.fnt", 0.45f, DIM, {445, 140}, {1, 0.5f});
		int ticks[5] = {1, 5, 10, 15, 20};
		for (int n : ticks) {
			label(pg, std::to_string(n), "chatFont.fnt", 0.42f, DIM, {28.f + (n - 1) * 13.9f + 5.75f, 32});
		}
		setSub(0);
	}

	void setSub(int k) {
		m_sub = k;
		for (float& b : m_barDisp) b = 0.f;
		const char* t0[4] = {"FRAMES", "TICK", "FPS (20f avg)", "SPIKES"};
		const char* t1[4] = {"INPUTS", "1-FRAME GAPS", "MEDIAN GAP", "LONGEST GAP"};
		for (int i = 0; i < 4; i++) setText(m_cardTitle[i], k == 0 ? t0[i] : t1[i]);
		setText(m_cap, k == 0 ? "AVG FPS OVER LAST N FRAMES  (N = 1 ... 20)" : "INPUT GAP HISTOGRAM  (1 ... 20 FRAMES)");
	}

	void updateAnalysis(float dt) {
		auto& s = S();
		auto& an = s.an;
		m_chart->clear();
		fillRect(m_chart, 15, 18, 455, 152, c4f({4, 6, 14}, 0.9f));
		for (int g = 1; g <= 3; g++) {
			float y = 44.f + 82.f * g / 4.f;
			m_chart->drawSegment({24, y}, {306, y}, 0.4f, c4f(ACCENT, 0.12f));
		}

		float tgt[20] = {};
		float ref = 1.f;

		if (m_sub == 0) {
			float mx = 0.f;
			for (int n = 1; n <= 20; n++) {
				tgt[n - 1] = an.avgFps(n);
				mx = std::max(mx, tgt[n - 1]);
			}
			ref = std::max(60.f, mx * 1.1f);
			setVal(m_cardVal[0], std::to_string(an.frames), 92);
			setVal(m_cardVal[1], std::to_string(s.tick), 92);
			setVal(m_cardVal[2], fmt::format("{:.0f}", an.avgFps(20)), 92);
			setVal(m_cardVal[3], std::to_string(an.spikes), 92);
			setText(m_cap2, fmt::format("1% low {:.0f} fps  |  worst {:.1f} ms", an.lowFps(), an.worst * 1000.f));
			setText(m_cap3, "live while you play");

			// frame-time sparkline (last 120 frames)
			label_sparkline(an);
		} else {
			std::vector<Input> const* src = nullptr;
			std::string name = "-";
			if (!s.current.inputs.empty()) {
				src = &s.current.inputs;
				name = "current attempt";
			} else if (s.selected) {
				src = &s.selected->inputs;
				name = s.selected->levelName;
			}
			GapStats g = src ? gapStats(*src) : GapStats{};
			float mx = 1.f;
			for (int n = 1; n <= 20; n++) {
				tgt[n - 1] = static_cast<float>(g.bins[n]);
				mx = std::max(mx, tgt[n - 1]);
			}
			ref = mx;
			setVal(m_cardVal[0], std::to_string(g.total), 92);
			setVal(m_cardVal[1], std::to_string(g.bins[1]), 92);
			setVal(m_cardVal[2], fmt::format("{}f", g.median), 92);
			setVal(m_cardVal[3], fmt::format("{}f", g.longest), 92);
			setText(m_cap2, fmt::format(">20f gaps: {}", g.over));
			setText(m_cap3, "source: " + name);
		}

		for (int i = 0; i < 20; i++) {
			m_barDisp[i] += (tgt[i] - m_barDisp[i]) * std::min(1.f, dt * 9.f);
			float h = std::clamp(m_barDisp[i] / ref, 0.f, 1.f) * 82.f;
			float x = 28.f + i * 13.9f;
			ccColor3B col = mix({90, 140, 255}, {200, 90, 255}, i / 19.f);
			if (m_sub == 1 && i == 0) col = AMBER; // frame-perfect gaps
			fillRect(m_chart, x, 44, x + 11.5f, 44.f + std::max(h, 1.5f), c4f(col, 0.8f));
			fillRect(m_chart, x, 44.f + std::max(h, 1.5f) - 1.5f, x + 11.5f, 44.f + std::max(h, 1.5f), c4f(mix(col, {255, 255, 255}, 0.5f), 0.95f));
		}
	}

	void label_sparkline(Analyzer const& an) {
		m_chart->drawSegment({318, 44}, {445, 44}, 0.4f, c4f(ACCENT, 0.25f));
		size_t N = std::min<size_t>(120, an.dts.size());
		if (N < 2) return;
		float ymax = 4.f;
		size_t start = an.dts.size() - N;
		for (size_t j = 0; j < N; j++) ymax = std::max(ymax, an.dts[start + j] * 1000.f);
		ymax *= 1.15f;
		CCPoint prev;
		for (size_t j = 0; j < N; j++) {
			float x = 318.f + static_cast<float>(j) * (127.f / 119.f);
			float y = 44.f + std::min(1.f, an.dts[start + j] * 1000.f / ymax) * 82.f;
			if (j > 0) m_chart->drawSegment(prev, {x, y}, 0.9f, c4f(GREEN, 0.9f));
			prev = CCPoint{x, y};
		}
	}

	// ── per-frame ──

	void update(float dt) override {
		m_t += dt;
		auto& s = S();

		// hover
#ifdef GEODE_IS_DESKTOP
		CCPoint mp = mousePos();
		bool canHover = !m_closing;
#else
		CCPoint mp{0, 0};
		bool canHover = false;
#endif
		for (size_t i = 0; i < m_widgets.size(); ++i) {
			auto& w = m_widgets[i];
			if (!w.node || !w.node->getParent()) continue;
			bool over = false;
			if (canHover && static_cast<int>(i) != m_pressed && shown(w.node)) {
				over = rectOf(w.node).containsPoint(w.node->getParent()->convertToNodeSpace(mp));
			}
			w.hv += ((over ? 1.f : 0.f) - w.hv) * std::min(1.f, dt * 14.f);
			if (w.node->numberOfRunningActions() == 0 && static_cast<int>(i) != m_pressed) {
				w.node->setScale(1.f + 0.05f * w.hv);
			}
			w.bg->setOpacity(static_cast<GLubyte>(w.op + (255 - w.op) * 0.7f * w.hv));
		}

		// status pill
		std::string st = "IDLE";
		ccColor3B sc = DIM;
		float pulse = 0.5f + 0.5f * std::sin(m_t * 5.f);
		if (s.playing) { st = "REPLAYING"; sc = GREEN; }
		else if (s.mode == Mode::Replay) { st = "REPLAY ARMED"; sc = mix(GREEN, TXT, 0.3f); }
		else if (s.mode == Mode::Record) { st = "RECORDING"; sc = mix(RED, TXT, 0.4f * pulse); }
		setText(m_pillTxt, st);
		m_pillTxt->limitLabelWidth(100.f, 0.3f, 0.1f);
		m_pillTxt->setColor(sc);

		// tabs
		for (int i = 0; i < 3; i++) {
			auto& w = m_widgets[m_tabBtn[i]];
			w.bg->setColor(m_cur == i ? ccColor3B{48, 64, 150} : ccColor3B{20, 24, 44});
		}

		if (m_cur == 1) {
			const ccColor3B on[3] = {{72, 82, 135}, {175, 42, 72}, {30, 140, 100}};
			for (int i = 0; i < 3; i++) {
				auto& w = m_widgets[m_modeBtn[i]];
				w.bg->setColor(static_cast<int>(s.mode) == i ? on[i] : ccColor3B{22, 26, 46});
			}
			const char* desc[3] = {
				"Nothing is captured or replayed.",
				"Inputs are captured each attempt. Finishing the level saves the macro.",
				"The selected macro plays automatically when you enter its level."};
			setText(m_recDesc, desc[static_cast<int>(s.mode)]);
			setText(m_recSel, s.selected
								  ? fmt::format("Selected:  {}  ({} inputs, ID {})", s.selected->levelName, s.selected->inputs.size(), s.selected->levelID)
								  : std::string("Selected:  none  (pick one in Macros)"));
			setText(m_recCur, s.inLevel ? fmt::format("Attempt:  {} inputs  |  tick {}", s.current.inputs.size(), s.tick)
										: std::string("Attempt:  not in a level"));
			setText(m_recLvl, s.inLevel ? fmt::format("Level:  {}  (ID {})", s.levelName, s.levelID) : std::string("Level:  -"));
		}

		if (m_cur == 2) {
			for (int i = 0; i < 2; i++) {
				m_widgets[m_subBtn[i]].bg->setColor(m_sub == i ? ccColor3B{48, 64, 150} : ccColor3B{20, 24, 44});
			}
			updateAnalysis(dt);
		}
	}

	void close() {
		if (m_closing) return;
		m_closing = true;
		m_dim->runAction(CCFadeTo::create(0.2f, 0));
		m_panel->runAction(CCSequence::create(
			CCEaseBackIn::create(CCScaleTo::create(0.25f, 0.8f)),
			CCCallFunc::create(this, callfunc_selector(LumenPanel::finish)), nullptr));
	}

	void finish() { this->removeFromParentAndCleanup(true); }

public:
	static LumenPanel* create() {
		auto p = new LumenPanel();
		if (p && p->init()) {
			p->autorelease();
			return p;
		}
		CC_SAFE_DELETE(p);
		return nullptr;
	}

	static void open() {
		auto sc = CCDirector::get()->getRunningScene();
		if (!sc || sc->getChildByID("lumen-panel"_spr)) return;
		auto p = create();
		if (!p) return;
		p->setID("lumen-panel"_spr);
		sc->addChild(p, 9999);
	}
};

} // namespace lumen
