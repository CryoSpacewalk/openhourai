// Safeguard: refuse targets whose type safeguardLevel exceeds the game object's safeguardLimit.
static bool SafeguardBlocks() {
    ObjRef r = AsObjRef(&g_lastClick);
    int* t = LookupObject(r);
    return t && (int)AsTypeRec(t)->safeguardLevel > (int)AsGameObj(*g_gameObjectRef)->safeguardLimit;
}

static void RememberClick(ClickEvent* e) {
    ByondClickParams* c = AsClick(e);
    g_clickedXCoord = c->x; g_recentClickYCell = c->y; g_lastClick = AsClickRef(c);
}

bool IsFriend(int kind, int id) {
    return std::any_of(g_friends.begin(), g_friends.end(), [=](unsigned long long v) {
        return CidKind(v) == kind && CidId(v) == id;
    });
}

static bool SafeguardAllows(ObjRef r) {
    if (g_safeguard) {
        int* t = LookupObject(r);
        if (t) return AsTypeRec(t)->safeguardLevel <= (int)AsGameObj(*g_gameObjectRef)->safeguardLimit;
    }
    return true;
}

static bool SafeguardBlocksTarget(Wrapper* w) {
    if (g_safeguard) {
        int* t = LookupObject(w->ref);
        if (t && (AsTypeRec(t)->safeguardFlags & 0x30) != 0) return true;
        if (t && (AsTypeRec(t)->minHealthLevel < 10 || !SafeguardAllows(w->ref))) return true;
    }
    return false;
}

// Finds the nearest eligible mob around (x, y) and replays the five click stages on it.
bool RedirectClick(int x, int y, bool timed, unsigned char mods, unsigned long long exempt) {
    if (x == -1 || y == -1) return false;
    if ((char)exempt != 1) exempt = 0;
    if (g_needTarget && !(g_lastSelId | g_lastSelKind)) return false;
    long long player = 0;
    ReadPlayerCid(&player);
    player >>= 32;
    long long now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    if ((long long)g_nextClickBase >= now - g_clickDelayMs && timed) return false;
    std::vector<std::pair<int, Wrapper*>> cands;
    for (int i = -g_redirectRadius; i < g_redirectRadius + 1; i++) {
        for (int j = -g_redirectRadius; j < g_redirectRadius + 1; j++) {
            auto& col = g_spatialGrid[x + i];
            for (Wrapper* const& w : col[y + j]) {
                int dx = std::abs((short)(!w->disp ? 0 : w->disp->x) - x);
                int dy = std::abs((short)(!w->disp ? 0 : w->disp->y) - y);
                if ((char)w->kind == 1 && (w->CidI64() >> 32) != player &&
                    (!g_aliveOnly || (w->disp && HpInRange(w->disp)))) {
                    int score = dy + dx + 1;
                    if (exempt != 0 && w->CidU64() == exempt)
                        score = dy + dx;
                    cands.push_back({score, w});
                }
            }
        }
    }
    std::sort(cands.begin(), cands.end());
    for (auto c : cands) {
        Wrapper* w = c.second;
        if (!((g_lastSelId | g_lastSelKind) == 0 || (g_lastSelKind == (unsigned)w->kind && g_lastSelId == (unsigned)w->id))) continue;
        if (std::find(g_friends.begin(), g_friends.end(), w->CidU64()) != g_friends.end()) continue;
        if (SafeguardBlocksTarget(w)) continue;
        ClickRec ev;
        int kind = w->kind, id = w->id;
        short ey = !w->disp ? 0 : (unsigned short)w->disp->y;
        short ex = !w->disp ? 0 : (unsigned short)w->disp->x;
        short r1 = (short)(std::rand() % 9) + 12;
        short r2 = (short)(std::rand() % 9) + 12;
        ev.kind = kind; ev.id = id; ev.paramType = 3; ev.mx = ex; ev.my = ey; ev.flags = 1;
        ev.mods = 0; ev.pad15 = 0; ev.stage = 0; ev.pad17 = 0;
        ev.window = "mapwindow.map"; ev.reserved1c = 0;
        ev.tileX = ex; ev.tileY = ey; ev.iconX = r1; ev.iconY = r2; ev.iconX2 = r1; ev.iconY2 = r2;
        ev.screenTileX = (short)(ex - *g_selfX + 8); ev.screenTileY = (short)(ey - *g_playerTileY + 8); ev.screenOffX = r1; ev.screenOffY = r2;
        ev.reserved34 = 0; ev.reserved38 = 0; ev.reserved3c = 0; ev.reserved40 = 0;
        auto* e = reinterpret_cast<ClickEvent*>(&ev);
        origMouseMoveCmd((int)g_gameObjectRef, 0, e);
        oEnterTileTarget((int)g_gameObjectRef, 0, e);
        ev.mods = mods; ev.pad15 = 0; ev.stage = 2; ev.pad17 = 0;
        oGenMouseDownFn((int)g_gameObjectRef, 0, e);
        ev.mx = 0; ev.my = 0; ev.paramType = 0; ev.flags = 0x10001; ev.stage = 1;
        oGenMouseUp((int)g_gameObjectRef, 0, e);
        ev.stage = 3;
        oMouseClick((int)g_gameObjectRef, 0, e);
        g_nextClickBase = (unsigned long long)now;
        return true;
    }
    return false;
}

