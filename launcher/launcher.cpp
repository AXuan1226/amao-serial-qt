#include <windows.h>
#include <shlobj.h>

#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

namespace {

#pragma pack(push, 1)
struct Footer
{
    char magic[8];
    std::uint64_t dirOffset;
    std::uint64_t dirSize;
    std::uint64_t payloadStart;
};
#pragma pack(pop)

static_assert(sizeof(Footer) == 32, "Footer layout");

constexpr char kFooterMagic[8] = {'A', 'M', 'A', 'O', 'S', 'F', 'X', '1'};
constexpr char kDirMagic[8] = {'A', 'M', 'A', 'O', 'D', 'I', 'R', '1'};

struct FileEntry
{
    std::wstring relPath;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
};

std::wstring modulePath()
{
    std::vector<wchar_t> buffer(1024);
    while (true) {
        const DWORD n = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (n == 0)
            return std::wstring();
        if (n < buffer.size())
            return std::wstring(buffer.data(), n);
        buffer.resize(buffer.size() * 2);
    }
}

std::uint32_t readU32(const unsigned char *p)
{
    std::uint32_t v = 0;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

std::uint64_t readU64(const unsigned char *p)
{
    std::uint64_t v = 0;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

bool readAt(HANDLE file, std::uint64_t offset, void *buffer, DWORD bytes)
{
    LARGE_INTEGER pos;
    pos.QuadPart = static_cast<LONGLONG>(offset);
    if (!SetFilePointerEx(file, pos, nullptr, FILE_BEGIN))
        return false;
    DWORD total = 0;
    while (total < bytes) {
        DWORD read = 0;
        if (!ReadFile(file, static_cast<char *>(buffer) + total, bytes - total, &read, nullptr) || read == 0)
            return false;
        total += read;
    }
    return true;
}

bool findFooter(HANDLE self, std::uint64_t fileSize, Footer &footer)
{
    constexpr std::uint64_t kScanBytes = 1024 * 1024;
    const std::uint64_t tailSize = fileSize < kScanBytes ? fileSize : kScanBytes;
    if (tailSize < sizeof(Footer))
        return false;
    std::vector<unsigned char> tail(static_cast<size_t>(tailSize));
    if (!readAt(self, fileSize - tailSize, tail.data(), static_cast<DWORD>(tail.size())))
        return false;
    for (size_t i = tail.size() - sizeof(Footer) + 1; i-- > 0;) {
        if (std::memcmp(tail.data() + i, kFooterMagic, 8) != 0)
            continue;
        Footer candidate{};
        std::memcpy(&candidate, tail.data() + i, sizeof(Footer));
        if (candidate.payloadStart < candidate.dirOffset + candidate.dirSize)
            continue;
        footer = candidate;
        return true;
    }
    return false;
}

std::wstring utf8ToWide(const std::string &text)
{
    if (text.empty())
        return std::wstring();
    const int needed = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (needed <= 0)
        return std::wstring();
    std::wstring result(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), needed);
    return result;
}

void showError(const std::wstring &message)
{
    MessageBoxW(nullptr, message.c_str(), L"AmaoSerialQt", MB_OK | MB_ICONERROR);
}

bool parseDirectory(HANDLE self, const Footer &footer, std::vector<FileEntry> &entries, std::string &id)
{
    if (footer.dirSize < 8 + 4 + 4 + 4 || footer.dirSize > 64 * 1024 * 1024)
        return false;
    std::vector<unsigned char> data(static_cast<size_t>(footer.dirSize));
    if (!readAt(self, footer.dirOffset, data.data(), static_cast<DWORD>(data.size())))
        return false;
    const unsigned char *p = data.data();
    const unsigned char *end = data.data() + data.size();
    if (std::memcmp(p, kDirMagic, 8) != 0)
        return false;
    p += 8;
    if (readU32(p) != 1)
        return false;
    p += 4;
    const std::uint32_t count = readU32(p);
    p += 4;
    const std::uint32_t idLen = readU32(p);
    p += 4;
    if (p + idLen > end)
        return false;
    id.assign(reinterpret_cast<const char *>(p), idLen);
    p += idLen;
    if (count > 10000)
        return false;
    entries.clear();
    entries.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        if (p + 4 + 8 + 8 > end)
            return false;
        const std::uint32_t pathLen = readU32(p);
        p += 4;
        const std::uint64_t relOffset = readU64(p);
        p += 8;
        const std::uint64_t size = readU64(p);
        p += 8;
        if (p + pathLen > end)
            return false;
        std::string pathUtf8(reinterpret_cast<const char *>(p), pathLen);
        p += pathLen;
        FileEntry entry;
        entry.relPath = utf8ToWide(pathUtf8);
        if (entry.relPath.empty() || entry.relPath.find(L"..") != std::wstring::npos)
            return false;
        entry.offset = footer.payloadStart + relOffset;
        entry.size = size;
        entries.push_back(std::move(entry));
    }
    return p == end;
}

bool extractPayload(HANDLE self, const std::vector<FileEntry> &entries,
                    const std::wstring &destination)
{
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::create_directories(fs::path(destination), ec);
    if (ec)
        return false;
    constexpr DWORD kChunk = 256 * 1024;
    std::vector<unsigned char> buffer(kChunk);
    for (const FileEntry &entry : entries) {
        const fs::path dest = fs::path(destination) / fs::path(entry.relPath);
        fs::create_directories(dest.parent_path(), ec);
        if (ec)
            return false;
        HANDLE out = CreateFileW(dest.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                 FILE_ATTRIBUTE_NORMAL, nullptr);
        if (out == INVALID_HANDLE_VALUE)
            return false;
        std::uint64_t remaining = entry.size;
        std::uint64_t offset = entry.offset;
        bool ok = true;
        while (remaining > 0) {
            const DWORD chunk = static_cast<DWORD>(remaining < kChunk ? remaining : kChunk);
            if (!readAt(self, offset, buffer.data(), chunk)) {
                ok = false;
                break;
            }
            DWORD written = 0;
            if (!WriteFile(out, buffer.data(), chunk, &written, nullptr) || written != chunk) {
                ok = false;
                break;
            }
            offset += chunk;
            remaining -= chunk;
        }
        CloseHandle(out);
        if (!ok)
            return false;
    }
    return true;
}

void cleanupOldRuntimes(const std::wstring &root, const std::wstring &currentDirName)
{
    namespace fs = std::filesystem;
    std::error_code ec;
    for (fs::directory_iterator it(fs::path(root), fs::directory_options::skip_permission_denied, ec), end;
         !ec && it != end; it.increment(ec)) {
        std::error_code entryEc;
        if (!it->is_directory(entryEc))
            continue;
        const std::wstring name = it->path().filename().wstring();
        if (name.rfind(L"runtime_", 0) == 0 && name != currentDirName)
            fs::remove_all(it->path(), entryEc);
    }
}

std::wstring extractArguments()
{
    const wchar_t *p = GetCommandLineW();
    while (p && (*p == L' ' || *p == L'\t'))
        ++p;
    if (!p)
        return std::wstring();
    if (*p == L'"') {
        ++p;
        while (*p && *p != L'"')
            ++p;
        if (*p == L'"')
            ++p;
    } else {
        while (*p && *p != L' ' && *p != L'\t')
            ++p;
    }
    while (*p == L' ' || *p == L'\t')
        ++p;
    return std::wstring(p);
}

std::wstring localAppDataDir()
{
    PWSTR path = nullptr;
    std::wstring result;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &path)) && path) {
        result = path;
        CoTaskMemFree(path);
    }
    if (result.empty()) {
        wchar_t temp[MAX_PATH + 1] = {};
        GetTempPathW(MAX_PATH, temp);
        result = temp;
    }
    return result;
}

