// fod_transplant.cpp
// Snapshots base Nano Server runtime files & registry before online DISM FoD servicing,
// extracts only the runtime file + registry delta after CBS ResolvePendingTransactions,
// and applies the registry delta into a clean Nano Server final stage (leaving WinSxS,
// servicing, CBS logs, SoftwareDistribution, and catroot bloat behind in the builder stage).

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <algorithm>
#include <cwctype>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

constexpr uint32_t kFilesMagic = 0x31464F46u;    // "FOF1"
constexpr uint32_t kRegSnapMagic = 0x31524F46u;  // "FOR1"
constexpr uint32_t kRegDeltaMagic = 0x31444F46u; // "FOD1"

enum class DeltaOp : uint8_t {
    CreateKey = 1,
    SetValue = 2,
    CreateLink = 3,
};

std::wstring ToLower(const std::wstring& s) {
    std::wstring out = s;
    for (wchar_t& c : out) {
        c = static_cast<wchar_t>(towlower(c));
    }
    return out;
}

std::wstring TrimTrailingSlashes(std::wstring s) {
    while (s.size() > 3 && (s.back() == L'\\' || s.back() == L'/')) {
        s.pop_back();
    }
    return s;
}

bool StartsWithPrefixPath(const std::wstring& lowerPath, const std::wstring& lowerPrefix) {
    if (lowerPath.size() < lowerPrefix.size()) return false;
    if (lowerPath.compare(0, lowerPrefix.size(), lowerPrefix) != 0) return false;
    return lowerPath.size() == lowerPrefix.size() || lowerPath[lowerPrefix.size()] == L'\\';
}

bool EnablePrivilege(const wchar_t* name) {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) {
        return false;
    }
    LUID luid{};
    bool ok = LookupPrivilegeValueW(nullptr, name, &luid) != FALSE;
    if (ok) {
        TOKEN_PRIVILEGES tp{};
        tp.PrivilegeCount = 1;
        tp.Privileges[0].Luid = luid;
        tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        ok = AdjustTokenPrivileges(token, FALSE, &tp, sizeof(tp), nullptr, nullptr) != FALSE
             && GetLastError() == ERROR_SUCCESS;
    }
    DWORD err = GetLastError();
    CloseHandle(token);
    if (!ok) SetLastError(err);
    return ok;
}

bool EnsureDirectoryTree(const std::wstring& rawDirPath) {
    std::wstring dirPath = TrimTrailingSlashes(rawDirPath);
    if (dirPath.empty()) return true;
    DWORD attr = GetFileAttributesW(dirPath.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES) {
        return (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }
    size_t pos = dirPath.find_last_of(L"\\/");
    if (pos != std::wstring::npos && pos > 2) {
        if (!EnsureDirectoryTree(dirPath.substr(0, pos))) return false;
    }
    if (!CreateDirectoryW(dirPath.c_str(), nullptr)) {
        DWORD err = GetLastError();
        if (err != ERROR_ALREADY_EXISTS) return false;
    }
    return true;
}

bool HashFileFnv1a64(const std::wstring& path, uint64_t& outHash) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING,
                           FILE_FLAG_SEQUENTIAL_SCAN | FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    uint64_t hash = 14695981039346656037ULL;
    BYTE buf[65536];
    DWORD read = 0;
    bool ok = true;
    while (true) {
        if (!ReadFile(h, buf, sizeof(buf), &read, nullptr)) {
            ok = false;
            break;
        }
        if (read == 0) break;
        for (DWORD i = 0; i < read; ++i) {
            hash ^= buf[i];
            hash *= 1099511628211ULL;
        }
    }
    DWORD err = GetLastError();
    CloseHandle(h);
    if (!ok) {
        SetLastError(err);
        return false;
    }
    outHash = hash;
    return true;
}

void WriteU8(std::ostream& os, uint8_t v) { os.write(reinterpret_cast<const char*>(&v), 1); }
void WriteU32(std::ostream& os, uint32_t v) { os.write(reinterpret_cast<const char*>(&v), 4); }
void WriteU64(std::ostream& os, uint64_t v) { os.write(reinterpret_cast<const char*>(&v), 8); }
void WriteWStr(std::ostream& os, const std::wstring& s) {
    uint32_t len = static_cast<uint32_t>(s.size());
    WriteU32(os, len);
    if (len) os.write(reinterpret_cast<const char*>(s.data()), static_cast<std::streamsize>(len * sizeof(wchar_t)));
}
void WriteBytes(std::ostream& os, const std::vector<BYTE>& b) {
    uint32_t len = static_cast<uint32_t>(b.size());
    WriteU32(os, len);
    if (len) os.write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(len));
}

