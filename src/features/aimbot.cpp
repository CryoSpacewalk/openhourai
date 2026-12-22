#include "features/aimbot.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <unordered_set>
#include <utility>
#include <vector>

#include "byond/offsets.h"
#include "core/timers.h"
#include "features/state.h"
#include "ui/overlay.h"

bool SafeguardBlocks() {
    if (!g_gameObjectRef || !*g_gameObjectRef) return false;
    ByondTypeRec* t = LookupObject(g_lastClick.ref);
    return t && static_cast<int>(t->safeguardLevel) > static_cast<int>((*g_gameObjectRef)->safeguardLimit);
}

void RememberClick(ClickEvent* e) {
    ByondClickParams* c = AsClick(e);
    g_clickedXCoord = c->x;
    g_recentClickYCell = c->y;
    g_lastClick = c->cid;
}

bool SafeguardAllows(Cid r) {
    if (g_safeguard && g_gameObjectRef && *g_gameObjectRef) {
        ByondTypeRec* t = LookupObject(r);
        if (t) return static_cast<int>(t->safeguardLevel) <= static_cast<int>((*g_gameObjectRef)->safeguardLimit);
    }
    return true;
}

bool SafeguardBlocksTarget(Wrapper* w) {
    if (g_safeguard) {
        ByondTypeRec* t = LookupObject(w->ref);
        if (t && t->IsFlagged()) return true;
        if (t && (t->HasLowHealth() || !SafeguardAllows(w->ref))) return true;
    }
    return false;
}

SafeguardStatus CheckSafeguard(Cid r) {
    if (!g_safeguard) return SafeguardStatus::Allowed;
    ByondTypeRec* type = LookupObject(r);
    if (!type) return SafeguardStatus::Allowed;
    if (type->IsFlagged()) return SafeguardStatus::Flagged;
    if (type->HasLowHealth()) return SafeguardStatus::LowHealth;
    return SafeguardAllows(r) ? SafeguardStatus::Allowed : SafeguardStatus::Blocked;
}

bool RedirectClick(int x, int y, bool timed, unsigned char mods, unsigned long long exempt) {
    if (x == -1 || y == -1) return false;
    if (static_cast<char>(exempt) != 1) exempt = 0;
    if (g_needTarget && !(g_selected.id | g_selected.kind)) return false;

    long long player = 0;
    ReadPlayerCid(&player);
    player >>= 32;

    const long long now =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
            .count();
    if (timed && static_cast<long long>(g_nextClickBase) >= now - g_clickDelayMs)
        return false;

    std::vector<std::pair<int, Wrapper*>> cands;
    for (int i = -g_redirectRadius; i <= g_redirectRadius; i++) {
        for (int j = -g_redirectRadius; j <= g_redirectRadius; j++) {
            for (Wrapper* w : g_spatialGrid[x + i][y + j]) {
                const int dx = std::abs(w->GetX() - x);
                const int dy = std::abs(w->GetY() - y);
                if (static_cast<char>(w->kind) == 1 && (w->CidI64() >> 32) != player &&
                    (!g_aliveOnly || (w->disp && HpInRange(w->disp)))) {
                    int score = dy + dx + 1;
                    if (exempt != 0 && w->CidU64() == exempt)
                        score = dy + dx;
                    cands.push_back({ score, w });
                }
            }
        }
    }

    std::sort(cands.begin(), cands.end());
    Wrapper* w = nullptr;
    for (const auto& c : cands) {
        Wrapper* m = c.second;
        if (!((g_selected.id | g_selected.kind) == 0 || (g_selected.kind == m->kind && g_selected.id == m->id)))
            continue;
        if (std::find(g_friends.begin(), g_friends.end(), m->CidU64()) != g_friends.end())
            continue;
        if (SafeguardBlocksTarget(m))
            continue;
        w = m;
        break;
    }
    if (!w) return false;

    ClickRec ev{};
    const short ey = w->GetY();
    const short ex = w->GetX();
    const short r1 = static_cast<short>(std::rand() % 9) + 12;
    const short r2 = static_cast<short>(std::rand() % 9) + 12;

    ev.kind = w->kind;
    ev.id = w->id;
    ev.paramType = 3;
    ev.mx = ex;
    ev.my = ey;
    ev.flags = 1;
    ev.window = "mapwindow.map";
    ev.tileX = ex;
    ev.tileY = ey;
    ev.iconX = r1;
    ev.iconY = r2;
    ev.iconX2 = r1;
    ev.iconY2 = r2;
    ev.screenTileX = static_cast<short>(ex - *g_selfX + 8);
    ev.screenTileY = static_cast<short>(ey - *g_playerTileY + 8);
    ev.screenOffX = r1;
    ev.screenOffY = r2;

    auto* e = reinterpret_cast<ClickEvent*>(&ev);
    oMouseMovedCommand(g_gameObjectRef, nullptr, e);
    oOnHoverFunc(g_gameObjectRef, nullptr, e);

    ev.mods = mods;
    ev.stage = 2;
    oGenMouseDownCommand(g_gameObjectRef, nullptr, e);

    ev.mx = 0;
    ev.my = 0;
    ev.paramType = 0;
    ev.flags = 0x10001;
    ev.stage = 1;
    oGenMouseUp(g_gameObjectRef, nullptr, e);

    ev.stage = 3;
    oGenClickCommand(g_gameObjectRef, nullptr, e);

    g_nextClickBase = static_cast<unsigned long long>(now);
    return true;
}

