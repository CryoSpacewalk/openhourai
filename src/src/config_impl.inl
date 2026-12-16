#include <filesystem>

// ---- 10004130 --------------------------------------------------------------------------------------
// Decompile: file_status query; error codes ERROR_FILE_NOT_FOUND(2), PATH_NOT_FOUND(3), BAD_NETPATH(0x35),
// INVALID_NAME(0x7b) mean "does not exist"; any other failure throws filesystem_error (FUN_100040c0).
bool FileExists(const std::filesystem::path& p) {
    return std::filesystem::exists(p);
}

void Config::Load() {                            // FUN_10004280
    bool found = false;                          // [ebp-0x12]
    std::string exeDir = ExeDir();               // [ebp-0x90]
    char buf[MAX_PATH];                          // [ebp-0x1a0]
    sprintf(buf, "%s\\%s", exeDir.c_str(), dir.c_str());   // FUN_10001db0 = sprintf
    path = std::string(buf);                     // FUN_1000f5c0 move-assign
    InitDefaults();                              // FUN_10005030

    if (FileExists(buf)) {
        found = true;
    } else {
        Log("%s [error] Main config not found, attempting to create");
        WriteDefaults();
        Log("%s Checking created config location: %s", buf);
    }
    if (FileExists(buf) && !found) {
        found = true;
    } else if (!found) {
        Log("%s [error] Main config not created, switching to backup location");
        // Round 168: plain temporaries, as the author wrote them. LTCG would call both ~basic_string out of line here
        // (rounds 70/88/158); inline_decisions.txt (EMULATION) pins sites (2) and (3) of Config::Load inline, as the
        // original has them (0x1000462c, 0x100046a4). Byte-identical. Replaces round 88's HOURAI_FREE_STRING raw storage.
        sprintf_s(buf, "%s", BackupConfigPath(dir).c_str());   // FUN_10010a90
        path = std::string(buf);                     // FUN_1000f5c0 move-assign
        Log("%s Checking alternative config location: %s", buf);
        if (FileExists(buf)) {
            found = true;
        } else {
            Log("%s [error] Backup config not found, attempting to create");
            WriteDefaults();
            Log("%s Checking created config in backup location: %s", buf);
        }
    }
    if (!FileExists(buf) && !found)
        Log("%s [error] Backup config not created, fuck you, I guess");
    // legacy: INI still has [spoof] -> migrate
    DWORD n;
    // section name is a std::string temp; round 106: tmp scoped here shares [ebp-0x48] with the loop's spill (function
    // scope gave it its own slot below exeDir: frame +8)
    { char tmp[8]; std::string sp("spoof"); n = GetPrivateProfileSectionA(sp.c_str(), tmp, 8, path.c_str()); }
    if (n != 0) MigrateOldSpoofSection();
    vals.clear();
    for (auto& [k, v] : defs) {                  // read every known key
        char buf[0x40];
        GetPrivateProfileStringA(section.c_str(), k.c_str(), v.c_str(), buf, 0x40, path.c_str());
        vals[k] = std::string(buf);       // temp built first, then operator[] 10010b90 + move-assign
        Log("%s [Config] Reading key %s, value: %s", k.c_str(), buf);
    }
    FillMissing();
}

std::string Config::Get(const std::string& k, const std::string& dflt) {   // FUN_10004aa0
    if (vals.find(k) != vals.end())              // FNV-1a inline, bucket search 10012830, null -> end()
        return vals[k];                          // operator[] 10010b90, copy-construct 10009830
    return dflt;
}

unsigned long Config::GetULong(const std::string& k, unsigned long) {
    std::string v = Get(k, std::string());
    if (v.empty()) return 0;
    try { return std::stoul(v); } catch (...) { return 0; }
}

float Config::GetFloat(const std::string& k, float dflt) {
    std::string v = Get(k, std::string());
    if (v.empty()) return dflt;
    try { return std::stof(v); } catch (...) { return dflt; }
}

