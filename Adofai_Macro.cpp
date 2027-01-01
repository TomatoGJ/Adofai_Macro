// adofai_macro.cpp  -std=c++14
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <mmsystem.h>
#include <cstdio>
#include <fcntl.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <thread>
#include <atomic>
#include <mutex>
#include <iomanip>
#include <cctype>
#include <ctime>
#include "nlohmann_json.hpp"
#pragma comment(lib, "winmm.lib")
using json = nlohmann::json;

#define ADOF_DEBUG_MAP 0

// ===================== Data =====================
struct KeyEvent {
    double t = 0.0;
    double downT = 0.0;
    double upT = 0.0;
    int ch = 0;
    WORD vk = 0;
    bool needShift = false;
    bool isHold = false;
    bool skip = false;
};

struct Action {
    std::string type;
    long long floor = 0;
    double bpm = 0.0, mult = 0.0, duration = 0.0;
    long long countdownTicks = 0;
    std::string planets;
    bool enabled = false;   // [AutoPlay] AutoPlayTiles 用
};
struct Level {
    std::vector<double> ang;
    std::vector<bool>   midspin;
    double bpm = 100.0;
    std::vector<Action> actions;
    std::vector<long long> origPrefix;
};

struct DebugBlock {
    int i = 0;
    double thetaCur = 0, thetaNext = 0;
    double delta = 0, alpha = 0;
    bool reversed = false;
    int planets = 2;
    bool midspin = false;
    double bpm = 0, beat = 0;
    double segT = 0, T_before = 0, T_after = 0;
    double holdDur = 0, pauseAdd = 0;
    std::string actions;
    int ch = 0;
    WORD vk = 0;
    bool needShift = false;
    bool isHold = false;
    bool skip = false;
    bool autoPlay = false;    // [AutoPlay]
    bool holdAutoEnd = false; 
    double downT = 0, upT = 0;
};
struct DebugPlanEvent {
    double t = 0;
    WORD vk = 0;
    DWORD flags = 0;
    bool isShift = false;
    int keyIdx = -1;
};
struct DebugInfo {
    double bpm0 = 0;
    int N = 0;
    int planetsInit = 2;
    double pitch = 100;
    double holdSec = 0;
    bool enableHold = false;
    std::vector<DebugBlock> blocks;
    std::vector<DebugPlanEvent> events;
};

struct MacroResult {
    std::vector<KeyEvent> keys;
    double totalTime = 0.0;
    DebugInfo dbg;
};

static const std::string KEYMAP_DEFAULT_STR = "q23ro-=\\axc ',.l";
static std::vector<WORD> g_keymap;
static std::vector<WORD> g_keymapDefault;
static std::vector<bool> g_keymapShift;
static std::atomic<bool> g_listening{false};

// ===================== Math =====================
static double normDelta(double d) {
    d = std::fmod(d, 360.0);
    if (d > 180.0)  d -= 360.0;
    if (d < -180.0) d += 360.0;
    return d;
}
static double rawAlpha(double a, double b, bool rev) {
    double delta = normDelta(b - a);
    if (std::fabs(delta) < 1e-9) return 180.0;
    if (std::fabs(std::fabs(delta) - 180.0) < 1e-9) return 360.0;
    return rev ? 180.0 + delta : 180.0 - delta;
}

// ===================== JSON helper =====================
static std::string fixJson(const std::string& jsonStr) {
    std::string result;
    result.reserve(jsonStr.length() + 16);
    bool inString = false, escaped = false;
    for (size_t i = 0; i < jsonStr.length(); ++i) {
        char c = jsonStr[i];
        if (inString) {
            if (escaped) escaped = false;
            else if (c == '\\') escaped = true;
            else if (c == '"') inString = false;
            result += c;
            continue;
        }
        if (c == '"') { inString = true; result += c; continue; }

        if (c == ',') {
            size_t j = i + 1;
            while (j < jsonStr.length() && std::isspace((unsigned char)jsonStr[j])) j++;
            if (j < jsonStr.length() && (jsonStr[j] == '}' || jsonStr[j] == ']')) {
                // skip trailing comma
            } else {
                result += c;
            }
            continue;
        }

        result += c;

        if (c == ']' || c == '}') {
            size_t j = i + 1;
            while (j < jsonStr.length() && std::isspace((unsigned char)jsonStr[j])) j++;
            if (j < jsonStr.length() && (jsonStr[j] == '"' || jsonStr[j] == '[' || jsonStr[j] == '{')) {
                result += ',';
            }
        }
    }
    return result;
}

