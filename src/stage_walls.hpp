// v2.0 task 4 (2026-12-24, author's design): Ghost wall awareness on custom stages.
// Which wall map the Ghost uses on the stage of the fight (walls::g_source, asked by walls::Tracker::set_stage on the game
// thread every frame - it only reads what the background below published):
//  - a vanilla stage, and a Replace whose layout is the SAME as its stage's: the surveyed map (walls.txt) as before;
//  - a Custom Slot whose layout is the same as its base stage's: the base stage's surveyed map (before: none);
//  - a Replace or Custom Slot with a UNIQUE layout: a map read from the mod's level files (W4 4.6's outline:
//    csf::outline_for_stage -> stlay::to_walls_text -> walls::Map::load_text) - every floor and enclosed area, the break
//    states of its breakable walls, balconies; wall kinds it does not know count as walls;
//  - a layout that could not be read (not checked): no wall awareness (author: rather than walls that may not be there);
//    one not checked yet (the scan still running): none until it is.
// Which mod plays a stage id = the Custom Stage Framework's own rule (stages_cs.hpp update_active): a Custom Slot's own
// id (or the Custom Slot fight being set up), else the Replace of the stage's level. The answer is re-decided every
// 250 ms for the stage last asked about (cheap); a generated map is built on a thread of its own (0.1 - 3 s the first
// time; csf caches the layouts and outlines), so a stage change in F1 reaches the next fight without a restart.
// No F1 line (author 2026-12-24); the log says which map each stage got.
#pragma once
#include <atomic>
#include <memory>
#include <string>
#include <thread>

