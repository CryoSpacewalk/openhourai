// INI configuration with registry backup path fallback.
#pragma once

#include <string>
#include <unordered_map>

struct Config {
    std::string                                  path;
    char                                         hashBuf[0x21] = "00000000000000000000000000000001";
    std::string                                  section = "settings";
    std::string                                  dir = "hourai.ini";
    std::unordered_map<std::string, std::string> vals;
    std::unordered_map<std::string, std::string> defs;

    void          InitDefaults();
    void          Set(const std::string& k, const std::string& v);
    void          Load();
    void          WriteDefaults() const;
    void          FillMissing();
    void          MigrateOldSpoofSection();
    std::string   Get(const std::string& k, const std::string& dflt);
    bool          GetBool(const std::string& k, bool dflt = false);
    unsigned long GetULong(const std::string& k, unsigned long dflt = 0);
    float         GetFloat(const std::string& k, float dflt = 0.0f);
};

extern Config g_config;

void LoadConfig();
