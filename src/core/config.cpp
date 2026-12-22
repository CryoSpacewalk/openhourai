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

namespace {

constexpr bool kEnableCidReverser = false;

std::string ExeDir() {
    char p[MAX_PATH]{};
    GetModuleFileNameA(nullptr, p, MAX_PATH);
    const std::string s(p);
    const auto pos = s.find_last_of("\\/");
    return pos == std::string::npos ? s : s.substr(0, pos);
}

bool FileExists(const std::filesystem::path& p) {
    std::error_code ec;
    return std::filesystem::exists(p, ec);
}

std::string ReadIniString(const std::string& sec, const std::string& key, const std::string& dflt,
                          const std::string& file) {
    char buf[0x40]{};
    GetPrivateProfileStringA(sec.c_str(), key.c_str(), dflt.c_str(), buf, sizeof(buf), file.c_str());
    return std::string(buf);
}

// Returns HKCU\Software\Dantom\BYOND "userpath" (env-expanded) + '\\' + dir, or empty if absent.
std::string BackupConfigPath(const std::string& dir) {
    HKEY k = nullptr;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Dantom\\BYOND", 0, KEY_READ, &k) != ERROR_SUCCESS)
        return {};
    char raw[MAX_PATH]{};
    DWORD n = sizeof(raw) - 1;
    const LONG rc = RegQueryValueExA(k, "userpath", nullptr, nullptr, reinterpret_cast<LPBYTE>(raw), &n);
    RegCloseKey(k);
    if (rc != ERROR_SUCCESS) return {};

    char out[MAX_PATH]{};
    if (ExpandEnvironmentStringsA(raw, out, MAX_PATH) == 0) return {};

    std::string p(out);
    if (p.empty()) return {};
    if (p.back() != '\\') p += '\\';
    p += dir;
    return p;
}

unsigned CidOf(const char* p, int n) {
    unsigned crc = 0xFFFFFFFFu;
    for (const char* e = p + n; p != e; ++p)
        crc = (crc << 8) ^ g_cidTable16[(crc >> 24) ^ static_cast<unsigned char>(*p)];
    return crc;
}

[[maybe_unused]] bool ReverseCid(const unsigned int* table, unsigned long target, unsigned long* found) {
    if (GetKeyState(VK_F12) & 0x8000) return false;
    for (unsigned n = 0; n != ~0u; ++n) {
        unsigned crc = 0xFFFFFFFFu;
        for (int i = 0; i < 32; ++i)
            crc = (crc << 8) ^ table[(crc >> 24) ^ static_cast<unsigned char>(i < 8 ? "0123456789abcdef"[(n >> (4 * i)) & 0xF] : '0')];
        if (crc == target) {
            *found = n;
            return true;
        }
    }
    return false;
}

} // namespace

void Config::InitDefaults() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<unsigned> dist;
    std::snprintf(hashBuf, sizeof(hashBuf), "%08x%08x%08x%08x", dist(rng), dist(rng), dist(rng), dist(rng));

    defs["cfg-ver"]         = "1";
    defs["spoofer-enabled"] = "1";
    defs["cheat-enabled"]   = "1";
    defs["md5-hash"]        = hashBuf;
    defs["target-cid"]      = "0";
    defs["cached-hash"]     = "";
    defs["safeguard"]       = "0";
    defs["font-size"]       = "1.0";
    defs["autoinject-ui"]   = "1";
}

void Config::WriteDefaults() const {
    if (path.empty()) return;
    for (const auto& [key, value] : defs)
        WritePrivateProfileStringA(section.c_str(), key.c_str(), value.c_str(), path.c_str());
}

void Config::FillMissing() {
    for (const auto& [key, value] : defs) {
        if (ReadIniString(section, key, "undefined", path) == "undefined") {
            Log("%s [Config] Missing key %s", key.c_str());
            WritePrivateProfileStringA(section.c_str(), key.c_str(), value.c_str(), path.c_str());
        }
    }
}

void Config::MigrateOldSpoofSection() {
    Log("%s [Config] Migrating old config");
    auto migrate = [&](const char* key, const char* dflt, DWORD cap) {
        char buf[0x40]{};
        GetPrivateProfileStringA("spoof", key, dflt, buf, cap, path.c_str());
        vals[key] = buf;
        WritePrivateProfileStringA(section.c_str(), key, buf, path.c_str());
    };
    migrate("spoofer-enabled", "1", 2);
    migrate("md5-hash", "", 0x21);
    migrate("target-cid", "", 0xb);
    migrate("cached-hash", "", 0x21);

    WritePrivateProfileStringA("spoof", nullptr, nullptr, path.c_str());
    WritePrivateProfileStringA("dei", nullptr, nullptr, path.c_str());
}