namespace swall {

struct Decision
{
	walls::SourceKind kind = walls::kSurveyed;
	int id = -1;          // the surveyed map's stage (kSurveyed) / the stage to read (kGenerated)
	std::wstring key;     // the stage mod ("" = none)
	std::string what;     // for the log
	bool pending = false; // its layout is not checked yet
	bool operator==(const Decision &o) const { return kind == o.kind && id == o.id && key == o.key && pending == o.pending; }
};

struct Pub
{
	int stage = -1;
	Decision d;
	walls::Source src;
};
std::atomic<std::shared_ptr<const Pub>> g_pub;
std::atomic<int> g_want{ -1 };       // the stage the game thread asked about last
std::atomic<bool> g_busy{ false };   // a decision / map build is running
std::atomic<uint64_t> g_gen{ 0 };

// worker side (csf's lock): who plays stage `id`, and which map follows from that
Decision decide(int id)
{
	Decision d;
	d.id = id;
	if (id < 0)
		return d;
	std::lock_guard lk(csf::g_mx);
	const csf::Mod *mod = nullptr;
	for (const csf::Mod &m : csf::g_mods)
		if (m.choice == csf::kCustomSlot && m.custom_id >= 0 && (m.custom_id == id || csf::fight_on(m.custom_id)))
			mod = &m;
	if (!mod)
	{
		std::string level;
		for (const csf::VRec &r : csf::vanilla_records())
			if (r.id == id)
				level = r.level;
		for (const csf::Mod &m : csf::g_mods)
			if (m.choice == csf::kReplace && !level.empty() && m.level == level)
				mod = &m;
	}
	if (!mod)
	{
		d.what = "the stage's surveyed map";
		return d;
	}
	d.key = mod->key;
	const bool slot = mod->choice == csf::kCustomSlot;
	const std::string name = csf::narrow(mod->name);
	switch (mod->layout)
	{
	case stlay::kSame:
		if (slot && mod->stage_id < 0)
			d.kind = walls::kNone, d.what = "none - Custom Slot " + name + ": its base stage is not known";
		else
			d.kind = walls::kSurveyed, d.id = slot ? mod->stage_id : id,
			d.what = (slot ? "Custom Slot " : "Replace ") + name + " has the same layout as its stage: the surveyed map of stage " + std::to_string(d.id);
		break;
	case stlay::kUnique:
		d.kind = walls::kGenerated, d.id = slot ? mod->custom_id : id,
		d.what = (slot ? "Custom Slot " : "Replace ") + name + " has its own layout: read from its files";
		break;
	case stlay::kUnchecked:
		d.kind = walls::kNone, d.what = "none - " + name + "'s layout could not be read (" + mod->layout_why + ")";
		break;
	default:
		d.kind = walls::kNone, d.pending = true, d.what = "none for now - " + name + "'s layout is not checked yet";
		break;
	}
	return d;
}

void publish(int stage, const Decision &d, std::shared_ptr<const walls::Map> map, const std::string &extra)
{
	auto p = std::make_shared<Pub>();
	p->stage = stage, p->d = d;
	p->src.kind = d.kind, p->src.id = d.id, p->src.map = std::move(map), p->src.gen = ++g_gen;
	if (p->src.kind == walls::kGenerated && !p->src.map)
		p->src.kind = walls::kNone;
	g_pub.store(std::shared_ptr<const Pub>(std::move(p)));
	logf("walls: stage %d - %s%s", stage, d.what.c_str(), extra.c_str());
}

// the background job: decide again, build a generated map when it is new
void run(int stage)
{
	const Decision d = decide(stage);
	const auto cur = g_pub.load();
	if (cur && cur->stage == stage && cur->d == d)
		return; // nothing changed
	if (d.kind != walls::kGenerated)
		return publish(stage, d, nullptr, "");
	const ULONGLONG t0 = GetTickCount64();
	std::string source;
	const auto o = csf::outline_for_stage(d.id, false, &source);
	if (!o)
	{
		Decision none = d;
		none.kind = walls::kNone, none.what += " - but its outline could not be built (" + source + ")";
		return publish(stage, none, nullptr, "");
	}
	auto m = std::make_shared<walls::Map>();
	const std::string text = stlay::to_walls_text(*o, d.id);
	if (!m->load_text(text))
	{
		Decision none = d;
		none.kind = walls::kNone, none.what += " - but the map read back empty";
		return publish(stage, none, nullptr, "");
	}
	bool inf = false;
	const auto *lv = m->find(d.id, &inf);
	size_t phases = 0, edges = 0;
	if (lv)
		for (const walls::Level &l : *lv)
			for (const walls::Phase &p : l.phases)
				++phases, edges += p.e.size();
	char b[200];
	if (inf)
		snprintf(b, sizeof b, " (no walls: an open stage; %llu ms)", GetTickCount64() - t0);
	else
		snprintf(b, sizeof b, " (%zu levels / areas, %zu break states, %zu edges; %llu ms)", lv ? lv->size() : 0, phases, edges, GetTickCount64() - t0);
	publish(stage, d, std::move(m), b);
}

// game thread (walls::Tracker::set_stage, every frame): the published answer for this stage
walls::Source source(int stage)
{
	g_want.store(stage, std::memory_order_relaxed);
	const auto p = g_pub.load();
	if (p && p->stage == stage)
		return p->src;
	walls::Source none;
	none.kind = walls::kNone, none.gen = ~0ull; // not decided yet (the first frame of a stage): no walls for a moment
	return none;
}

// worker loop (main.cpp, every ~15 ms)
void tick()
{
	static ULONGLONG last = 0;
	const ULONGLONG now = GetTickCount64();
	const int want = g_want.load(std::memory_order_relaxed);
	if (want < 0 || now - last < 250)
		return;
	const auto cur = g_pub.load();
	if (cur && cur->stage == want && now - last < 1000 && !cur->d.pending)
		return; // the same stage: decided again once a second (F1 changes, the scan's results)
	last = now;
	if (g_busy.exchange(true))
		return;
	std::thread([want] {
		run(want);
		g_busy = false;
	}).detach();
}

void install()
{
	walls::g_source = &source;
	walls::g_on_break = [](int stage, const char *level, const char *phase) {
		static ULONGLONG last = 0; // two Ghosts (Ghost VS Ghost) see the same break: one line
		static std::string last_what;
		const std::string what = std::to_string(stage) + level + phase;
		if (what == last_what && GetTickCount64() - last < 3000)
			return;
		last = GetTickCount64(), last_what = what;
		logf("walls: stage %d - a wall break seen: %s now %s", stage, level, phase);
	};
	logf("walls: custom stages - same layout = the surveyed map, own layout = read from the stage's files, unreadable = none");
}

} // namespace swall