// GetBool/GetULong/GetFloat (FUN_10004ea0 / 10004b40 / 10004cf0): default is an empty temporary destroyed right after
// the call; an empty value gives false / 0 / dflt without parsing.
bool Config::GetBool(const std::string& k, bool) {
    std::string v = Get(k, std::string());
    if (v.empty()) return false;
    return v != "0";                             // traits compare 10012ae0 against "0" (DAT_1004b098), result ^ 1
}

// FUN_10004fb0 (118 B, out of line): store a setting in the value map and persist it under [<section>] in the INI.
void Config::Set(const std::string& k, const std::string& v) {
    vals[k] = v;
    WritePrivateProfileStringA(section.c_str(), k.c_str(), v.c_str(), path.c_str());
}

// FUN_10005030: default value for every known key. md5-hash is "%08x%08x%08x%08x" of four consecutive
// std::mt19937 outputs (seeded with one std::random_device value) written into hashBuf first.
// Round 65: byte-identical. The nine defaults are plain blocks in the function body (value string first, key second,
// defs[k] = v). The round-61 __forceinline helper gave the same code shape but used more of LTCG's per-function inline
// budget, so the string frees of copies 7 and 8 stayed out of line.
void Config::InitDefaults() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<unsigned> dist;               // _Rng_from_urng wrapper (FUN_10012b80)
    // FUN_10010ab0 = sprintf_s<33> (array overload, size 0x21 folded; round 64); arguments are evaluated right to left.
    sprintf_s(hashBuf, "%08x%08x%08x%08x", dist(rng), dist(rng), dist(rng), dist(rng));
    { std::string v("1"); std::string k("cfg-ver"); defs[k] = v; }
    { std::string v("1"); std::string k("spoofer-enabled"); defs[k] = v; }
    { std::string v("1"); std::string k("cheat-enabled"); defs[k] = v; }
    { std::string v(hashBuf); std::string k("md5-hash"); defs[k] = v; }
    { std::string v("0"); std::string k("target-cid"); defs[k] = v; }
    { std::string v(""); std::string k("cached-hash"); defs[k] = v; }
    { std::string v("0"); std::string k("safeguard"); defs[k] = v; }
    { std::string v("1.0"); std::string k("font-size"); defs[k] = v; }
    { std::string v("1"); std::string k("autoinject-ui"); defs[k] = v; }
}

void Config::WriteDefaults() const {            // FUN_10005a90
    if (path.empty()) return;                   // tests +0x10 = path.size() (verified in the disassembly)
    for (auto& [key, value] : defs)
        WritePrivateProfileStringA(section.c_str(), key.c_str(), value.c_str(), path.c_str());
}

// Inlined into FillMissing (its only caller): the default arrives as a std::string temporary ("undefined", SSO) that
// is destroyed only after the result string is built, as in the original's EH-state order.
static std::string ReadIniString(const std::string& sec, const std::string& key, const std::string& dflt,
                                 const std::string& file) {
    char buf[0x40];
    GetPrivateProfileStringA(sec.c_str(), key.c_str(), dflt.c_str(), buf, 0x40, file.c_str());
    return std::string(buf);
}

void Config::FillMissing() {                    // FUN_10005b10: write defaults for keys absent from the INI
    for (auto& [key, value] : defs) {            // key and &value both taken at the top of each iteration
        std::string v = ReadIniString(section, key, "undefined", path);
        if (v == "undefined") {                  // inlined: size 9 + 'unde','fine','d'
            Log("%s [Config] Missing key %s", key.c_str());
            WritePrivateProfileStringA(section.c_str(), key.c_str(), value.c_str(), path.c_str());
        }
    }
}

