// Cycles the 16-bit sight flags preset (0x24 -> 0x21c -> 0x1e -> restored -> 0x04); resets if modified externally.
std::bitset<16> g_sightFlagsMask, g_origSight;

void SightToggle() {
    unsigned* f = &AsGameObj(*g_gameObjectRef)->sightFlags;
    std::bitset<16> cur(*f & 0xffff);
    switch (g_sightState) {
    case -1:
        g_origSight = cur;
        g_sightFlagsMask = cur;
        g_sightFlagsMask.reset(10);
        g_sightFlagsMask |= std::bitset<16>(0x24);
        g_sightState = 1;
        *f = (int)(short)g_sightFlagsMask.to_ulong();
        return;
    case 1:
        if (cur == g_sightFlagsMask) {
            g_sightFlagsMask.reset(10);
            g_sightFlagsMask |= std::bitset<16>(0x21c);
            g_sightState = 2;
            *f = (int)(short)g_sightFlagsMask.to_ulong();
            return;
        }
        g_sightState = -1;
        return;
    case 2:
        if (cur == g_sightFlagsMask) {
            g_sightFlagsMask.reset(10);
            g_sightFlagsMask |= std::bitset<16>(0x1e);
            g_sightState = 3;
            *f = (int)(short)g_sightFlagsMask.to_ulong();
            return;
        }
        g_sightState = -1;
        return;
    case 3:
        if (cur == g_sightFlagsMask) {
            g_sightFlagsMask = g_origSight;
            g_sightState = 0;
            *f = (int)(short)g_origSight.to_ulong();
            return;
        }
        g_sightState = -1;
        return;
    case 0:
        if (cur != g_sightFlagsMask) { g_sightState = -1; return; }
        g_sightFlagsMask.reset(10);
        g_sightFlagsMask |= std::bitset<16>(0x4);
        g_sightState = 1;
        *f = (int)(short)g_sightFlagsMask.to_ulong();
        return;
    default:
        return;
    }
}

void CreateDefaultHotkeys(const char* iniPath) {
    std::vector<Hotkey> recs = {
        Hotkey(std::string("fullbright"),  VK_INSERT, true, false),
        Hotkey(std::string("sight"),       VK_PAUSE,  true, false),
        Hotkey(std::string("autoclicker"), VK_SCROLL, true, false),
        Hotkey(std::string("showui"),      VK_HOME,   true, true),
        Hotkey(std::string("aimbot"),      VK_HOME,   true, false),
    };
    for (Hotkey h : recs) {
        Hotkey* p = new Hotkey(h);
        p->Load(iniPath);
    }
}

static unsigned CidOf(const char* p, int n) {
    unsigned crc = 0xFFFFFFFFu;
    for (const char* e = p + n; p != e; ++p) crc = (crc << 8) ^ g_cidTable16[(crc >> 24) ^ *p];
    return crc;
}

// CID reverser (compile-time opt-in, see Help): searches the 32-digit hex hashes for one whose CID equals the
// configured target-cid and returns its counter in *found. It takes a while, so holding F12 during launch skips it.
static constexpr bool kEnableCidReverser = false;

static bool ReverseCid(const unsigned int* table, unsigned long target, unsigned long* found) {
    if (GetKeyState(VK_F12) & 0x8000) return false;
    for (unsigned n = 0; n != ~0u; ++n) {
        unsigned crc = 0xFFFFFFFFu;
        for (int i = 0; i < 32; ++i)
            crc = (crc << 8) ^ table[(crc >> 24) ^ (unsigned char)(i < 8 ? "0123456789abcdef"[(n >> (4 * i)) & 0xF] : '0')];
        if (crc == target) { *found = n; return true; }
    }
    return false;
}

void LoadConfig() {
    Log("%s Loading config");
    g_config.Load();

    g_cheatEnabled = g_config.GetBool("cheat-enabled");
    g_enableSpoof = g_config.GetBool("spoofer-enabled");

    // md5-hash == "1" persists the freshly generated hashBuf; "0" uses it for this session only.
    strcpy_s(g_activeHashStr, 0x21, g_config.Get("md5-hash", std::string()).c_str());
    g_safeguard  = g_config.GetBool("safeguard");
    g_fontScale  = g_config.GetFloat("font-size");
    g_uiAutoStart  = g_config.GetBool("autoinject-ui");
    if (strcmp(g_activeHashStr, "1") == 0) {
        Log("%s Hash is '1', replacing the hash in config with auto-generated one: %s", g_config.hashBuf);
        std::string fresh(g_config.hashBuf);
        std::string key("md5-hash");
        g_config.Set(key, fresh);
    }
    if (strcmp(g_activeHashStr, "0") == 0 || strcmp(g_activeHashStr, "1") == 0)
        sprintf_s(g_activeHashStr, g_config.hashBuf);

    unsigned long targetCid = g_config.GetULong("target-cid");
    if (kEnableCidReverser) {
        g_spoofTargetCidCfg = targetCid;
        ReverseCid(g_cidTableWide, g_spoofTargetCidCfg, &g_savedCid);
    }
    strcpy_s(g_cachedHashHex, 0x21, g_config.Get("cached-hash", std::string()).c_str());

    CreateDefaultHotkeys(g_config.path.c_str());

    if (strcmp(g_activeHashStr, "") != 0)
        Log("%s Current hash: %s ; corresponds to CID: %u", g_activeHashStr, CidOf(g_activeHashStr, 32));
    Log("%s Config Initialized");
}

static inline bool IsName(const char* s, const char* lit) { if (s) return strcmp(s, lit) == 0; return false; }

bool __fastcall RunHotkey(const Hotkey& h) {
    Log("%s [info] Parsing key %s, hotkey: %s", KeyName(h.vk_code), h.section.c_str());
    if (IsName(h.section.c_str(), "fullbright")) {
        ByondGameObj* o = AsGameObj(*g_gameObjectRef);
        if (!g_fullBright) { g_storedLightByte = o->lightLevel; o->lightLevel = 100; }
        else if (o->lightLevel == 'd') o->lightLevel = g_storedLightByte;
        g_fullBright = !g_fullBright;
        Log("%s [info] HK Fullbright toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "aimbot")) {
        g_autoAim = !g_autoAim;                Log("%s [info] HK Aimbot toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "autoclicker")) {
        g_autoClickMode = !g_autoClickMode;          Log("%s [info] HK Autoclicker toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "showui")) {
        g_uiVisible = !g_uiVisible;          Log("%s [info] HK UI toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "sight")) {
        SightToggle();                       Log("%s [info] HK sight toggled");
        return h.block_input;
    }
    return false;
}