// ===================== Parse =====================
static bool parseLevel(const std::wstring& path, Level& lv, std::string& err) {
    FILE* fp = _wfopen(path.c_str(), L"rb");
    if (!fp) { err = "cannot open file"; return false; }
    std::string content;
    char buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) content.append(buf, n);
    fclose(fp);

    try {
        std::string cleaned = fixJson(content);
        json j;
        try {
            j = json::parse(cleaned);
        } catch (const std::exception& e) {
            err = std::string("JSON parse error: ") + e.what();
            return false;
        }

        lv.ang.clear(); lv.midspin.clear(); lv.actions.clear();
        lv.origPrefix.clear();
        lv.origPrefix.push_back(0);

        if (j.contains("angleData") && j["angleData"].is_array()) {
            for (const auto& e : j["angleData"]) {
                if (!e.is_number()) continue;
                double v = e.get<double>();
                if (std::fabs(v - 999.0) < 1e-9) {
                    if (!lv.midspin.empty()) lv.midspin.back() = true;
                    lv.origPrefix.push_back(lv.origPrefix.back() + 1);
                } else {
                    lv.ang.push_back(v);
                    lv.midspin.push_back(false);
                    lv.origPrefix.push_back(lv.origPrefix.back());
                }
            }
        } else if (j.contains("pathData") && j["pathData"].is_string()) {
            static const std::map<char,double> m = {
                {'p',15},{'J',30},{'E',45},{'T',60},{'o',75},{'U',90},
                {'q',105},{'G',120},{'Q',135},{'H',150},{'W',165},{'L',180},
                {'x',195},{'N',210},{'Z',225},{'F',240},{'V',255},{'D',270},
                {'Y',285},{'B',300},{'C',315},{'M',330},{'A',345},{'R',0}
            };
            std::string pd = j["pathData"].get<std::string>();
            for (char c : pd) {
                if (c == '!') {
                    if (!lv.midspin.empty()) lv.midspin.back() = true;
                    lv.origPrefix.push_back(lv.origPrefix.back() + 1);
                    continue;
                }
                auto it = m.find(c);
                if (it != m.end()) {
                    lv.ang.push_back(it->second);
                    lv.midspin.push_back(false);
                    lv.origPrefix.push_back(lv.origPrefix.back());
                } else {
                    lv.origPrefix.push_back(lv.origPrefix.back());
                }
            }
        } else { err = "no angleData/pathData"; return false; }

        if (j.contains("settings") && j["settings"].is_object())
            lv.bpm = j["settings"].value("bpm", 100.0);

        if (j.contains("actions") && j["actions"].is_array()) {
            for (const auto& a : j["actions"]) {
                Action ac;
                ac.type  = a.value("eventType", "");
                ac.floor = a.value("floor", 0LL);
                if (ac.type == "SetSpeed") {
                    std::string st = a.value("speedType", "Bpm");
                    if (st == "Bpm") ac.bpm = a.value("beatsPerMinute", 0.0);
                    else if (st == "Multiplier" || st == "BpmMultiplier")
                        ac.mult = a.value("bpmMultiplier", 1.0);
                } else if (ac.type == "Pause") {
                    ac.duration       = a.value("duration", 0.0);
                    ac.countdownTicks = a.value("countdownTicks", 0LL);
                } else if (ac.type == "Hold") {
                    ac.duration = a.value("duration", 0.0);
                } else if (ac.type == "MultiPlanet") {
                    ac.planets = a.value("planets", "TwoPlanets");
                } else if (ac.type == "AutoPlayTiles") {   // [AutoPlay]
                    ac.enabled = a.value("enabled", false);
                }
                lv.actions.push_back(ac);
            }
        }

        long long origLen = (long long)lv.origPrefix.size() - 1;
        for (auto& a : lv.actions) {
            long long raw = a.floor;
            if (a.floor >= 1 && a.floor <= origLen) {
                long long before = lv.origPrefix[(size_t)a.floor];
                a.floor -= before;
            }
            if (a.floor < 1 || a.floor > (long long)lv.ang.size())
                a.floor = -1;
#if ADOF_DEBUG_MAP
            if (a.type == "Twirl")
                fprintf(stderr, "[MAP] raw=%lld -> mapped=%lld (prefix=%lld, origLen=%lld)\n",
                        raw, a.floor,
                        (raw >= 1 && raw <= origLen) ? lv.origPrefix[(size_t)raw] : -1LL,
                        origLen);
#endif
        }
        return true;
    } catch (const std::exception& e) {
        err = std::string("JSON parse error: ") + e.what();
        return false;
    }
}