int run()
{
    const std::wstring selfPath = modulePath();
    if (selfPath.empty()) {
        showError(L"无法获取程序路径");
        return 1;
    }
    HANDLE self = CreateFileW(selfPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (self == INVALID_HANDLE_VALUE) {
        showError(L"无法打开程序自身文件");
        return 1;
    }
    LARGE_INTEGER fileSize;
    if (!GetFileSizeEx(self, &fileSize) || fileSize.QuadPart < static_cast<LONGLONG>(sizeof(Footer))) {
        CloseHandle(self);
        showError(L"程序文件不完整");
        return 1;
    }
    Footer footer{};
    if (!findFooter(self, static_cast<std::uint64_t>(fileSize.QuadPart), footer)) {
        CloseHandle(self);
        showError(L"未找到内置运行库数据");
        return 1;
    }
    std::vector<FileEntry> entries;
    std::string id;
    if (!parseDirectory(self, footer, entries, id) || id.empty()) {
        CloseHandle(self);
        showError(L"内置运行库目录损坏");
        return 1;
    }
    const std::wstring idW = utf8ToWide(id);
    const std::wstring dirName = L"runtime_" + idW;
    std::wstring runtimeDir;
    std::wstring usedRoot;

    std::vector<std::wstring> roots;
    roots.push_back(localAppDataDir() + L"\\AmaoSerialQt");
    const std::wstring exeDir = std::filesystem::path(selfPath).parent_path().wstring();
    roots.push_back(exeDir + L"\\AmaoSerialQt_runtime");
    if (const wchar_t *temp = _wgetenv(L"TEMP"))
        roots.push_back(std::wstring(temp) + L"\\AmaoSerialQt");

    for (const std::wstring &root : roots) {
        const std::wstring dir = root + L"\\" + dirName;
        const std::wstring marker = dir + L"\\.complete";
        if (GetFileAttributesW(marker.c_str()) != INVALID_FILE_ATTRIBUTES &&
            GetFileAttributesW((dir + L"\\AmaoSerialQtApp.exe").c_str()) != INVALID_FILE_ATTRIBUTES) {
            runtimeDir = dir;
            usedRoot = root;
            break;
        }
        std::error_code ec;
        std::filesystem::remove_all(std::filesystem::path(dir), ec);
        if (!extractPayload(self, entries, dir))
            continue;
        HANDLE markerFile = CreateFileW(marker.c_str(), GENERIC_WRITE, 0, nullptr,
                                        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (markerFile != INVALID_HANDLE_VALUE) {
            DWORD written = 0;
            WriteFile(markerFile, id.data(), static_cast<DWORD>(id.size()), &written, nullptr);
            CloseHandle(markerFile);
        }
        runtimeDir = dir;
        usedRoot = root;
        break;
    }
    CloseHandle(self);
    if (runtimeDir.empty()) {
        showError(L"释放运行库失败，请检查磁盘空间或杀毒软件是否拦截");
        return 1;
    }
    cleanupOldRuntimes(usedRoot, dirName);

    const std::wstring appExe = runtimeDir + L"\\AmaoSerialQtApp.exe";
    if (GetFileAttributesW(appExe.c_str()) == INVALID_FILE_ATTRIBUTES) {
        showError(L"找不到主程序 AmaoSerialQtApp.exe");
        return 1;
    }
    std::wstring commandLine = L"\"" + appExe + L"\"";
    const std::wstring args = extractArguments();
    if (!args.empty())
        commandLine += L" " + args;

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(appExe.c_str(), commandLine.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, runtimeDir.c_str(), &si, &pi)) {
        showError(L"启动主程序失败");
        return 1;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}

} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    return run();
}