// Read-only variant of RedirectClick starting from the last clicked cell.
unsigned long long PickAimbotTarget(unsigned long long last) {
    last = AsCidU64(&g_lastClick);
    short y = g_recentClickYCell;
    short x = g_clickedXCoord;
    if ((short)x == -1 || (short)y == -1) return 0;
    if ((char)last != 1) last = 0;
    if (g_needTarget && !(g_lastSelId | g_lastSelKind)) return 0;
    long long player = 0;
    ReadPlayerCid(&player);
    player >>= 32;
    std::vector<std::pair<int, Wrapper*>> cands;
    for (int i = -g_redirectRadius; i < g_redirectRadius + 1; i++) {
        for (int j = -g_redirectRadius; j < g_redirectRadius + 1; j++) {
            for (Wrapper* w : g_spatialGrid[(short)x + i][(short)y + j]) {
                int dx = std::abs((short)(!w->disp ? 0 : w->disp->x) - (int)(short)x);
                int dy = std::abs((short)(!w->disp ? 0 : w->disp->y) - (int)(short)y);
                if ((char)w->kind == 1 && (w->CidI64() >> 32) != player &&
                    (!g_aliveOnly || (w->disp && HpInRange(w->disp)))) {
                    int score = dy + dx + 1;
                    if (last != 0 && w->CidU64() == last) score = dy + dx;
                    cands.push_back({score, w});
                }
            }
        }
    }
    std::sort(cands.begin(), cands.end());
    for (auto c : cands) {
        Wrapper* w = c.second;
        if (!((g_lastSelId | g_lastSelKind) == 0 || (g_lastSelKind == (unsigned)w->kind && g_lastSelId == (unsigned)w->id))) continue;
        if (std::find(g_friends.begin(), g_friends.end(), w->CidU64()) != g_friends.end()) continue;
        if (SafeguardBlocksTarget(w)) continue;
        return w->CidU64();
    }
    return 0;
}

static std::vector<Wrapper*> BuildPlanes() {
    std::vector<Wrapper*> planes;
    short cnt = (short)AsWorld(g_mapWorld)->planeCount;
    for (int i = 0; i < cnt; i++) {
        ByondDisplayRec* rec = &AsWorld(g_mapWorld)->records[i];
        Wrapper* w = new Wrapper(rec);
        planes.push_back(w);
    }
    return planes;
}