// ===================== Build macro =====================
static MacroResult buildMacro(const Level& lv, double pitch, bool enableHold) {
    MacroResult res;
    const int N = (int)lv.ang.size();
    if (N < 2) return res;
    if (pitch <= 0) pitch = 100.0;
    double speed = pitch / 100.0;

    res.dbg.bpm0 = lv.bpm;
    res.dbg.N = N;
    res.dbg.planetsInit = 2;
    res.dbg.pitch = pitch;
    res.dbg.enableHold = enableHold;

    std::map<long long, std::vector<Action>> actMap;
    for (const auto& a : lv.actions)
        if (a.floor >= 1) actMap[a.floor].push_back(a);

    std::vector<bool> isHoldFloor(N, false);
    for (int i = 0; i < N - 1; ++i) {
        long long floorCur = (long long)i + 1;
        if (actMap.count(floorCur))
            for (const auto& ac : actMap[floorCur])
                if (ac.type == "Hold") { isHoldFloor[i] = true; break; }
    }

    std::vector<bool> isAutoFloor(N, false);
    std::vector<bool> autoStateAtFloor((size_t)N + 1, false);
    {
        bool autoOn = false;
        auto applyAuto = [&](long long f) {
            auto it = actMap.find(f);
            if (it == actMap.end()) return;
            for (const auto& ac : it->second)
                if (ac.type == "AutoPlayTiles") autoOn = ac.enabled;
        };
        applyAuto(1);
        autoStateAtFloor[1] = autoOn;
        for (int i = 0; i < N - 1; ++i) {
            applyAuto((long long)i + 2);
            autoStateAtFloor[(size_t)i + 2] = autoOn;
            isAutoFloor[i] = autoOn;
        }
    }

    double bpm = lv.bpm;
    bool reversed = false;
    int planets = 2;
    double T = 0.0;
    size_t keyIdx = 0;

    auto applyPlanet = [&](double alpha) -> double {
        if (planets == 3) {
            alpha -= 60.0;
            if (alpha < 0.0) alpha += 360.0;
            if (std::fabs(alpha) < 1e-9) alpha = 360.0;
        }
        return alpha;
    };

    const size_t kmSize = g_keymap.empty() ? 1 : g_keymap.size();

    for (int i = 0; i < N - 1; ++i) {
        long long floorCur = (long long)i + 1;

        bool hasHold = isHoldFloor[i];
        double holdDur = 0.0;

        if (actMap.count(floorCur)) {
            for (const auto& ac : actMap[floorCur]) {
                if (ac.type == "Twirl") reversed = !reversed;
                else if (ac.type == "MultiPlanet") {
                    if (ac.planets == "ThreePlanets") planets = 3;
                    else planets = 2;
                } else if (ac.type == "SetSpeed") {
                    if (ac.bpm > 0) bpm = ac.bpm;
                    else if (ac.mult > 0) bpm *= ac.mult;
                }
            }
            for (const auto& ac : actMap[floorCur])
                if (ac.type == "Hold") holdDur = ac.duration;
        }

        double beat = 60.0 / bpm;
        double segT = 0.0;
        double dbgAlpha = 0.0;

        if (lv.midspin[i]) {
            double prev = (i > 0) ? lv.ang[i - 1] : lv.ang[i];
            double mid  = lv.ang[i];
            double nxt  = lv.ang[i + 1];
            double aF2M = rawAlpha(prev, mid, reversed);
            double aF2N = rawAlpha(prev, nxt, reversed);
            double alphaDiff = aF2N - aF2M;
            if (alphaDiff < 0) alphaDiff += 360.0;
            if (std::fabs(alphaDiff) < 1e-9) alphaDiff = 360.0;
            segT = (alphaDiff / 180.0) * beat;
            dbgAlpha = alphaDiff;
        } else {
            double alpha = rawAlpha(lv.ang[i], lv.ang[i + 1], reversed);
            alpha = applyPlanet(alpha);
            segT = (alpha / 180.0) * beat;
            dbgAlpha = alpha;
        }

        double pauseAdd = 0.0;
        if (actMap.count(floorCur))
            for (const auto& ac : actMap[floorCur])
                if (ac.type == "Pause") pauseAdd += ac.duration * beat;

        if (holdDur > 0) segT += beat * 2.0 * holdDur;
        segT += pauseAdd;
        segT /= speed;

        double T_before = T;
        T += segT;

        KeyEvent ke;
        ke.t = T;

        size_t kmIdx = keyIdx % kmSize;
        ke.vk = g_keymap.empty() ? 0 : g_keymap[kmIdx];
        ke.needShift = (kmIdx < g_keymapShift.size()) ? g_keymapShift[kmIdx] : false;
        ke.ch = (int)ke.vk;

        bool curAuto = isAutoFloor[i];
        bool nextIsHold = enableHold && (i + 1 < N - 1)
                       && isHoldFloor[i + 1] && !isAutoFloor[i + 1];
        bool holdStartsAtAutoEnd = (i + 1 >= 2)
            && isHoldFloor[i]
            && !autoStateAtFloor[(size_t)i + 1]
            && autoStateAtFloor[(size_t)i];

        if (curAuto) {
            ke.skip = true;
        } else if (holdStartsAtAutoEnd) {
            ke.skip = true;
        } else if (enableHold && hasHold) {
            ke.isHold = true;
            ke.downT = T_before;
            ke.upT = T;
            keyIdx++;
        } else if (nextIsHold) {
            ke.skip = true;
        } else {
            ke.skip = false;
            ke.downT = T;
            keyIdx++;
        }

        {
            DebugBlock db;
            db.i = i;
            db.thetaCur  = lv.ang[i];
            db.thetaNext = lv.ang[i + 1];
            db.reversed  = reversed;
            db.planets   = planets;
            db.midspin   = lv.midspin[i];
            db.bpm       = bpm;
            db.beat      = beat;
            db.segT      = segT;
            db.T_before  = T_before;
            db.T_after   = T;
            db.holdDur   = holdDur;
            db.pauseAdd  = pauseAdd;
            if (actMap.count(floorCur)) {
                std::ostringstream os;
                for (const auto& ac : actMap[floorCur]) {
                    os << ac.type;
                    if (ac.type == "SetSpeed") os << "(bpm=" << ac.bpm << ",mult=" << ac.mult << ")";
                    else if (ac.type == "Pause") os << "(dur=" << ac.duration << ",ticks=" << ac.countdownTicks << ")";
                    else if (ac.type == "Hold") os << "(dur=" << ac.duration << ")";
                    else if (ac.type == "MultiPlanet") os << "(" << ac.planets << ")";
                    else if (ac.type == "AutoPlayTiles") os << "(enabled=" << (ac.enabled ? "true" : "false") << ")";
                    os << "; ";
                }
                db.actions = os.str();
            }
            db.delta = normDelta(lv.ang[i + 1] - lv.ang[i]);
            db.alpha = dbgAlpha;
            db.ch     = ke.ch;
            db.vk     = ke.vk;
            db.needShift = ke.needShift;
            db.isHold = ke.isHold;
            db.skip   = ke.skip;
            db.autoPlay = curAuto;
            db.holdAutoEnd = holdStartsAtAutoEnd;
            db.downT  = ke.downT;
            db.upT    = ke.upT;
            res.dbg.blocks.push_back(db);
        }

        res.keys.push_back(ke);
    }
    res.totalTime = T;
    return res;
}

// ===================== Execute =====================
static std::atomic<bool> g_stop{false};
static std::atomic<bool> g_started{false};
static std::atomic<bool> g_busy{false};
static std::thread g_execThread;
static std::atomic<double> g_globalOffset{0.0};

struct ScheduledInput {
    double t;
    INPUT  in;
};

struct MacroPlan {
    std::vector<ScheduledInput> events;
    double totalTime = 0.0;
};