// Read-only variant of RedirectClick starting from the last clicked cell.
unsigned long long PickAimbotTarget(unsigned long long last) {
    last = g_lastClick.CidU64();
    const short y = g_recentClickYCell;
    const short x = g_clickedXCoord;
    if (x == -1 || y == -1) return 0;
    if (static_cast<char>(last) != 1) last = 0;
    if (g_needTarget && !(g_selected.id | g_selected.kind)) return 0;

    long long player = 0;
    ReadPlayerCid(&player);
    player >>= 32;

    std::vector<std::pair<int, Wrapper*>> cands;
    for (int i = -g_redirectRadius; i <= g_redirectRadius; i++) {
        for (int j = -g_redirectRadius; j <= g_redirectRadius; j++) {
            for (Wrapper* w : g_spatialGrid[x + i][y + j]) {
                const int dx = std::abs(w->GetX() - x);
                const int dy = std::abs(w->GetY() - y);
                if (static_cast<char>(w->kind) == 1 && (w->CidI64() >> 32) != player &&
                    (!g_aliveOnly || (w->disp && HpInRange(w->disp)))) {
                    int score = dy + dx + 1;
                    if (last != 0 && w->CidU64() == last)
                        score = dy + dx;
                    cands.push_back({ score, w });
                }
            }
        }
    }

    std::sort(cands.begin(), cands.end());
    for (const auto& c : cands) {
        Wrapper* w = c.second;
        if (!((g_selected.id | g_selected.kind) == 0 || (g_selected.kind == w->kind && g_selected.id == w->id)))
            continue;
        if (std::find(g_friends.begin(), g_friends.end(), w->CidU64()) != g_friends.end())
            continue;
        if (SafeguardBlocksTarget(w))
            continue;
        return w->CidU64();
    }
    return 0;
}