void BuildFrameObjects() {
    unsigned nPlanesU = AsWorld(g_mapWorld)->planeCount;
    g_curMobs.clear(); g_objsFlag.clear();
    for (Wrapper* w : gPlanes) if (w) { --g_trackedWrappersLive; delete w; }
    gPlanes.clear();
    for (auto& col : g_spatialGrid) for (auto& cell : col.second) cell.second.clear();
    g_spatialGrid.clear();
    for (Wrapper* w : gAllObjs) if (w) { --g_trackedWrappersLive; delete w; }
    gAllObjs.clear();

    gPlanes = BuildPlanes();

    std::unordered_set<unsigned long long> seen;
    for (int p = 0, np = (short)nPlanesU; p < np; p++) {
        ByondDisplayRec* plane = &AsWorld(g_mapWorld)->records[p];
        short first = plane->firstObj;
        short last  = plane->lastObj;
        for (int i = first; i < last; i++) {
            Wrapper* w = new Wrapper(&AsWorld(g_mapWorld)->records[i]);
            if (((char)w->kind == 1 || (char)w->kind == 2) && !w->typeRec) { --g_trackedWrappersLive; delete w; continue; }
            gAllObjs.push_back(w);
            if ((char)w->kind < 3) {
                if ((char)w->kind == 1) g_curMobs.push_back(w);
                else if ((char)w->kind == 2) g_objsFlag.push_back(w);
                unsigned long long key = w->CidU64();
                if (seen.insert(key).second) {
                    if (w->GetX() == -1 || w->GetY() == -1) continue;
                    g_spatialGrid[w->GetX()][w->GetY()].push_back(w);
                }
            }
        }
    }
    if (gMobSortActive)
        std::sort(g_curMobs.begin(), g_curMobs.end(), [](Wrapper* a, Wrapper* b) {
            return a->CidI64() < b->CidI64();
        });
}

void FramePass() {
    auto tStart = std::chrono::steady_clock::now();
    auto tBuild = std::chrono::steady_clock::now();
    BuildFrameObjects();
    auto tBuilt = std::chrono::steady_clock::now();
    g_buildTimer.Add((double)(tBuilt - tBuild).count() / 1000.0);
    uint64_t aimTarget = 0;
    if (g_autoClickMode && (!g_holdPrimaryEnabled || g_haveCursor) && (!g_needTarget || (g_lastSelId | g_lastSelKind)))
        RedirectClick(*g_selfX, *g_playerTileY, true, 1, 0);
    if (g_autoAim && (!g_holdSideMouseReq || g_mouse45Held) && g_hlAimbotEnabled)
        aimTarget = PickAimbotTarget(0);

    if (g_fullBright || g_sightState != -1) {
        // Clear lightMaskField on "Light Mask" planes.
        for (Wrapper* e : gPlanes) {
            if (NameHas(e, "Light Mask"))
                if (int* t = LookupObject(e->ref)) AsTypeRec(t)->lightMaskField = 0;
        }
        // Fullbright: fade lighting planes and dim the "LIGHTING" overlay.
        if (g_fullBright) {
            for (Wrapper* e : gPlanes) {
                bool lightingPlane =
                    (NameIs(e, "") && e->disp && e->disp->planeKind == 2) || IsLightingPlaneName(e);
                if (lightingPlane && e->disp) e->disp->alpha = 0x7f;
                if (NameHas(e, "LIGHTING") && e->disp && e->disp->planeKind == 4)
                    e->disp->colorMatrix = g_darkMatrixPtr;
            }
        }
    }

    bool anyHighlight = g_disableCloak || (g_lastSelId | g_lastSelKind) || aimTarget || g_hlFriends;
    if (anyHighlight) {
        for (Wrapper* m : g_curMobs) {
            if (m->GetAlpha() <= 0x7f && g_disableCloak) m->SetAlpha(0x8c);
            if (g_lastSelKind == (unsigned)m->kind && g_lastSelId == (unsigned)m->id && m->disp)
                m->disp->colorFx = gSelectedFxTint;
            if (m->CidU64() == aimTarget && m->disp)
                m->disp->colorFx = g_colAimbot;
            if (g_hlFriends && std::find(g_friends.begin(), g_friends.end(), m->CidU64()) != g_friends.end() && m->disp)
                m->disp->colorFx = g_highlightFriend;
        }
    }
    auto tEnd = std::chrono::steady_clock::now();
    g_tickTimerClock.Add((double)(tEnd - tStart).count() / 1000.0);
}