static void buildPlan(MacroResult& mr, MacroPlan& plan, double holdSec, bool /*debugEnable*/) {
    plan.events.clear();
    plan.totalTime = mr.totalTime;
    if (holdSec <= 0) holdSec = 0.0001;

    const size_t n = mr.keys.size();
    plan.events.reserve(n * 2 + 8);

    int curKeyIdx = -1;

    for (size_t i = 0; i < n; ++i) {
        if (mr.keys[i].skip) {
            continue;
        }
        curKeyIdx = (int)i;

        WORD key = mr.keys[i].vk;
        if (key == 0) continue;

        bool shift = mr.keys[i].needShift;

        auto push = [&](double t, WORD vkCode, DWORD flags, bool sh, bool shUp) {
            if (sh) {
                INPUT s = {}; s.type = INPUT_KEYBOARD; s.ki.wVk = VK_SHIFT;
                if (shUp) s.ki.dwFlags = KEYEVENTF_KEYUP;
                plan.events.push_back({t, s});
                DebugPlanEvent evs;
                evs.t = t;
                evs.vk = (WORD)VK_SHIFT;
                evs.flags = (DWORD)(shUp ? KEYEVENTF_KEYUP : 0);
                evs.isShift = true;
                evs.keyIdx = curKeyIdx;
                mr.dbg.events.push_back(evs);
            }
            INPUT k = {}; k.type = INPUT_KEYBOARD; k.ki.wVk = vkCode; k.ki.dwFlags = flags;
            plan.events.push_back({t, k});
            DebugPlanEvent ev;
            ev.t = t;
            ev.vk = vkCode;
            ev.flags = flags;
            ev.isShift = false;
            ev.keyIdx = curKeyIdx;
            mr.dbg.events.push_back(ev);
        };

        if (mr.keys[i].isHold) {
            push(mr.keys[i].downT, key, 0,               shift, false);
            push(mr.keys[i].upT,   key, KEYEVENTF_KEYUP, shift, true);
            continue;
        }

        double tDown = mr.keys[i].t;
        double hold = holdSec;
        size_t nx = i + 1;
        while (nx < n && mr.keys[nx].skip) nx++;
        if (nx < n) {
            double gap = mr.keys[nx].t - mr.keys[i].t;
            double cap = std::max(0.000001, gap * 0.8);
            if (hold > cap) hold = cap;
        }

        push(tDown,        key, 0,               shift, false);
        push(tDown + hold, key, KEYEVENTF_KEYUP, shift, true);
    }

    std::stable_sort(plan.events.begin(), plan.events.end(),
        [](const ScheduledInput& a, const ScheduledInput& b){ return a.t < b.t; });
}

// ---- debug dir / log ----
static std::wstring g_debugDir;
static std::atomic<int> g_logIndex{0};
static std::mutex g_logMutex;

static void ensureDebugDir() {
    if (g_debugDir.empty()) return;
    DWORD attr = GetFileAttributesW(g_debugDir.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES) {
        CreateDirectoryW(g_debugDir.c_str(), nullptr);
    }
}

static std::wstring makeLogName() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t buf[128];
    swprintf(buf, 128, L"%04d%02d%02d_%02d%02d%02d_debug.txt",
             st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    std::wstring name(buf);
    std::wstring path = g_debugDir + L"\\" + name;
    int k = 1;
    while (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
        swprintf(buf, 128, L"%04d%02d%02d_%02d%02d%02d_debug_%d.txt",
                 st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, k++);
        name = buf;
        path = g_debugDir + L"\\" + name;
    }
    g_logIndex.fetch_add(1);
    return name;
}

static void writeDebugLog(const MacroResult& mr, const MacroPlan& plan,
                          double holdSec, bool enableHold) {
    std::lock_guard<std::mutex> lk(g_logMutex);
    ensureDebugDir();
    if (g_debugDir.empty()) return;

    std::wstring name = makeLogName();
    std::wstring full = g_debugDir + L"\\" + name;

    FILE* fp = _wfopen(full.c_str(), L"wb");
    if (!fp) return;

    const DebugInfo& d = mr.dbg;
    fprintf(fp, "=== ADOFAI Macro Debug Log ===\n");
    fprintf(fp, "bpm0=%.6f N=%d planetsInit=%d pitch=%.6f holdSec=%.6f enableHold=%d\n",
            d.bpm0, d.N, d.planetsInit, d.pitch, holdSec, enableHold ? 1 : 0);
    fprintf(fp, "totalTime=%.6f keys=%zu planEvents=%zu\n\n",
            mr.totalTime, mr.keys.size(), plan.events.size());

    fprintf(fp, "--- Blocks (N-1=%zu) ---\n", d.blocks.size());
    for (const auto& b : d.blocks) {
        fprintf(fp, "[BLK %d] th=%.6f->%.6f delta=%.6f alpha=%.6f rev=%d pl=%d mid=%d\n",
                b.i, b.thetaCur, b.thetaNext, b.delta, b.alpha,
                b.reversed ? 1 : 0, b.planets, b.midspin ? 1 : 0);
        fprintf(fp, "        bpm=%.6f beat=%.6f segT=%.6f T=%.6f->%.6f\n",
                b.bpm, b.beat, b.segT, b.T_before, b.T_after);
        fprintf(fp, "        holdDur=%.6f pauseAdd=%.6f actions=[%s]\n",
                b.holdDur, b.pauseAdd, b.actions.c_str());
        fprintf(fp, "        vk=0x%02X needShift=%d isHold=%d skip=%d auto=%d holdAutoEnd=%d downT=%.6f upT=%.6f\n",
                b.vk, b.needShift ? 1 : 0, b.isHold ? 1 : 0, b.skip ? 1 : 0,
                b.autoPlay ? 1 : 0, b.holdAutoEnd ? 1 : 0, b.downT, b.upT);
    }

    fprintf(fp, "\n--- Plan Events (%zu) ---\n", d.events.size());
    for (const auto& e : d.events) {
        fprintf(fp, "[EV] t=%.6f vk=0x%02X flags=0x%08lX %s keyIdx=%d\n",
                e.t, e.vk, (unsigned long)e.flags,
                e.isShift ? "SHIFT" : ((e.flags & KEYEVENTF_KEYUP) ? "UP" : "DOWN"),
                e.keyIdx);
    }

    fclose(fp);
}