bool ReadU8(std::istream& is, uint8_t& v) { return static_cast<bool>(is.read(reinterpret_cast<char*>(&v), 1)); }
bool ReadU32(std::istream& is, uint32_t& v) { return static_cast<bool>(is.read(reinterpret_cast<char*>(&v), 4)); }
bool ReadU64(std::istream& is, uint64_t& v) { return static_cast<bool>(is.read(reinterpret_cast<char*>(&v), 8)); }
bool ReadWStr(std::istream& is, std::wstring& s) {
    uint32_t len = 0;
    if (!ReadU32(is, len) || len > 32768) return false;
    s.resize(len);
    if (len && !is.read(reinterpret_cast<char*>(s.data()), static_cast<std::streamsize>(len * sizeof(wchar_t)))) return false;
    return true;
}
bool ReadBytes(std::istream& is, std::vector<BYTE>& b) {
    uint32_t len = 0;
    if (!ReadU32(is, len) || len > 64u * 1024u * 1024u) return false;
    b.resize(len);
    if (len && !is.read(reinterpret_cast<char*>(b.data()), static_cast<std::streamsize>(len))) return false;
    return true;
}

const std::vector<std::wstring> kFsScanRoots = {
    L"C:\\Windows\\System32",
    L"C:\\Windows\\SysWOW64",
    L"C:\\Windows\\INF",
    L"C:\\Windows\\Globalization",
    L"C:\\Windows\\Fonts",
    L"C:\\Windows\\SystemResources",
    L"C:\\inetpub",
    L"C:\\Program Files\\Common Files",
    L"C:\\Program Files (x86)\\Common Files",
};

const std::vector<std::wstring> kFsExcludedPrefixes = {
    L"c:\\windows\\system32\\config",
    L"c:\\windows\\system32\\catroot",
    L"c:\\windows\\system32\\catroot2",
    L"c:\\windows\\system32\\wbem",
    L"c:\\windows\\syswow64\\wbem",
    L"c:\\windows\\system32\\smi",
    L"c:\\windows\\system32\\winevt",
    L"c:\\windows\\system32\\logfiles",
    L"c:\\windows\\system32\\wdi",
    L"c:\\windows\\system32\\sru",
    L"c:\\windows\\system32\\sleepstudy",
    L"c:\\windows\\system32\\migration",
    L"c:\\windows\\syswow64\\migration",
    L"c:\\windows\\system32\\sysprep",
    L"c:\\windows\\system32\\microsoft",
    L"c:\\windows\\system32\\windowspowershell",
    L"c:\\windows\\syswow64\\windowspowershell",
    L"c:\\windows\\system32\\drivers\\etc\\hosts",
    L"c:\\windows\\system32\\inetsrv\\config\\export",
    L"c:\\inetpub\\history",
    L"c:\\inetpub\\logs",
};

bool IsFsExcluded(const std::wstring& lowerPath, const std::vector<std::wstring>& extraExcludes) {
    for (const auto& p : kFsExcludedPrefixes) {
        if (StartsWithPrefixPath(lowerPath, p)) return true;
    }
    for (const auto& p : extraExcludes) {
        if (StartsWithPrefixPath(lowerPath, p)) return true;
    }
    return false;
}

struct FileEntry {
    std::wstring path;
    uint64_t size = 0;
    uint64_t mtime = 0;
    uint64_t hash = 0;
};

struct FsSnapshot {
    std::unordered_set<std::wstring> dirsLower;
    std::vector<std::wstring> dirs;
    std::unordered_map<std::wstring, FileEntry> filesLower;
};