void Config::Load() {
    bool found = false;
    path = ExeDir() + "\\" + dir;
    InitDefaults();

    if (FileExists(path)) {
        found = true;
    } else {
        Log("%s [error] Main config not found, attempting to create");
        WriteDefaults();
        Log("%s Checking created config location: %s", path.c_str());
    }

    if (!found && FileExists(path)) {
        found = true;
    } else if (!found) {
        Log("%s [error] Main config not created, switching to backup location");
        path = BackupConfigPath(dir);
        Log("%s Checking alternative config location: %s", path.c_str());
        if (FileExists(path)) {
            found = true;
        } else {
            Log("%s [error] Backup config not found, attempting to create");
            WriteDefaults();
            Log("%s Checking created config in backup location: %s", path.c_str());
        }
    }

    if (!found && !FileExists(path))
        Log("%s [error] Backup config not created, fuck you, I guess");

    char tmp[8]{};
    if (GetPrivateProfileSectionA("spoof", tmp, sizeof(tmp), path.c_str()) != 0)
        MigrateOldSpoofSection();

    vals.clear();
    for (const auto& [k, v] : defs) {
        char buf[0x40]{};
        GetPrivateProfileStringA(section.c_str(), k.c_str(), v.c_str(), buf, sizeof(buf), path.c_str());
        vals[k] = buf;
        Log("%s [Config] Reading key %s, value: %s", k.c_str(), buf);
    }
    FillMissing();
}

std::string Config::Get(const std::string& k, const std::string& dflt) {
    const auto it = vals.find(k);
    return it != vals.end() ? it->second : dflt;
}

unsigned long Config::GetULong(const std::string& k, unsigned long dflt) {
    const std::string v = Get(k, {});
    if (v.empty()) return dflt;
    try {
        return std::stoul(v);
    } catch (...) {
        return dflt;
    }
}

float Config::GetFloat(const std::string& k, float dflt) {
    const std::string v = Get(k, {});
    if (v.empty()) return dflt;
    try {
        return std::stof(v);
    } catch (...) {
        return dflt;
    }
}

bool Config::GetBool(const std::string& k, bool dflt) {
    const std::string v = Get(k, {});
    if (v.empty()) return dflt;
    return v != "0";
}

void Config::Set(const std::string& k, const std::string& v) {
    vals[k] = v;
    WritePrivateProfileStringA(section.c_str(), k.c_str(), v.c_str(), path.c_str());
}

void LoadConfig() {
    Log("%s Loading config");
    g_config.Load();

    g_cheatEnabled = g_config.GetBool("cheat-enabled", true);
    g_enableSpoof  = g_config.GetBool("spoofer-enabled", true);

    strcpy_s(g_activeHashStr, sizeof(g_activeHashStr), g_config.Get("md5-hash", {}).c_str());
    g_safeguard   = g_config.GetBool("safeguard", false);
    g_fontScale   = g_config.GetFloat("font-size", 1.0f);
    g_uiAutoStart = g_config.GetBool("autoinject-ui", true);

    if (std::strcmp(g_activeHashStr, "1") == 0) {
        Log("%s Hash is '1', replacing the hash in config with auto-generated one: %s", g_config.hashBuf);
        g_config.Set("md5-hash", g_config.hashBuf);
    }
    if (std::strcmp(g_activeHashStr, "0") == 0 || std::strcmp(g_activeHashStr, "1") == 0)
        strcpy_s(g_activeHashStr, sizeof(g_activeHashStr), g_config.hashBuf);

    const unsigned long targetCid = g_config.GetULong("target-cid", 0);
    if constexpr (kEnableCidReverser) {
        g_spoofTargetCidCfg = targetCid;
        ReverseCid(g_cidTableWide, g_spoofTargetCidCfg, &g_savedCid);
    } else {
        (void)targetCid;
    }
    strcpy_s(g_cachedHashHex, sizeof(g_cachedHashHex), g_config.Get("cached-hash", {}).c_str());

    CreateDefaultHotkeys(g_config.path.c_str());

    if (g_activeHashStr[0] != '\0')
        Log("%s Current hash: %s ; corresponds to CID: %u", g_activeHashStr, CidOf(g_activeHashStr, 32));
    Log("%s Config Initialized");
}
