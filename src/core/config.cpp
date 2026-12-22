#include "core/config.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <random>

#include "core/console.h"
#include "core/hotkeys.h"
#include "features/state.h"

Config g_config;

static std::string ExeDir() {
    char p[MAX_PATH];
    memset(p, 0, MAX_PATH);
    GetModuleFileNameA(nullptr, p, MAX_PATH);
    std::string::size_type pos = std::string(p).find_last_of("\\/");
    return std::string(p).substr(0, pos);
}

static std::string BackupConfigPath(const std::string& dir);

bool FileExists(const std::filesystem::path& p) {
    return std::filesystem::exists(p);
}

static inline void JoinPath(char* b, const char* fmt, const std::string& a, const std::string& d) {
    sprintf(b, fmt, a.c_str(), d.c_str());
}
static inline void AssignPath(std::string& p, const char* b) { p = std::string(b); }
static inline void CopyBackupStr(char (&b)[MAX_PATH], const char* fmt, const char* s) { sprintf_s(b, fmt, s); }
static inline DWORD ReadSpoofSectionSize(const std::string& p, const char* secName) {
    char tmp[8];
    std::string sp(secName);
    return GetPrivateProfileSectionA(sp.c_str(), tmp, 8, p.c_str());
}
static inline bool MainExists(const char* b) { return FileExists(b); }
static inline void WriteAndVerifyMain(Config& cfg, const char* beforeMsg, const char* afterMsg, const char* buf) {
    g_console.AddLog(beforeMsg, Timestamp());
    cfg.WriteDefaults();
    g_console.AddLog(afterMsg, Timestamp(), buf);
}
static inline void WriteAndVerifyBackup(Config& cfg, const char* beforeMsg, const char* afterMsg, const char* buf) {
    g_console.AddLog(beforeMsg, Timestamp());
    cfg.WriteDefaults();
    g_console.AddLog(afterMsg, Timestamp(), buf);
}

void Config::Load() {
    bool found = false;
    std::string exeDir = ExeDir();
    char buf[MAX_PATH];
    JoinPath(buf, "%s\\%s", exeDir, dir);
    AssignPath(path, buf);
    InitDefaults();

    if (MainExists(buf)) {
        found = true;
    } else {
        const char* before = "%s [error] Main config not found, attempting to create";
        const char* after = "%s Checking created config location: %s";
        WriteAndVerifyMain(*this, before, after, buf);
    }
    if (FileExists(buf) && !found) {
        found = true;
    } else if (!found) {
        Log("%s [error] Main config not created, switching to backup location");
        CopyBackupStr(buf, "%s", BackupConfigPath(dir).c_str());
        AssignPath(path, buf);
        Log("%s Checking alternative config location: %s", buf);
        if (FileExists(buf)) {
            found = true;
        } else {
            const char* before = "%s [error] Backup config not found, attempting to create";
            const char* after = "%s Checking created config in backup location: %s";
            WriteAndVerifyBackup(*this, before, after, buf);
        }
    }
    if (!FileExists(buf) && !found)
        Log("%s [error] Backup config not created, fuck you, I guess");
    DWORD n = ReadSpoofSectionSize(path, "spoof");
    if (n != 0) MigrateOldSpoofSection();
    vals.clear();
    for (auto& kv : defs) {
        const std::string& k = kv.first;
        const std::string& v = kv.second;
        char buf[0x40];
        GetPrivateProfileStringA(section.c_str(), k.c_str(), v.c_str(), buf, 0x40, path.c_str());
        vals[k] = std::string(buf);
        Log("%s [Config] Reading key %s, value: %s", k.c_str(), buf);
    }
    FillMissing();
}

std::string Config::Get(const std::string& k, const std::string& dflt) {
    if (vals.find(k) != vals.end())
        return vals[k];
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

bool Config::GetBool(const std::string& k, bool) {
    std::string v = Get(k, std::string());
    if (v.empty()) return false;
    return v != "0";
}

void Config::Set(const std::string& k, const std::string& v) {
    vals[k] = v;
    WritePrivateProfileStringA(section.c_str(), k.c_str(), v.c_str(), path.c_str());
}

// Each default: key -> value.
#define DEFAULT_KEY(key, value) { std::string v(value); std::string k(key); defs[k] = v; }

void Config::InitDefaults() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<unsigned> dist;
    sprintf_s(hashBuf, "%08x%08x%08x%08x", dist(rng), dist(rng), dist(rng), dist(rng));
    DEFAULT_KEY("cfg-ver", "1");
    DEFAULT_KEY("spoofer-enabled", "1");
    DEFAULT_KEY("cheat-enabled", "1");
    DEFAULT_KEY("md5-hash", hashBuf);
    DEFAULT_KEY("target-cid", "0");
    DEFAULT_KEY("cached-hash", "");
    DEFAULT_KEY("safeguard", "0");
    DEFAULT_KEY("font-size", "1.0");
    DEFAULT_KEY("autoinject-ui", "1");
}

void Config::WriteDefaults() const {
    if (path.empty()) return;
    for (auto& [key, value] : defs)
        WritePrivateProfileStringA(section.c_str(), key.c_str(), value.c_str(), path.c_str());
}

static std::string ReadIniString(const std::string& sec, const std::string& key, const std::string& dflt,
                                 const std::string& file) {
    char buf[0x40];
    GetPrivateProfileStringA(sec.c_str(), key.c_str(), dflt.c_str(), buf, 0x40, file.c_str());
    return std::string(buf);
}

void Config::FillMissing() {
    for (auto& [key, value] : defs) {
        std::string v = ReadIniString(section, key, "undefined", path);
        if (v == "undefined") {
            Log("%s [Config] Missing key %s", key.c_str());
            WritePrivateProfileStringA(section.c_str(), key.c_str(), value.c_str(), path.c_str());
        }
    }
}

void Config::MigrateOldSpoofSection() {
    Log("%s [Config] Migrating old config");
    char buf[0x40];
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

// Returns HKCU\Software\Dantom\BYOND "userpath" (env-expanded) + '\\' + dir, or empty if absent.
static std::string BackupConfigPath(const std::string& dir) {
    HKEY k;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Dantom\\BYOND", 0, KEY_READ, &k) != 0) return std::string();
    BYTE raw[MAX_PATH]; DWORD n = MAX_PATH;
    if (RegQueryValueExA(k, "userpath", nullptr, nullptr, raw, &n) != 0) { RegCloseKey(k); return std::string(); }
    RegCloseKey(k);
    char out[MAX_PATH];
    ExpandEnvironmentStringsA((LPCSTR)raw, out, MAX_PATH);
    std::string p = out;
    if (p.back() != '\\') p += '\\';
    p += dir;
    return p;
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