void Config::MigrateOldSpoofSection() {         // FUN_10005d70 (runs when the INI still has a [spoof] section)
    Log("%s [Config] Migrating old config");
    // Four unrolled copies in the original (no loop, no table): read [spoof] <key>, store it in vals[key] (value string
    // built first, key string second, lvalue copy-assign through operator[]), then write it to [<section>] <key>.
    // Round 225 (M3 Phase 0): four plain blocks (like InitDefaults), retiring the [[msvc::forceinline]] lambda emulation.
    char buf[0x40];                                // one buffer shared by the four copies
    {
        GetPrivateProfileStringA("spoof", "spoofer-enabled", "1", buf, 2, path.c_str());
        std::string v(buf);
        std::string k("spoofer-enabled");
        vals[k] = v;
        WritePrivateProfileStringA(section.c_str(), k.c_str(), v.c_str(), path.c_str());
    }
    {
        GetPrivateProfileStringA("spoof", "md5-hash", "", buf, 0x21, path.c_str());
        std::string v(buf);
        std::string k("md5-hash");
        vals[k] = v;
        WritePrivateProfileStringA(section.c_str(), k.c_str(), v.c_str(), path.c_str());
    }
    {
        GetPrivateProfileStringA("spoof", "target-cid", "", buf, 0xb, path.c_str());
        std::string v(buf);
        std::string k("target-cid");
        vals[k] = v;
        WritePrivateProfileStringA(section.c_str(), k.c_str(), v.c_str(), path.c_str());
    }
    {
        GetPrivateProfileStringA("spoof", "cached-hash", "", buf, 0x21, path.c_str());
        std::string v(buf);
        std::string k("cached-hash");
        vals[k] = v;
        WritePrivateProfileStringA(section.c_str(), k.c_str(), v.c_str(), path.c_str());
    }
    WritePrivateProfileStringA("spoof", nullptr, nullptr, path.c_str());  // delete old sections
    WritePrivateProfileStringA("dei",   nullptr, nullptr, path.c_str());
}

// Inlined into Load: HKCU\Software\Dantom\BYOND "userpath", environment-expanded, + '\\' + dir; empty if absent.
// Two return paths, so the result is move-constructed from p (the decompile copies local_70 into local_40).
static std::string BackupConfigPath(const std::string& dir) {
    HKEY k;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Dantom\\BYOND", 0, KEY_READ, &k) != 0) return std::string();
    BYTE raw[MAX_PATH]; DWORD n = MAX_PATH;
    if (RegQueryValueExA(k, "userpath", nullptr, nullptr, raw, &n) != 0) { RegCloseKey(k); return std::string(); }
    RegCloseKey(k);
    char out[MAX_PATH];
    ExpandEnvironmentStringsA((LPCSTR)raw, out, MAX_PATH);
    std::string p = out;
    if (p.back() != '\\') p += '\\';                // 1000f450 push_back
    p += dir;                                       // 1000fdf0 append
    return p;
}

// Round 69: defined right after Config::MigrateOldSpoofSection, before struct Hotkey, with a literal initializer.
// Constant-initialized (same .data image, atexit-only initializer 0x10001350), but the literal makes the front end
// instantiate basic_string(const char*) here: the original places that instance (0x10006450, and _Construct
// 0x10006490) right after MigrateOldSpoofSection. Definition order (= initializer order) unchanged.
std::string gCaptureName = "";                              // DAT_1005b6d0  name of the binding being edited


#include "hotkeyrec.h"

// Global containers + highlight objects (moved out of console.cpp in round 58; included by tu_a.cpp before Hotkey::Load).
// Containers, in the original's initializer order (0x10001350..0x100015c0, before g_bCfg). Constant-initialized ones
// (strings, vectors) only register their destructor; the unordered_map and the map allocate their sentinel nodes.
struct Hotkey;
std::unordered_map<std::string, Hotkey*> gHotkeyMap;     // 0x1005c1f0
std::vector<Hotkey*> g_bHotkeyList;                        // 0x1005c1e4
std::vector<Wrapper*> g_curMobs;                                // 0x1005c228 (kind 1)
std::vector<Wrapper*> gAllObjs;                             // 0x1005c1d0
std::vector<Wrapper*> g_objsFlag;                                // 0x1005c21c (kind 2)
std::vector<Wrapper*> gPlanes;                              // 0x1005c238
// g_grid_3 .. g_mColSelected: containers_late.inc (round 69).


