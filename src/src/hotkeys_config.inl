// ---- 1000b830: "sight" state machine on a 16-bit field at +0x21c of the game object ------------
// Cycles the field through preset values 0x24 -> 0x04 -> 0x21c -> 0x1e -> restored; any unexpected
// change by the game resets the machine to 0xff (start). Values read straight from the decompile.
// Round 79: rewritten from the original's bytes: case blocks in the order -1, 1, 2, 3, 0 (the jump table's targets), constant
// state stores, the -1 case built from the masked cur, every test a memcmp of the 4-byte field (case 0's reduces to a dword compare).
void SightToggle() {
    unsigned* f = &AsGameObj(*g_gameObjOn)->sightFlags;
    unsigned cur = *f & 0xffff;
    switch (g_sightState) {
    case -1:
        g_sightSavedFlag = cur;
        g_theSightCur = (cur & 0xfffffbff) | 0x24;
        g_sightState = 1;
        *f = (int)(short)g_theSightCur;
        return;
    case 1:
        if (!memcmp(&cur, &g_theSightCur, 4)) {
        g_theSightCur = (g_theSightCur & 0xfffffbff) | 0x21c;
        g_sightState = 2;
        *f = (int)(short)g_theSightCur;
            return;
        }
        g_sightState = -1;
        return;
    case 2:
        if (!memcmp(&cur, &g_theSightCur, 4)) {
        g_theSightCur = (g_theSightCur & 0xfffffbff) | 0x1e;
        g_sightState = 3;
        *f = (int)(short)g_theSightCur;
            return;
        }
        g_sightState = -1;
        return;
    case 3:
        if (!memcmp(&cur, &g_theSightCur, 4)) {
        g_theSightCur = g_sightSavedFlag;
        g_sightState = 0;
        *f = (int)(short)g_sightSavedFlag;
            return;
        }
        g_sightState = -1;
        return;
    case 0:
        if (memcmp(&cur, &g_theSightCur, 4) != 0) { g_sightState = -1; return; }
        g_theSightCur = (g_theSightCur & 0xfffffbff) | 4;
        g_sightState = 1;
        *f = (int)(short)g_theSightCur;
        return;
    default:
        return;
    }
}

// FUN_1000b9e0 (1472 B, out of line): five records built as temporaries (name std::string, vk, flags: 1 = block_input,
// 0x101 = block_input + shift), copied into a std::vector<Hotkey>, then each is copied again, heap-allocated and Load()ed.
// Defaults: fullbright Insert, sight Pause, autoclicker Scroll Lock, showui Shift+Home, aimbot Home.
void CreateDefaultHotkeys(const char* iniPath) {   // path arrives in ecx (original read it from [ebp-14h])
    std::vector<Hotkey> recs = {
        Hotkey(std::string("fullbright"),  0x2d, true, false),   // Insert
        Hotkey(std::string("sight"),       0x13, true, false),   // Pause   ("Toggle Vision")
        Hotkey(std::string("autoclicker"), 0x91, true, false),   // Scroll Lock
        Hotkey(std::string("showui"),      0x24, true, true),    // Shift+Home (hide/show GUI)
        Hotkey(std::string("aimbot"),      0x24, true, false),   // Home (toggle click redirection)
    };
    for (Hotkey h : recs) {
        Hotkey* p = new Hotkey(h);
        p->Load(iniPath);                     // FUN_10006850 (thiscall)
    }
}

static unsigned CidOf(const char* p, int n) {
    unsigned crc = 0xFFFFFFFFu;
    for (const char* e = p + n; p != e; ++p) crc = (crc << 8) ^ g_cidTable16[(crc >> 24) ^ *p];
    return crc;
}