static void deleteDebugFiles() {
    if (g_debugDir.empty()) return;
    std::wstring pat = g_debugDir + L"\\*";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        std::wstring full = g_debugDir + L"\\" + name;
        DeleteFileW(full.c_str());
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static void executeMacro(MacroResult mr, double holdSec, bool debugEnable, bool enableHold) {
    if (mr.keys.empty()) return;

    MacroPlan plan;
    buildPlan(mr, plan, holdSec, debugEnable);
    if (plan.events.empty()) return;

    if (debugEnable) {
        writeDebugLog(mr, plan, holdSec, enableHold);
    }

    g_stop = false;
    g_started = false;
    g_globalOffset = 0.0;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);

    while (!g_stop && !g_started) {
        if (GetAsyncKeyState(VK_SPACE) & 0x8000) { g_started = true; break; }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if (g_stop || !g_started) return;

    auto base = std::chrono::high_resolution_clock::now();
    size_t idx = 0;
    const size_t n = plan.events.size();
    std::vector<INPUT> batch;
    batch.reserve(64);
    bool prevLeft = false, prevRight = false;

    while (idx < n && !g_stop) {
        auto now = std::chrono::high_resolution_clock::now();
        double el = std::chrono::duration<double>(now - base).count();

        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) { g_stop = true; break; }

        bool left  = (GetAsyncKeyState(VK_LEFT)  & 0x8000) != 0;
        bool right = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
        if (left  && !prevLeft)  g_globalOffset = g_globalOffset - 0.001;
        if (right && !prevRight) g_globalOffset = g_globalOffset + 0.001;
        prevLeft = left; prevRight = right;

        batch.clear();
        while (idx < n) {
            double t = plan.events[idx].t + g_globalOffset;
            if (el >= t) {
                batch.push_back(plan.events[idx].in);
                idx++;
            } else break;
        }
        if (!batch.empty())
            SendInput((UINT)batch.size(), batch.data(), sizeof(INPUT));

        if (idx >= n) break;

        double t = plan.events[idx].t + g_globalOffset;
        double remain = t - el;
        if (remain > 0.002)        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        else if (remain > 0.0002)  std::this_thread::yield();
    }

    if (!g_stop && idx < n) {
        batch.clear();
        for (; idx < n; ++idx) batch.push_back(plan.events[idx].in);
        if (!batch.empty())
            SendInput((UINT)batch.size(), batch.data(), sizeof(INPUT));
    }
}

// ===================== Keymap helpers =====================
static std::wstring vkDisplayName(WORD vk) {
    switch (vk) {
        case VK_SHIFT:   return L"[SHIFT]";
        case VK_CONTROL: return L"[CTRL]";
        case VK_MENU:    return L"[ALT]";
        case VK_LEFT:    return L"[LEFT]";
        case VK_RIGHT:   return L"[RIGHT]";
        case VK_UP:      return L"[UP]";
        case VK_DOWN:    return L"[DOWN]";
        case VK_SPACE:   return L"[SPACE]";
        case VK_RETURN:  return L"[ENTER]";
        case VK_ESCAPE:  return L"[ESC]";
        case VK_TAB:     return L"[TAB]";
        case VK_BACK:    return L"[BACKSPACE]";
        case VK_DELETE:  return L"[DEL]";
        case VK_HOME:    return L"[HOME]";
        case VK_END:     return L"[END]";
        case VK_PRIOR:   return L"[PGUP]";
        case VK_NEXT:    return L"[PGDN]";
        case VK_INSERT:  return L"[INS]";
        case VK_CAPITAL: return L"[CAPSLOCK]";
        case VK_NUMLOCK: return L"[NUMLOCK]";
        case VK_SCROLL:  return L"[SCROLLLOCK]";
        case VK_LWIN:    return L"[LWIN]";
        case VK_RWIN:    return L"[RWIN]";
        case VK_APPS:    return L"[APPS]";
        case VK_OEM_1:   return L"[;:]";
        case VK_OEM_PLUS:return L"[=+]";
        case VK_OEM_COMMA:return L"[<,]";
        case VK_OEM_MINUS:return L"[-_]";
        case VK_OEM_PERIOD:return L"[>. ]";
        case VK_OEM_2:   return L"[/?]";
        case VK_OEM_3:   return L"[`~]";
        case VK_OEM_4:   return L"[{[]";
        case VK_OEM_5:   return L"[\\|]";
        case VK_OEM_6:   return L"[}]";
        case VK_OEM_7:   return L"['\"]";
        default: break;
    }
    if (vk >= VK_F1 && vk <= VK_F12) {
        wchar_t b[16];
        swprintf(b, 16, L"[F%d]", vk - VK_F1 + 1);
        return b;
    }
    if (vk >= '0' && vk <= '9') return std::wstring(1, (wchar_t)vk);
    if (vk >= 'A' && vk <= 'Z') return std::wstring(1, (wchar_t)vk);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) {
        wchar_t b[16];
        swprintf(b, 16, L"[NUM%d]", vk - VK_NUMPAD0);
        return b;
    }
    wchar_t b[16];
    swprintf(b, 16, L"[VK_0x%02X]", vk);
    return b;
}