void WalkDirectory(const std::wstring& dir,
                   const std::vector<std::wstring>& extraExcludes,
                   bool computeHash,
                   const FsSnapshot* baseForDiff,
                   FsSnapshot& out) {
    std::wstring lowerDir = ToLower(dir);
    if (IsFsExcluded(lowerDir, extraExcludes)) return;

    DWORD rootAttr = GetFileAttributesW(dir.c_str());
    if (rootAttr == INVALID_FILE_ATTRIBUTES || !(rootAttr & FILE_ATTRIBUTE_DIRECTORY)) return;
    if (rootAttr & FILE_ATTRIBUTE_REPARSE_POINT) return;

    if (out.dirsLower.insert(lowerDir).second) {
        out.dirs.push_back(dir);
    }

    WIN32_FIND_DATAW fd{};
    std::wstring pattern = dir + L"\\*";
    HANDLE h = FindFirstFileExW(pattern.c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        std::wstring child = dir + L"\\" + fd.cFileName;
        std::wstring lowerChild = ToLower(child);
        if (IsFsExcluded(lowerChild, extraExcludes)) continue;

        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
                WalkDirectory(child, extraExcludes, computeHash, baseForDiff, out);
            }
        } else {
            FileEntry entry;
            entry.path = child;
            entry.size = (static_cast<uint64_t>(fd.nFileSizeHigh) << 32) | fd.nFileSizeLow;
            entry.mtime = (static_cast<uint64_t>(fd.ftLastWriteTime.dwHighDateTime) << 32) | fd.ftLastWriteTime.dwLowDateTime;
            bool needHash = computeHash;
            if (!needHash && baseForDiff) {
                auto it = baseForDiff->filesLower.find(lowerChild);
                if (it != baseForDiff->filesLower.end() &&
                    it->second.size == entry.size &&
                    it->second.mtime != entry.mtime) {
                    needHash = true;
                }
            }
            if (needHash) {
                if (!HashFileFnv1a64(child, entry.hash)) {
                    entry.hash = 0;
                }
            }
            out.filesLower.emplace(std::move(lowerChild), std::move(entry));
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

bool SaveFsSnapshot(const std::wstring& filePath, const FsSnapshot& snap) {
    std::ofstream os(filePath, std::ios::binary | std::ios::trunc);
    if (!os) return false;
    WriteU32(os, kFilesMagic);
    WriteU32(os, static_cast<uint32_t>(snap.dirs.size()));
    for (const auto& d : snap.dirs) WriteWStr(os, d);
    WriteU32(os, static_cast<uint32_t>(snap.filesLower.size()));
    for (const auto& kv : snap.filesLower) {
        WriteWStr(os, kv.second.path);
        WriteU64(os, kv.second.size);
        WriteU64(os, kv.second.mtime);
        WriteU64(os, kv.second.hash);
    }
    return os.good();
}

bool LoadFsSnapshot(const std::wstring& filePath, FsSnapshot& snap) {
    std::ifstream is(filePath, std::ios::binary);
    if (!is) return false;
    uint32_t magic = 0, dirCount = 0, fileCount = 0;
    if (!ReadU32(is, magic) || magic != kFilesMagic) return false;
    if (!ReadU32(is, dirCount)) return false;
    snap.dirs.reserve(dirCount);
    for (uint32_t i = 0; i < dirCount; ++i) {
        std::wstring d;
        if (!ReadWStr(is, d)) return false;
        snap.dirsLower.insert(ToLower(d));
        snap.dirs.push_back(std::move(d));
    }
    if (!ReadU32(is, fileCount)) return false;
    snap.filesLower.reserve(fileCount);
    for (uint32_t i = 0; i < fileCount; ++i) {
        FileEntry e;
        if (!ReadWStr(is, e.path) || !ReadU64(is, e.size) || !ReadU64(is, e.mtime) || !ReadU64(is, e.hash)) return false;
        snap.filesLower.emplace(ToLower(e.path), std::move(e));
    }
    return true;
}

struct RegRootDef {
    uint8_t id;
    HKEY hive;
    const wchar_t* subKey;
};

const RegRootDef kRegRoots[] = {
    { 0, HKEY_LOCAL_MACHINE, L"SOFTWARE" },
    { 1, HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet" },
};

const std::vector<std::wstring> kSoftwareRegExcludes = {
    L"microsoft\\windows\\currentversion\\component based servicing",
    L"microsoft\\windows\\currentversion\\sidebyside",
    L"microsoft\\windows\\currentversion\\windowsupdate",
    L"microsoft\\windows\\currentversion\\smi",
    L"microsoft\\windows\\currentversion\\reliability",
    L"microsoft\\reliability analysis",
    L"microsoft\\sqmclient",
    L"microsoft\\wbem",
    L"microsoft\\cryptography\\rng",
    L"microsoft\\systemcertificates\\authroot",
    L"microsoft\\windows nt\\currentversion\\profilelist",
    L"microsoft\\windows nt\\currentversion\\notifications",
    L"microsoft\\windows nt\\currentversion\\schedule",
    L"microsoft\\windows nt\\currentversion\\softwareprotectionplatform",
};

const std::vector<std::wstring> kSystemRegExcludes = {
    L"control\\computername",
    L"control\\lsa",
    L"control\\nsi",
    L"control\\timezoneinformation",
    L"control\\session manager\\environment",
    L"control\\session manager\\memory management",
    L"control\\session manager\\pendingfilerenameoperations",
    L"control\\session manager\\kernel",
    L"control\\wmi",
    L"control\\class",
    L"control\\deviceclasses",
    L"control\\idconfigdb",
    L"control\\network",
    L"control\\networksetup2",
    L"control\\power",
    L"control\\print",
    L"control\\featuremanagement",
    L"enum",
    L"hardware profiles",
    L"services\\tcpip",
    L"services\\tcpip6",
    L"services\\dhcp",
    L"services\\dnscache",
    L"services\\netbt",
    L"services\\winsock",
    L"services\\winsock2",
    L"services\\nsi",
    L"services\\bfe",
    L"services\\mpssvc",
    L"services\\trustedinstaller",
    L"services\\wuauserv",
    L"services\\bits",
    L"services\\cryptsvc",
    L"services\\usosvc",
    L"services\\waasmedicsvc",
    L"services\\winmgmt",
    L"services\\wmiaprpl",
    L"services\\wmiapsrv",
    L"services\\sharedaccess",
    L"services\\bam",
    L"services\\dam",
    L"services\\netlogon",
    L"services\\lanmanserver",
    L"services\\lanmanworkstation",
    L"services\\mup",
    L"services\\rdbss",
};

bool IsRegExcluded(uint8_t rootId, const std::wstring& lowerRelPath) {
    const auto& list = (rootId == 0) ? kSoftwareRegExcludes : kSystemRegExcludes;
    for (const auto& p : list) {
        if (StartsWithPrefixPath(lowerRelPath, p)) return true;
    }
    return false;
}

struct RegValue {
    std::wstring name;
    DWORD type = 0;
    std::vector<BYTE> data;
};

struct RegKeyEntry {
    uint8_t rootId = 0;
    std::wstring relPath;
    bool isLink = false;
    std::vector<BYTE> linkTarget;
    std::unordered_map<std::wstring, RegValue> valuesLower;
};

struct RegSnapshot {
    std::unordered_map<std::wstring, RegKeyEntry> keys;
    std::vector<std::wstring> order;
};

std::wstring MakeRegMapKey(uint8_t rootId, const std::wstring& lowerRelPath) {
    std::wstring k;
    k.reserve(lowerRelPath.size() + 2);
    k.push_back(static_cast<wchar_t>(L'0' + rootId));
    k.push_back(L'|');
    k.append(lowerRelPath);
    return k;
}

void WalkRegKey(uint8_t rootId, HKEY parent, const std::wstring& relPath, RegSnapshot& snap) {
    std::wstring lowerRel = ToLower(relPath);
    if (!relPath.empty() && IsRegExcluded(rootId, lowerRel)) return;

    HKEY hKey = nullptr;
    LSTATUS st = RegOpenKeyExW(parent, relPath.empty() ? nullptr : relPath.c_str(),
                               REG_OPTION_OPEN_LINK, KEY_READ | KEY_WOW64_64KEY, &hKey);
    if (st != ERROR_SUCCESS) return;

    // Preserve registry symbolic links without recursing into their targets.
    DWORD linkType = 0, linkSize = 0;
    if (RegQueryValueExW(hKey, L"SymbolicLinkValue", nullptr, &linkType, nullptr, &linkSize) == ERROR_SUCCESS &&
        linkType == REG_LINK && linkSize > 0) {
        RegKeyEntry entry;
        entry.rootId = rootId;
        entry.relPath = relPath;
        entry.isLink = true;
        entry.linkTarget.resize(linkSize);
        if (RegQueryValueExW(hKey, L"SymbolicLinkValue", nullptr, &linkType, entry.linkTarget.data(), &linkSize) == ERROR_SUCCESS) {
            entry.linkTarget.resize(linkSize);
            std::wstring mk = MakeRegMapKey(rootId, lowerRel);
            snap.order.push_back(mk);
            snap.keys.emplace(std::move(mk), std::move(entry));
        }
        RegCloseKey(hKey);
        return;
    }

    DWORD subKeyCount = 0, maxSubKeyLen = 0, valueCount = 0, maxValueNameLen = 0, maxValueDataLen = 0;
    st = RegQueryInfoKeyW(hKey, nullptr, nullptr, nullptr, &subKeyCount, &maxSubKeyLen, nullptr,
                          &valueCount, &maxValueNameLen, &maxValueDataLen, nullptr, nullptr);
    if (st != ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return;
    }

    RegKeyEntry entry;
    entry.rootId = rootId;
    entry.relPath = relPath;

    if (valueCount > 0) {
        std::vector<wchar_t> nameBuf(maxValueNameLen + 2);
        std::vector<BYTE> dataBuf(maxValueDataLen + 4);
        for (DWORD i = 0; i < valueCount; ++i) {
            DWORD nameLen = static_cast<DWORD>(nameBuf.size());
            DWORD dataLen = static_cast<DWORD>(dataBuf.size());
            DWORD type = 0;
            LSTATUS vs = RegEnumValueW(hKey, i, nameBuf.data(), &nameLen, nullptr, &type, dataBuf.data(), &dataLen);
            if (vs == ERROR_MORE_DATA) {
                dataBuf.resize(dataLen + 4);
                nameLen = static_cast<DWORD>(nameBuf.size());
                vs = RegEnumValueW(hKey, i, nameBuf.data(), &nameLen, nullptr, &type, dataBuf.data(), &dataLen);
            }
            if (vs != ERROR_SUCCESS) continue;
            RegValue rv;
            rv.name.assign(nameBuf.data(), nameLen);
            rv.type = type;
            rv.data.assign(dataBuf.data(), dataBuf.data() + dataLen);
            entry.valuesLower.emplace(ToLower(rv.name), std::move(rv));
        }
    }

    std::wstring mk = MakeRegMapKey(rootId, lowerRel);
    snap.order.push_back(mk);
    snap.keys.emplace(std::move(mk), std::move(entry));

    std::vector<std::wstring> children;
    if (subKeyCount > 0) {
        children.reserve(subKeyCount);
        std::vector<wchar_t> skBuf(maxSubKeyLen + 2);
        for (DWORD i = 0; i < subKeyCount; ++i) {
            DWORD skLen = static_cast<DWORD>(skBuf.size());
            if (RegEnumKeyExW(hKey, i, skBuf.data(), &skLen, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS) {
                children.emplace_back(skBuf.data(), skLen);
            }
        }
    }
    RegCloseKey(hKey);

    for (const auto& child : children) {
        std::wstring nextRel = relPath.empty() ? child : (relPath + L"\\" + child);
        WalkRegKey(rootId, parent, nextRel, snap);
    }
}

void TakeRegSnapshot(RegSnapshot& snap) {
    for (const auto& root : kRegRoots) {
        HKEY hRoot = nullptr;
        if (RegOpenKeyExW(root.hive, root.subKey, 0, KEY_READ | KEY_WOW64_64KEY, &hRoot) == ERROR_SUCCESS) {
            WalkRegKey(root.id, hRoot, L"", snap);
            RegCloseKey(hRoot);
        }
    }
}

bool SaveRegSnapshot(const std::wstring& filePath, const RegSnapshot& snap) {
    std::ofstream os(filePath, std::ios::binary | std::ios::trunc);
    if (!os) return false;
    WriteU32(os, kRegSnapMagic);
    WriteU32(os, static_cast<uint32_t>(snap.order.size()));
    for (const auto& mk : snap.order) {
        const auto& ke = snap.keys.at(mk);
        WriteU8(os, ke.rootId);
        WriteWStr(os, ke.relPath);
        WriteU8(os, ke.isLink ? 1 : 0);
        if (ke.isLink) {
            WriteBytes(os, ke.linkTarget);
        } else {
            WriteU32(os, static_cast<uint32_t>(ke.valuesLower.size()));
            for (const auto& kv : ke.valuesLower) {
                WriteWStr(os, kv.second.name);
                WriteU32(os, kv.second.type);
                WriteBytes(os, kv.second.data);
            }
        }
    }
    return os.good();
}

bool LoadRegSnapshot(const std::wstring& filePath, RegSnapshot& snap) {
    std::ifstream is(filePath, std::ios::binary);
    if (!is) return false;
    uint32_t magic = 0, keyCount = 0;
    if (!ReadU32(is, magic) || magic != kRegSnapMagic) return false;
    if (!ReadU32(is, keyCount)) return false;
    snap.keys.reserve(keyCount);
    snap.order.reserve(keyCount);
    for (uint32_t i = 0; i < keyCount; ++i) {
        RegKeyEntry ke;
        uint8_t isLink = 0;
        if (!ReadU8(is, ke.rootId) || !ReadWStr(is, ke.relPath) || !ReadU8(is, isLink)) return false;
        ke.isLink = isLink != 0;
        if (ke.isLink) {
            if (!ReadBytes(is, ke.linkTarget)) return false;
        } else {
            uint32_t valCount = 0;
            if (!ReadU32(is, valCount)) return false;
            ke.valuesLower.reserve(valCount);
            for (uint32_t j = 0; j < valCount; ++j) {
                RegValue rv;
                uint32_t type = 0;
                if (!ReadWStr(is, rv.name) || !ReadU32(is, type) || !ReadBytes(is, rv.data)) return false;
                rv.type = type;
                ke.valuesLower.emplace(ToLower(rv.name), std::move(rv));
            }
        }
        std::wstring mk = MakeRegMapKey(ke.rootId, ToLower(ke.relPath));
        snap.order.push_back(mk);
        snap.keys.emplace(std::move(mk), std::move(ke));
    }
    return true;
}

int CmdSnapshot(const std::wstring& stateDir) {
    if (!EnsureDirectoryTree(stateDir)) {
        fwprintf(stderr, L"[ERR] Cannot create state directory: %s (err=%lu)\n", stateDir.c_str(), GetLastError());
        return 1;
    }
    FsSnapshot fs;
    std::vector<std::wstring> noExtra;
    for (const auto& root : kFsScanRoots) {
        WalkDirectory(root, noExtra, true, nullptr, fs);
    }
    if (!SaveFsSnapshot(stateDir + L"\\files.bin", fs)) {
        fwprintf(stderr, L"[ERR] Failed to write files.bin\n");
        return 1;
    }
    RegSnapshot reg;
    TakeRegSnapshot(reg);
    if (!SaveRegSnapshot(stateDir + L"\\reg.bin", reg)) {
        fwprintf(stderr, L"[ERR] Failed to write reg.bin\n");
        return 1;
    }
    wprintf(L"[OK] Snapshot saved: %zu dirs, %zu files, %zu registry keys\n",
            fs.dirs.size(), fs.filesLower.size(), reg.keys.size());
    return 0;
}

int CmdExtract(const std::wstring& stateDir, const std::wstring& outDir, const std::vector<std::wstring>& extraExcludes) {
    FsSnapshot baseFs;
    if (!LoadFsSnapshot(stateDir + L"\\files.bin", baseFs)) {
        fwprintf(stderr, L"[ERR] Failed to load %s\\files.bin\n", stateDir.c_str());
        return 1;
    }
    RegSnapshot baseReg;
    if (!LoadRegSnapshot(stateDir + L"\\reg.bin", baseReg)) {
        fwprintf(stderr, L"[ERR] Failed to load %s\\reg.bin\n", stateDir.c_str());
        return 1;
    }

    FsSnapshot curFs;
    for (const auto& root : kFsScanRoots) {
        WalkDirectory(root, extraExcludes, false, &baseFs, curFs);
    }

    std::wstring filesOutRoot = outDir + L"\\files";
    if (!EnsureDirectoryTree(filesOutRoot)) {
        fwprintf(stderr, L"[ERR] Cannot create %s\n", filesOutRoot.c_str());
        return 1;
    }

    size_t dirsCreated = 0, filesAdded = 0, filesModified = 0;
    uint64_t bytesCopied = 0;

    // Create all new directories (preserves empty dirs like C:\inetpub\temp\apppools)
    for (const auto& d : curFs.dirs) {
        if (baseFs.dirsLower.find(ToLower(d)) == baseFs.dirsLower.end()) {
            if (d.size() > 2 && d[1] == L':') {
                std::wstring dst = filesOutRoot + d.substr(2);
                if (!EnsureDirectoryTree(dst)) {
                    fwprintf(stderr, L"[ERR] Failed creating dir: %s (err=%lu)\n", dst.c_str(), GetLastError());
                    return 1;
                }
                ++dirsCreated;
            }
        }
    }

    // Copy all added or modified files
    for (const auto& kv : curFs.filesLower) {
        const auto& cur = kv.second;
        auto it = baseFs.filesLower.find(kv.first);
        bool isAdded = (it == baseFs.filesLower.end());
        bool isModified = false;
        if (!isAdded) {
            if (cur.size != it->second.size) {
                isModified = true;
            } else if (cur.mtime != it->second.mtime && cur.hash != 0 && cur.hash != it->second.hash) {
                isModified = true;
            }
        }
        if (!isAdded && !isModified) continue;

        if (cur.path.size() <= 2 || cur.path[1] != L':') continue;
        std::wstring dst = filesOutRoot + cur.path.substr(2);
        size_t slash = dst.find_last_of(L'\\');
        if (slash != std::wstring::npos && !EnsureDirectoryTree(dst.substr(0, slash))) {
            fwprintf(stderr, L"[ERR] Failed creating parent dir for %s\n", dst.c_str());
            return 1;
        }
        if (!CopyFileW(cur.path.c_str(), dst.c_str(), FALSE)) {
            fwprintf(stderr, L"[ERR] CopyFileW failed: %s -> %s (err=%lu)\n",
                     cur.path.c_str(), dst.c_str(), GetLastError());
            return 1;
        }
        SetFileAttributesW(dst.c_str(), FILE_ATTRIBUTE_NORMAL);
        bytesCopied += cur.size;
        if (isAdded) ++filesAdded; else ++filesModified;
    }

    RegSnapshot curReg;
    TakeRegSnapshot(curReg);

    std::ofstream regOut(outDir + L"\\reg_delta.bin", std::ios::binary | std::ios::trunc);
    if (!regOut) {
        fwprintf(stderr, L"[ERR] Failed creating reg_delta.bin\n");
        return 1;
    }
    WriteU32(regOut, kRegDeltaMagic);

    size_t regKeysAdded = 0, regValuesSet = 0, regLinksAdded = 0;
    for (const auto& mk : curReg.order) {
        const auto& curK = curReg.keys.at(mk);
        auto baseIt = baseReg.keys.find(mk);
        bool keyIsNew = (baseIt == baseReg.keys.end());

        if (curK.isLink) {
            if (keyIsNew) {
                WriteU8(regOut, static_cast<uint8_t>(DeltaOp::CreateLink));
                WriteU8(regOut, curK.rootId);
                WriteWStr(regOut, curK.relPath);
                WriteBytes(regOut, curK.linkTarget);
                ++regLinksAdded;
            }
            continue;
        }

        if (keyIsNew) {
            WriteU8(regOut, static_cast<uint8_t>(DeltaOp::CreateKey));
            WriteU8(regOut, curK.rootId);
            WriteWStr(regOut, curK.relPath);
            ++regKeysAdded;
        }

        for (const auto& vkv : curK.valuesLower) {
            const auto& curV = vkv.second;
            bool needWrite = keyIsNew;
            if (!needWrite) {
                auto bvIt = baseIt->second.valuesLower.find(vkv.first);
                if (bvIt == baseIt->second.valuesLower.end() ||
                    bvIt->second.type != curV.type ||
                    bvIt->second.data != curV.data) {
                    needWrite = true;
                }
            }
            if (needWrite) {
                // Skip container-noisy winmgmt addition to Svchost\netsvcs because Winmgmt is excluded
                if (curK.rootId == 0 &&
                    ToLower(curK.relPath) == L"microsoft\\windows nt\\currentversion\\svchost" &&
                    ToLower(curV.name) == L"netsvcs") {
                    continue;
                }
                WriteU8(regOut, static_cast<uint8_t>(DeltaOp::SetValue));
                WriteU8(regOut, curK.rootId);
                WriteWStr(regOut, curK.relPath);
                WriteWStr(regOut, curV.name);
                WriteU32(regOut, curV.type);
                WriteBytes(regOut, curV.data);
                ++regValuesSet;
            }
        }
    }
    WriteU8(regOut, 0); // EOF sentinel
    if (!regOut.good()) {
        fwprintf(stderr, L"[ERR] Error writing reg_delta.bin\n");
        return 1;
    }

    wprintf(L"[OK] Extracted FoD delta: %zu added files, %zu modified files (%.2f MB), %zu new dirs, %zu new reg keys (%zu links), %zu reg values\n",
            filesAdded, filesModified, static_cast<double>(bytesCopied) / (1024.0 * 1024.0),
            dirsCreated, regKeysAdded, regLinksAdded, regValuesSet);
    return 0;
}

std::wstring FullSubKey(uint8_t rootId, const std::wstring& relPath) {
    const wchar_t* base = (rootId == 0) ? L"SOFTWARE" : L"SYSTEM\\CurrentControlSet";
    if (relPath.empty()) return base;
    return std::wstring(base) + L"\\" + relPath;
}

LSTATUS OpenOrCreateWithBackupRestore(const std::wstring& fullSubKey, DWORD extraOptions, HKEY* outKey) {
    DWORD disp = 0;
    LSTATUS st = RegCreateKeyExW(HKEY_LOCAL_MACHINE, fullSubKey.c_str(), 0, nullptr,
                                 extraOptions, KEY_SET_VALUE | KEY_CREATE_SUB_KEY | KEY_WOW64_64KEY,
                                 nullptr, outKey, &disp);
    if (st == ERROR_ACCESS_DENIED) {
        st = RegCreateKeyExW(HKEY_LOCAL_MACHINE, fullSubKey.c_str(), 0, nullptr,
                             REG_OPTION_BACKUP_RESTORE | extraOptions,
                             KEY_SET_VALUE | KEY_CREATE_SUB_KEY | KEY_WOW64_64KEY,
                             nullptr, outKey, &disp);
    }
    return st;
}

int CmdApply(const std::wstring& deltaPath) {
    std::ifstream is(deltaPath, std::ios::binary);
    if (!is) {
        fwprintf(stderr, L"[ERR] Failed to open %s\n", deltaPath.c_str());
        return 1;
    }
    uint32_t magic = 0;
    if (!ReadU32(is, magic) || magic != kRegDeltaMagic) {
        fwprintf(stderr, L"[ERR] Invalid reg_delta.bin header\n");
        return 1;
    }

    size_t keysApplied = 0, valsApplied = 0, linksApplied = 0;
    while (true) {
        uint8_t op = 0;
        if (!ReadU8(is, op)) {
            fwprintf(stderr, L"[ERR] Unexpected EOF in reg_delta.bin\n");
            return 1;
        }
        if (op == 0) break;

        uint8_t rootId = 0;
        std::wstring relPath;
        if (!ReadU8(is, rootId) || rootId > 1 || !ReadWStr(is, relPath)) {
            fwprintf(stderr, L"[ERR] Corrupt record in reg_delta.bin\n");
            return 1;
        }
        std::wstring full = FullSubKey(rootId, relPath);

        if (op == static_cast<uint8_t>(DeltaOp::CreateKey)) {
            HKEY hKey = nullptr;
            LSTATUS st = OpenOrCreateWithBackupRestore(full, REG_OPTION_NON_VOLATILE, &hKey);
            if (st != ERROR_SUCCESS) {
                fwprintf(stderr, L"[ERR] CreateKey failed for HKLM\\%s (err=%ld)\n", full.c_str(), st);
                return 1;
            }
            RegCloseKey(hKey);
            ++keysApplied;
        } else if (op == static_cast<uint8_t>(DeltaOp::CreateLink)) {
            std::vector<BYTE> target;
            if (!ReadBytes(is, target)) return 1;
            HKEY hKey = nullptr;
            LSTATUS st = OpenOrCreateWithBackupRestore(full, REG_OPTION_CREATE_LINK | REG_OPTION_NON_VOLATILE, &hKey);
            if (st != ERROR_SUCCESS) {
                fwprintf(stderr, L"[ERR] CreateLink failed for HKLM\\%s (err=%ld)\n", full.c_str(), st);
                return 1;
            }
            st = RegSetValueExW(hKey, L"SymbolicLinkValue", 0, REG_LINK, target.data(), static_cast<DWORD>(target.size()));
            RegCloseKey(hKey);
            if (st != ERROR_SUCCESS) {
                fwprintf(stderr, L"[ERR] SetLinkValue failed for HKLM\\%s (err=%ld)\n", full.c_str(), st);
                return 1;
            }
            ++linksApplied;
        } else if (op == static_cast<uint8_t>(DeltaOp::SetValue)) {
            std::wstring valName;
            uint32_t type = 0;
            std::vector<BYTE> data;
            if (!ReadWStr(is, valName) || !ReadU32(is, type) || !ReadBytes(is, data)) {
                fwprintf(stderr, L"[ERR] Corrupt SetValue record in reg_delta.bin\n");
                return 1;
            }
            HKEY hKey = nullptr;
            LSTATUS st = OpenOrCreateWithBackupRestore(full, REG_OPTION_NON_VOLATILE, &hKey);
            if (st != ERROR_SUCCESS) {
                fwprintf(stderr, L"[ERR] Open/CreateKey for SetValue failed for HKLM\\%s (err=%ld)\n", full.c_str(), st);
                return 1;
            }
            BYTE dummy = 0;
            const BYTE* ptr = data.empty() ? &dummy : data.data();
            st = RegSetValueExW(hKey, valName.empty() ? nullptr : valName.c_str(), 0, type, ptr, static_cast<DWORD>(data.size()));
            RegCloseKey(hKey);
            if (st != ERROR_SUCCESS) {
                fwprintf(stderr, L"[ERR] RegSetValueExW failed for HKLM\\%s [%s] (err=%ld)\n",
                         full.c_str(), valName.c_str(), st);
                return 1;
            }
            ++valsApplied;
        } else {
            fwprintf(stderr, L"[ERR] Unknown opcode %u in reg_delta.bin\n", static_cast<unsigned>(op));
            return 1;
        }
    }

    wprintf(L"[OK] Applied registry delta: %zu keys, %zu links, %zu values\n", keysApplied, linksApplied, valsApplied);
    return 0;
}

} // namespace

int wmain(int argc, wchar_t* argv[]) {
    if (GetFileAttributesW(L"C:\\Windows\\System32\\win32u.dll") != INVALID_FILE_ATTRIBUTES) {
        fwprintf(stderr, L"[ABORT] win32u.dll detected in System32. Refusing to run on a non-Nano-Server host OS.\n");
        return 1;
    }
    if (argc < 3) {
        fwprintf(stderr, L"Usage:\n"
                         L"  fod_transplant.exe snapshot <state-dir>\n"
                         L"  fod_transplant.exe extract <state-dir> <out-dir> [--exclude <abs-path>]...\n"
                         L"  fod_transplant.exe apply <reg-delta-bin>\n");
        return 2;
    }
    if (!EnablePrivilege(L"SeBackupPrivilege") || !EnablePrivilege(L"SeRestorePrivilege")) {
        fwprintf(stderr, L"[ERR] Cannot enable SeBackupPrivilege/SeRestorePrivilege (err=%lu).\n", GetLastError());
        return 1;
    }
    std::wstring cmd = argv[1];
    if (_wcsicmp(cmd.c_str(), L"snapshot") == 0 && argc == 3) {
        return CmdSnapshot(argv[2]);
    }
    if (_wcsicmp(cmd.c_str(), L"extract") == 0 && argc >= 4) {
        std::vector<std::wstring> extra;
        for (int i = 4; i < argc; ++i) {
            if (_wcsicmp(argv[i], L"--exclude") == 0 && i + 1 < argc) {
                extra.push_back(ToLower(TrimTrailingSlashes(argv[++i])));
            } else {
                fwprintf(stderr, L"[ERR] Unknown argument: %s\n", argv[i]);
                return 2;
            }
        }
        return CmdExtract(argv[2], argv[3], extra);
    }
    if (_wcsicmp(cmd.c_str(), L"apply") == 0 && argc == 3) {
        return CmdApply(argv[2]);
    }
    fwprintf(stderr, L"[ERR] Invalid arguments.\n");
    return 2;
}