// FUN_1000bfa0
void LoadConfig() {
    Log("%s Loading config");
    g_bCfg.Load();                                                     // FUN_10004280 (locate / create / read)

    g_cheatEnabled = g_bCfg.GetBool("cheat-enabled");                  // DAT_1005b0a3
    bSpoofEnabled = g_bCfg.GetBool("spoofer-enabled");                // DAT_1005b0a9

    // md5-hash -> g_curSpoofHash (strcpy_s, 0x21). "1" rewrites the config value to the hash that Config::InitDefaults generated for this launch
    // (Config::hashBuf, 0x1005b718; the log text says "auto-generated"); "0" and "1" both use that fresh hash.
    // Round 81: the default is an inline temporary (built first, destroyed last: right-to-left argument order).
    strcpy_s(g_curSpoofHash, 0x21, g_bCfg.Get("md5-hash", std::string()).c_str());
    g_safeguard  = g_bCfg.GetBool("safeguard");                        // DAT_1005be44
    g_fontScale  = g_bCfg.GetFloat("font-size");                       // FUN_10004cf0 (std::stof) -> DAT_1005b0ac; key 0x1004b10c
    g_uiAutoStart  = g_bCfg.GetBool("autoinject-ui");                  // DAT_1005be43; key literal 0x1004b118 (hyphen; Ghidra label shows '_')
    if (strcmp(g_curSpoofHash, "1") == 0) {
        Log("%s Hash is '1', replacing the hash in config with auto-generated one: %s", g_bCfg.hashBuf);   // round 81: the original passes hashBuf
        // The key is a named string (round 64): the original has only the const& _Try_emplace instance (0x10010b90); a
        // temporary key (vals["md5-hash"]) instantiated the rvalue one (+496 B) and kept _Rehash_for_1 out of line.
        std::string fresh(g_bCfg.hashBuf);
        std::string key("md5-hash");
        g_bCfg.Set(key, fresh);
    }
    if (strcmp(g_curSpoofHash, "0") == 0 || strcmp(g_curSpoofHash, "1") == 0)
        sprintf_s(g_curSpoofHash, g_bCfg.hashBuf);   // FUN_10010ab0 = sprintf_s<33>; round 81: the hash itself is the format (2 pushes in the original)

    g_bCfg.GetULong("target-cid");                                     // FUN_10004b40; result unused
    strcpy_s(g_lastCachedHash, 0x21, g_bCfg.Get("cached-hash", std::string()).c_str());   // DAT_1005be9c

    CreateDefaultHotkeys(g_bCfg.path.c_str());                                           // FUN_1000b9e0

    if (strcmp(g_curSpoofHash, "") != 0)
        Log("%s Current hash: %s ; corresponds to CID: %u", g_curSpoofHash, CidOf(g_curSpoofHash, 32));
    Log("%s Config Initialized");
}

// ---- 1000c8c0: run the action bound to a hotkey; returns the record's block_input flag --------
// Round 202: the 4.7.1662 helper (`strcmp(a, b) == 0`, its 0x1000DA20) with a null test added as `if (s) return ...;
// return false;`. This shape (not `s && !strcmp`, which every other spelling canonicalises to) gives RunHotkey the
// original's allocation: h memory-homed, test 1 walking &h.section, test 2's base made at the log's c_str join.
static inline bool IsName(const char* s, const char* lit) { if (s) return strcmp(s, lit) == 0; return false; }

bool __fastcall RunHotkey(const Hotkey& h) {
    // Round 202: no alias (round 83's `n` retired): every use reads h.section; with the null test above this is the
    // original byte for byte (4.7.1662 = the same text without the null test, facts/r202_rhold.py).
    Log("%s [info] Parsing key %s, hotkey: %s", KeyName(h.vk_code), h.section.c_str());
    // Every test re-reads h.section.c_str() and treats a null pointer as "no match" (test/je before each inlined
    // strcmp in the original, round 61).
    if (IsName(h.section.c_str(), "fullbright")) {
        // Toggle a client-side display byte at +0x221 of the game object: force 100 ('d'), restore on 2nd press.
        ByondGameObj* o = AsGameObj(*g_gameObjOn);
        if (!fullbright) { g_savedLightByteVar = o->lightLevel; o->lightLevel = 100; }
        else if (o->lightLevel == 'd') o->lightLevel = g_savedLightByteVar;
        fullbright = !fullbright;
        Log("%s [info] HK Fullbright toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "aimbot")) {
        g_aimbot5 = !g_aimbot5;                Log("%s [info] HK Aimbot toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "autoclicker")) {
        g_curAutoclick = !g_curAutoclick;          Log("%s [info] HK Autoclicker toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "showui")) {       // literal at 0x1004b5f0 (verified)
        g_uiVisible = !g_uiVisible;          Log("%s [info] HK UI toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "sight")) {
        SightToggle();                       Log("%s [info] HK sight toggled");
        return h.block_input;
    }
    return false;
}