static void initDefaultKeymap() {
    g_keymapDefault.clear();
    g_keymapShift.clear();
    for (char c : KEYMAP_DEFAULT_STR) {
        SHORT vk = VkKeyScanA(c);
        if (vk == -1) { g_keymapDefault.push_back(0); g_keymapShift.push_back(false); continue; }
        g_keymapDefault.push_back((WORD)(vk & 0xFF));
        g_keymapShift.push_back((vk & 0x100) != 0);
    }
    g_keymap = g_keymapDefault;
    g_keymapShift.resize(g_keymap.size(), false);
}

// ===================== GUI =====================
static std::vector<std::wstring> g_files, g_names;
static int g_sel = -1;
static HWND g_list = nullptr, g_btnStart = nullptr, g_btnDir = nullptr, g_status = nullptr;
static HWND g_editPitch = nullptr, g_chkHold = nullptr, g_chkDebug = nullptr;
static HWND g_editHoldTime = nullptr;
static HWND g_radS = nullptr, g_radMs = nullptr, g_radUs = nullptr;
static HWND g_btnDelDebug = nullptr;
static HWND g_btnCustomKeymap = nullptr;
static HWND g_keymapBox = nullptr;
static HINSTANCE g_hInst = nullptr;
static std::wstring g_exeDir, g_rootDir;

// 监听线程相关
static std::thread g_listenThread;
static std::vector<WORD> g_captured;
static std::wstring g_capturedDisplay;

static bool isBackupName(const std::wstring& n) {
    std::wstring lower = n;
    for (auto& c : lower) c = towlower(c);
    size_t pos = lower.find_last_of(L"\\/");
    if (pos != std::wstring::npos) lower = lower.substr(pos + 1);
    return lower == L"backup.adofai";
}

static bool nameLess(const std::wstring& a, const std::wstring& b) {
    bool ba = isBackupName(a), bb = isBackupName(b);
    if (ba != bb) return !ba;
    std::wstring la = a, lb = b;
    for (auto& c : la) c = towlower(c);
    for (auto& c : lb) c = towlower(c);
    return la < lb;
}

