#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <ctime>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <optional>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace lumen {

namespace fs = std::filesystem;

// ───────────────────────── data ─────────────────────────

struct Input {
	uint32_t tick = 0;
	int button = 1;
	bool down = false;
	bool p1 = true;
};

struct Macro {
	int levelID = 0;
	std::string levelName, name, date;
	fs::path path;
	std::vector<Input> inputs;
	uint32_t length() const { return inputs.empty() ? 0 : inputs.back().tick; }
};

enum class Mode { Idle = 0, Record = 1, Replay = 2 };

// Render-frame analyzer: every rendered frame while a level is played.
struct Analyzer {
	std::deque<float> dts;
	uint64_t frames = 0;
	uint64_t spikes = 0;
	float ema = 0.f;
	float worst = 0.f;

	void reset() { *this = Analyzer(); }

	void push(float dt) {
		if (dt <= 0.f) return;
		frames++;
		if (ema <= 0.f) ema = dt;
		if (frames > 30 && dt > ema * 1.8f) spikes++;
		ema = ema * 0.97f + dt * 0.03f;
		worst = std::max(worst, dt);
		dts.push_back(dt);
		if (dts.size() > 600) dts.pop_front();
	}

	// average FPS over the last n frames (n = 1..20 in the UI)
	float avgFps(size_t n) const {
		if (dts.empty()) return 0.f;
		n = std::min(n, dts.size());
		float sum = 0.f;
		for (size_t i = 0; i < n; i++) sum += dts[dts.size() - 1 - i];
		return sum > 0.f ? static_cast<float>(n) / sum : 0.f;
	}

	float lowFps() const {
		if (dts.empty()) return 0.f;
		std::vector<float> v(dts.begin(), dts.end());
		std::sort(v.begin(), v.end());
		size_t idx = std::min(v.size() - 1, static_cast<size_t>(v.size() * 0.99));
		return v[idx] > 0.f ? 1.f / v[idx] : 0.f;
	}
};

struct State {
	Mode mode = Mode::Idle;
	bool inLevel = false;
	bool playing = false;    // a replay is actively running in this level
	bool injecting = false;  // we are the ones calling handleButton
	uint32_t tick = 0;
	size_t cursor = 0;
	int levelID = 0;
	std::string levelName;
	Macro current;                 // attempt being recorded
	std::optional<Macro> selected; // macro chosen in the list
	Analyzer an;
};

inline State& S() {
	static State s;
	return s;
}

// ───────────────────────── files ─────────────────────────

inline fs::path macroDir() {
	auto d = Mod::get()->getSaveDir() / "macros";
	std::error_code ec;
	fs::create_directories(d, ec);
	return d;
}

inline bool saveMacro(Macro& m) {
	auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
				  std::chrono::system_clock::now().time_since_epoch())
				  .count();
	std::time_t t = std::time(nullptr);
	std::tm tmv{};
#ifdef _WIN32
	localtime_s(&tmv, &t);
#else
	localtime_r(&t, &tmv);
#endif
	char buf[32];
	std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M", &tmv);
	m.date = buf;
	if (m.name.empty()) m.name = m.levelName;

	m.path = macroDir() / fmt::format("{}_{}.lumen", ms, m.levelID);
	std::ofstream f(m.path);
	if (!f) return false;
	f << "LUMEN1\n"
	  << m.levelID << '\n'
	  << m.levelName << '\n'
	  << m.name << '\n'
	  << m.date << '\n'
	  << m.inputs.size() << '\n';
	for (auto& i : m.inputs) {
		f << i.tick << ' ' << i.button << ' ' << (i.down ? 1 : 0) << ' ' << (i.p1 ? 1 : 0) << '\n';
	}
	return f.good();
}

inline std::optional<Macro> loadMacro(fs::path const& p) {
	std::ifstream f(p);
	if (!f) return std::nullopt;
	std::string line;
	std::getline(f, line);
	if (line.rfind("LUMEN1", 0) != 0) return std::nullopt;
	Macro m;
	m.path = p;
	std::getline(f, line);
	m.levelID = std::atoi(line.c_str());
	std::getline(f, m.levelName);
	std::getline(f, m.name);
	std::getline(f, m.date);
	std::getline(f, line); // count (informational)
	Input in;
	int d = 0, p1 = 1;
	while (f >> in.tick >> in.button >> d >> p1) {
		in.down = d != 0;
		in.p1 = p1 != 0;
		m.inputs.push_back(in);
	}
	return m;
}

inline std::vector<Macro> listMacros() {
	std::vector<Macro> out;
	std::error_code ec;
	for (auto& e : fs::directory_iterator(macroDir(), ec)) {
		if (e.path().extension() != ".lumen") continue;
		if (auto m = loadMacro(e.path())) out.push_back(std::move(*m));
	}
	// newest first (file names start with a millisecond timestamp)
	std::sort(out.begin(), out.end(), [](Macro const& a, Macro const& b) {
		return a.path.filename().string() > b.path.filename().string();
	});
	return out;
}

// ───────────────────────── input-gap analysis (1..20 frames) ─────────────────────────

struct GapStats {
	std::array<int, 21> bins{}; // index 1..20
	int over = 0, total = 0, longest = 0, median = 0;
};

inline GapStats gapStats(std::vector<Input> const& in) {
	GapStats g;
	std::vector<int> gaps;
	for (size_t i = 1; i < in.size(); ++i) {
		int d = static_cast<int>(in[i].tick) - static_cast<int>(in[i - 1].tick);
		if (d <= 0) continue;
		gaps.push_back(d);
		if (d <= 20) g.bins[d]++;
		else g.over++;
		g.longest = std::max(g.longest, d);
	}
	g.total = static_cast<int>(in.size());
	if (!gaps.empty()) {
		std::sort(gaps.begin(), gaps.end());
		g.median = gaps[gaps.size() / 2];
	}
	return g;
}

// ───────────────────────── level logic ─────────────────────────

inline bool levelMatches(Macro const& m, State const& s) {
	return s.inLevel && m.levelID == s.levelID && (m.levelID != 0 || m.levelName == s.levelName);
}

// called on level init and on every reset/restart
inline void onReset() {
	auto& s = S();
	s.tick = 0;
	s.cursor = 0;
	s.current.inputs.clear();
	s.playing = s.mode == Mode::Replay && s.selected && levelMatches(*s.selected, s);
}

} // namespace lumen