void BuildFrameObjects() {
    const short nPlanes = static_cast<short>(g_mapWorld->planeCount);
    g_curMobs.clear();
    g_curObjVec.clear();
    for (Wrapper* w : g_framePlanes) delete w;
    g_framePlanes.clear();
    for (auto& col : g_spatialGrid)
        for (auto& cell : col.second)
            cell.second.clear();
    g_spatialGrid.clear();
    for (Wrapper* w : g_wrappers) delete w;
    g_wrappers.clear();

    g_framePlanes = BuildPlanes();

    std::unordered_set<unsigned long long> seen;
    for (int p = 0; p < nPlanes; p++) {
        ByondDisplayRec* plane = &g_mapWorld->records[p];
        const short first = plane->firstObj;
        const short last = plane->lastObj;
        for (int i = first; i < last; i++) {
            auto* w = new Wrapper(&g_mapWorld->records[i]);
            if ((static_cast<char>(w->kind) == 1 || static_cast<char>(w->kind) == 2) && !w->typeRec) {
                delete w;
                continue;
            }
            g_wrappers.push_back(w);
            if (static_cast<char>(w->kind) < 3) {
                if (static_cast<char>(w->kind) == 1)      g_curMobs.push_back(w);
                else if (static_cast<char>(w->kind) == 2) g_curObjVec.push_back(w);

                const unsigned long long key = w->CidU64();
                if (seen.insert(key).second) {
                    if (w->GetX() == -1 || w->GetY() == -1) continue;
                    g_spatialGrid[w->GetX()][w->GetY()].push_back(w);
                }
            }
        }
    }

    if (g_sortMobsByIdFlag) {
        std::sort(g_curMobs.begin(), g_curMobs.end(), [](Wrapper* a, Wrapper* b) {
            return a->CidI64() < b->CidI64();
        });
    }
}

void FramePass() {
    const auto tStart = std::chrono::steady_clock::now();
    const auto tBuild = std::chrono::steady_clock::now();
    BuildFrameObjects();
    const auto tBuilt = std::chrono::steady_clock::now();
    g_buildTimer.Add(static_cast<double>((tBuilt - tBuild).count()) / 1000.0);

    unsigned long long aimTarget = 0;
    if (g_autoClickMode && (!g_holdPrimaryEnabled || g_haveCursor) &&
        (!g_needTarget || (g_selected.id | g_selected.kind))) {
        RedirectClick(*g_selfX, *g_playerTileY, true, 1, 0);
    }
    if (g_autoAim && (!g_holdSideMouseReq || g_mouse45Held) && g_hlAimbotEnabled)
        aimTarget = PickAimbotTarget(0);

    if (g_fullBright || g_sightState != -1) {
        for (Wrapper* e : g_framePlanes) {
            if (NameHas(e, "Light Mask")) {
                if (ByondTypeRec* t = LookupObject(e->ref))
                    t->lightMaskField = 0;
            }
        }
        if (g_fullBright) {
            for (Wrapper* e : g_framePlanes) {
                const bool lightingPlane =
                    (NameIs(e, "") && e->disp && e->disp->planeKind == 2) || IsLightingPlaneName(e);
                if (lightingPlane && e->disp) e->disp->alpha = 0x7f;
                if (NameHas(e, "LIGHTING") && e->disp && e->disp->planeKind == 4)
                    e->disp->colorMatrix = g_darkMatrixPtr;
            }
        }
    }

    const bool anyHighlight = g_disableCloak || (g_selected.id | g_selected.kind) || aimTarget || g_hlFriends;
    if (anyHighlight) {
        for (Wrapper* m : g_curMobs) {
            if (m->GetAlpha() <= 0x7f && g_disableCloak) m->SetAlpha(0x8c);
            if (g_selected.kind == m->kind && g_selected.id == m->id && m->disp)
                m->disp->colorFx = g_selectHighlightTint;
            if (m->CidU64() == aimTarget && m->disp)
                m->disp->colorFx = g_colAimbot;
            if (g_hlFriends && std::find(g_friends.begin(), g_friends.end(), m->CidU64()) != g_friends.end() && m->disp)
                m->disp->colorFx = g_highlightFriend;
        }
    }

    const auto tEnd = std::chrono::steady_clock::now();
    g_tickTimerClock.Add(static_cast<double>((tEnd - tStart).count()) / 1000.0);
}