static void recurseScan(const std::wstring& dir, const std::wstring& root,
                        std::vector<std::pair<std::wstring,std::wstring>>& out) {
    std::wstring pat = dir + L"\\*";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;
        std::wstring full = dir + L"\\" + name;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            recurseScan(full, root, out);
        } else {
            std::wstring lower = name;
            for (auto& c : lower) c = towlower(c);
            if (lower.size() >= 7 && lower.substr(lower.size() - 7) == L".adofai") {
                std::wstring rel = full.substr(root.size() + 1);
                out.push_back({ full, rel });
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static void scanDir(const std::wstring& root) {
    g_rootDir = root;
    g_files.clear(); g_names.clear();
    std::vector<std::pair<std::wstring,std::wstring>> tmp;
    recurseScan(root, root, tmp);
    std::sort(tmp.begin(), tmp.end(),
        [](const std::pair<std::wstring,std::wstring>& a,
           const std::pair<std::wstring,std::wstring>& b){
            return nameLess(a.second, b.second);
        });
    for (auto& p : tmp) { g_files.push_back(p.first); g_names.push_back(p.second); }
}

static void refreshList() {
    SendMessageW(g_list, LB_RESETCONTENT, 0, 0);
    for (auto& n : g_names)
        SendMessageW(g_list, LB_ADDSTRING, 0, (LPARAM)n.c_str());
    g_sel = -1;
}

static void sortAndRefresh() {
    std::vector<size_t> idx(g_names.size());
    for (size_t i = 0; i < idx.size(); ++i) idx[i] = i;
    std::sort(idx.begin(), idx.end(), [](size_t a, size_t b){
        return nameLess(g_names[a], g_names[b]);
    });
    std::vector<std::wstring> nf, nn;
    for (size_t k : idx) { nf.push_back(g_files[k]); nn.push_back(g_names[k]); }
    g_files.swap(nf); g_names.swap(nn);
    refreshList();
}

static void addSingleFile(const std::wstring& full) {
    std::wstring name = full;
    size_t pos = full.find_last_of(L"\\/");
    if (pos != std::wstring::npos) name = full.substr(pos + 1);
    std::wstring lower = name;
    for (auto& c : lower) c = towlower(c);
    if (lower.size() < 7 || lower.substr(lower.size() - 7) != L".adofai") return;
    for (auto& f : g_files) if (_wcsicmp(f.c_str(), full.c_str()) == 0) return;
    g_files.push_back(full);
    g_names.push_back(name);
    sortAndRefresh();
}

static std::wstring keymapDisplayString(const std::vector<WORD>& km) {
    std::wstring s;
    for (size_t i = 0; i < km.size(); ++i) {
        if (i) s += L" ";
        s += vkDisplayName(km[i]);
    }
    return s;
}

static void refreshKeymapBox() {
    if (!g_keymapBox) return;
    std::wstring s = keymapDisplayString(g_keymap);
    SetWindowTextW(g_keymapBox, s.c_str());
}

// ===================== Custom Keymap listener (background thread) =====================
static void listenThreadProc(HWND hwnd) {
    const int MAX_VK = 256;
    std::vector<bool> prevDown(MAX_VK, false);
    while (!g_stop && g_listening) {
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
            PostMessageW(hwnd, WM_APP + 3, 0, 0); 
            return;
        }
        for (int vk = 1; vk < MAX_VK; ++vk) {
            if (vk == VK_ESCAPE) continue;
            bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
            if (down && !prevDown[vk]) {
                PostMessageW(hwnd, WM_APP + 2, (WPARAM)vk, 0);
            }
            prevDown[vk] = down;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

static void customKeymapListen(HWND hwnd) {
    if (g_busy) {
        SetWindowTextW(g_status, L"Already running, press ESC first");
        return;
    }
    if (g_listening) {
        SetWindowTextW(g_status, L"Listening already active");
        return;
    }
    if (g_listenThread.joinable()) g_listenThread.join();

    g_captured.clear();
    g_capturedDisplay.clear();
    g_listening = true;

    SetWindowTextW(g_status, L"Listening... press keys, ESC to finish");
    SetWindowTextW(g_keymapBox, L"");
    SetFocus(hwnd);

    g_listenThread = std::thread([hwnd]() {
        listenThreadProc(hwnd);
    });
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_list = CreateWindowW(L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
            10, 10, 420, 340, hwnd, (HMENU)101, g_hInst, nullptr);
        g_btnStart = CreateWindowW(L"BUTTON", L"Start", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            10, 360, 100, 30, hwnd, (HMENU)102, g_hInst, nullptr);
        g_btnDir = CreateWindowW(L"BUTTON", L"Select Folder", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            120, 360, 120, 30, hwnd, (HMENU)104, g_hInst, nullptr);
        CreateWindowW(L"BUTTON", L"Select File", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            10, 400, 120, 30, hwnd, (HMENU)105, g_hInst, nullptr);
        CreateWindowW(L"BUTTON", L"Refresh", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            140, 400, 90, 30, hwnd, (HMENU)106, g_hInst, nullptr);
        g_btnDelDebug = CreateWindowW(L"BUTTON", L"Delete Debug", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            240, 400, 120, 30, hwnd, (HMENU)116, g_hInst, nullptr);

        CreateWindowW(L"STATIC", L"Pitch:", WS_CHILD | WS_VISIBLE,
            10, 440, 50, 25, hwnd, (HMENU)107, g_hInst, nullptr);
        g_editPitch = CreateWindowW(L"EDIT", L"100",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            60, 440, 80, 25, hwnd, (HMENU)108, g_hInst, nullptr);

        g_chkHold = CreateWindowW(L"BUTTON", L"Enable Hold",
            WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
            150, 440, 120, 25, hwnd, (HMENU)109, g_hInst, nullptr);

        g_chkDebug = CreateWindowW(L"BUTTON", L"Debug",
            WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
            280, 440, 80, 25, hwnd, (HMENU)110, g_hInst, nullptr);

        CreateWindowW(L"STATIC", L"HoldTime:", WS_CHILD | WS_VISIBLE,
            10, 480, 70, 25, hwnd, (HMENU)111, g_hInst, nullptr);
        g_editHoldTime = CreateWindowW(L"EDIT", L"100",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            85, 480, 70, 25, hwnd, (HMENU)112, g_hInst, nullptr);

        g_radS = CreateWindowW(L"BUTTON", L"s", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            165, 480, 40, 25, hwnd, (HMENU)113, g_hInst, nullptr);
        g_radMs = CreateWindowW(L"BUTTON", L"ms", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            210, 480, 45, 25, hwnd, (HMENU)114, g_hInst, nullptr);
        g_radUs = CreateWindowW(L"BUTTON", L"us", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            260, 480, 45, 25, hwnd, (HMENU)115, g_hInst, nullptr);
        SendMessageW(g_radUs, BM_SETCHECK, BST_CHECKED, 0);

        g_btnCustomKeymap = CreateWindowW(L"BUTTON", L"Custom Keymap",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            10, 520, 130, 30, hwnd, (HMENU)117, g_hInst, nullptr);

        g_status = CreateWindowW(L"EDIT", L"Select a level",
            WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL |
            ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
            150, 520, 210, 110, hwnd, (HMENU)103, g_hInst, nullptr);

        g_keymapBox = CreateWindowW(L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL |
            ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
            460, 10, 180, 440, hwnd, (HMENU)118, g_hInst, nullptr);

        HFONT hFont = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Consolas");
        SendMessageW(g_status, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageW(g_keymapBox, WM_SETFONT, (WPARAM)hFont, TRUE);

        scanDir(g_exeDir);
        refreshList();
        refreshKeymapBox();
        break;
    }
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == 101 && HIWORD(wp) == LBN_SELCHANGE) {
            g_sel = (int)SendMessageW(g_list, LB_GETCURSEL, 0, 0);
        } else if (id == 102 && HIWORD(wp) == BN_CLICKED) {
            if (g_listening) {
                SetWindowTextW(g_status, L"Listening active, press ESC first");
                break;
            }
            if (g_busy) {
                SetWindowTextW(g_status, L"Already running, press ESC first");
                break;
            }
            if (g_execThread.joinable()) g_execThread.join();
            if (g_sel < 0 || g_sel >= (int)g_files.size()) {
                SetWindowTextW(g_status, L"Select a level first");
                break;
            }
            SetWindowTextW(g_status, L"Parsing...");
            Level lv; std::string err;
            if (!parseLevel(g_files[g_sel], lv, err)) {
                std::wstring we(err.begin(), err.end());
                SetWindowTextW(g_status, we.c_str());
                MessageBoxW(hwnd, we.c_str(), L"Parse Error", MB_OK | MB_ICONERROR);
                break;
            }

            wchar_t pbuf[32] = {0};
            GetWindowTextW(g_editPitch, pbuf, 32);
            double pitch = _wtof(pbuf);
            if (pitch <= 0) pitch = 100.0;

            bool enableHold = (SendMessageW(g_chkHold,  BM_GETCHECK, 0, 0) == BST_CHECKED);
            bool debugEnable= (SendMessageW(g_chkDebug, BM_GETCHECK, 0, 0) == BST_CHECKED);

            wchar_t hbuf[32] = {0};
            GetWindowTextW(g_editHoldTime, hbuf, 32);
            double holdVal = _wtof(hbuf);
            if (holdVal <= 0) holdVal = 100.0;
            double holdSec;
            if (SendMessageW(g_radS, BM_GETCHECK, 0, 0) == BST_CHECKED) holdSec = holdVal;
            else if (SendMessageW(g_radMs, BM_GETCHECK, 0, 0) == BST_CHECKED) holdSec = holdVal / 1000.0;
            else holdSec = holdVal / 1000000.0;

            MacroResult mr = buildMacro(lv, pitch, enableHold);
            mr.dbg.holdSec = holdSec;
            if (mr.keys.empty()) { SetWindowTextW(g_status, L"Empty macro"); break; }

            SetWindowTextW(g_status, L"Press SPACE to start");
            g_stop = false;
            g_busy = true;
            g_execThread = std::thread([mr, hwnd, holdSec, debugEnable, enableHold]() mutable {
                executeMacro(mr, holdSec, debugEnable, enableHold);
                g_busy = false;
                PostMessageW(hwnd, WM_APP + 1, 0, 0);
            });
        } else if (id == 104 && HIWORD(wp) == BN_CLICKED) {
            BROWSEINFOW bi = {};
            bi.hwndOwner = hwnd;
            bi.lpszTitle = L"Select root folder";
            bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
            if (pidl) {
                wchar_t path[MAX_PATH];
                if (SHGetPathFromIDListW(pidl, path)) {
                    scanDir(path);
                    refreshList();
                    SetWindowTextW(g_status, L"Folder loaded");
                }
                CoTaskMemFree(pidl);
            }
        } else if (id == 105 && HIWORD(wp) == BN_CLICKED) {
            OPENFILENAMEW ofn = {};
            wchar_t file[MAX_PATH] = {0};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFilter = L"ADOFAI Files (*.adofai)\0*.adofai\0All Files\0*.*\0";
            ofn.lpstrFile = file;
            ofn.nMaxFile = MAX_PATH;
            ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            if (GetOpenFileNameW(&ofn)) {
                addSingleFile(file);
                SetWindowTextW(g_status, L"File added");
            }
        } else if (id == 106 && HIWORD(wp) == BN_CLICKED) {
            std::wstring root = g_rootDir.empty() ? g_exeDir : g_rootDir;
            scanDir(root);
            refreshList();
            SetWindowTextW(g_status, L"Refreshed");
        } else if (id == 116 && HIWORD(wp) == BN_CLICKED) {
            int r1 = MessageBoxW(hwnd,
                L"Clear all files in debug folder? (keep subfolders and debug itself)",
                L"Delete Debug", MB_YESNO | MB_ICONQUESTION);
            if (r1 != IDYES) break;
            int r2 = MessageBoxW(hwnd,
                L"Final confirm: this cannot be undone. Delete?",
                L"Delete Debug - Confirm", MB_YESNO | MB_ICONWARNING);
            if (r2 != IDYES) break;
            deleteDebugFiles();
            SetWindowTextW(g_status, L"Debug folder cleared");
        } else if (id == 117 && HIWORD(wp) == BN_CLICKED) {
            customKeymapListen(hwnd);
        }
        break;
    }
    case WM_APP + 1:
        SetWindowTextW(g_status, L"Done, select next");
        g_sel = -1;
        SendMessageW(g_list, LB_SETCURSEL, (WPARAM)-1, 0);
        break;
    case WM_APP + 2: {
        // 捕获一个键
        WORD vk = (WORD)wp;
        g_captured.push_back(vk);
        if (!g_capturedDisplay.empty()) g_capturedDisplay += L" ";
        g_capturedDisplay += vkDisplayName(vk);
        SetWindowTextW(g_keymapBox, g_capturedDisplay.c_str());
        break;
    }
    case WM_APP + 3: {
        // 结束监听
        g_listening = false;
        if (g_listenThread.joinable()) g_listenThread.join();
        if (g_captured.empty()) {
            MessageBoxW(hwnd, L"Keymap is empty, keep original keymap.", L"Custom Keymap", MB_OK | MB_ICONINFORMATION);
            refreshKeymapBox();
        } else {
            g_keymap = g_captured;
            g_keymapShift.assign(g_keymap.size(), false);
            refreshKeymapBox();
            SetWindowTextW(g_status, L"Keymap updated");
        }
        g_captured.clear();
        g_capturedDisplay.clear();
        break;
    }
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) g_stop = true;
        break;
    case WM_CLOSE:
        g_stop = true;
        g_listening = false;
        if (g_listenThread.joinable()) g_listenThread.join();
        if (g_execThread.joinable()) g_execThread.join();
        DestroyWindow(hwnd);
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    g_hInst = hInst;
    CoInitialize(nullptr);
    timeBeginPeriod(1);

    initDefaultKeymap();

    wchar_t buf[MAX_PATH];
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring p(buf);
    size_t pos = p.find_last_of(L"\\/");
    g_exeDir = (pos == std::wstring::npos) ? L"." : p.substr(0, pos);
    g_debugDir = g_exeDir + L"\\debug";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ADOFAIMacroWnd";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowW(L"ADOFAIMacroWnd", L"ADOFAI Macro",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME,
        CW_USEDEFAULT, CW_USEDEFAULT, 660, 720, nullptr, nullptr, hInst, nullptr);
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    CoUninitialize();
    timeEndPeriod(1);
    return 0;
}

/*
牛逼 
*/
