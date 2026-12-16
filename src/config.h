// Config class (INI + registry fallback). Single global instance lives at 0x1005b700.
#pragma once
#include <string>
#include <unordered_map>

struct Config {
    std::string path;                                   // +0x00  full INI path (size +0x10, cap +0x14)
    char        hashBuf[0x21] = "00000000000000000000000000000001";   // +0x18 (0x21: sprintf_s<33> instance 0x10010ab0, round 64; padded to +0x3c) static default; InitDefaults (FUN_10005030) overwrites it with a fresh hash each launch (0x1005b718)
    std::string section = "settings";                   // +0x3c  INI section name (static data in the original, 0x1005b73c)
    std::string dir = "hourai.ini";                     // +0x54  config file name (FUN_100015c0 stores "hourai.ini" here)
    std::unordered_map<std::string, std::string> vals;  // +0x6c  current values, filled from the INI
    std::unordered_map<std::string, std::string> defs;  // +0x8c  key -> default, iterated in file order
                                                        //        (ctor at 0x1000eb40, atexit dtor)

    void InitDefaults();               // FUN_10005030 (builds `defs`)
    void Set(const std::string& k, const std::string& v);   // FUN_10004fb0: vals[k] = v + WritePrivateProfileString
    void Load();                       // FUN_10004280
    void WriteDefaults() const;        // FUN_10005a90 (only if path non-empty)
    void FillMissing();                // FUN_10005b10
    void MigrateOldSpoofSection();     // FUN_10005d70
    std::string Get(const std::string& k, const std::string& dflt);   // FUN_10004aa0: by value; find() then operator[]
    // Compatibility shim for the old out-parameter form still used in loadconfig.cpp (user's file); inlined, no own code.
    void Get(const std::string& k, const std::string& dflt, std::string& out) { out = Get(k, dflt); }
    // Second parameters read from the binary: GetBool/GetULong are `ret 8`-style with an unmaterialised (unused) dword
    // at every call site; GetFloat receives its default in xmm2 (0.0f) and returns it for an empty value.
    bool  GetBool(const std::string& k, bool dflt = false);           // FUN_10004ea0 (value != "0"); dflt unused
    unsigned long GetULong(const std::string& k, unsigned long dflt = 0); // FUN_10004b40 (std::stoul); dflt unused
    float GetFloat(const std::string& k, float dflt = 0.0f);        // FUN_10004cf0 (std::stof); empty -> dflt
};

// Hotkey is defined in hotkeyrec.h, included in config_impl.inl before Hotkey::Load.
struct Hotkey;

// Round 168: istr.h (HOURAI_FREE_STRING, IStrT) is retired; inline_decisions.txt pins those inline decisions.
