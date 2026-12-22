// =====================================================================
//  RestoreIcons (v2) - companion of LivelyIconTinter v2
//
//  Build (MSVC):
//    cl /std:c++17 /EHsc /O2 RestoreIcons.cpp /link /SUBSYSTEM:WINDOWS
//
//  What it does:
//    1. Stops LivelyIconTinter.exe
//    2. Puts every shortcut back to its original icon (.lnk and .url)
//    3. Deletes ONLY the generated tinted .ico files
//    4. Refreshes Explorer
//
//  What it does NOT delete (your originals stay safe):
//    - original_icons.txt  (record of every original icon location)
//    - Backup\             (byte-for-byte copies of the original .lnk files)
// =====================================================================
#define UNICODE
#define _UNICODE
#define NOMINMAX

#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlguid.h>
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "user32.lib")

namespace fs = std::filesystem;

// Same switches as the tinter
constexpr bool RESTART_EXPLORER = true;
constexpr bool CLEAR_ICON_CACHE = true;

static std::wstring ToLower(std::wstring s)
{
    for (auto &c : s)
        c = static_cast<wchar_t>(towlower(c));
    return s;
}

static fs::path KnownFolder(REFKNOWNFOLDERID id)
{
    wchar_t *p = nullptr;
    fs::path out;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)) && p)
        out = p;
    CoTaskMemFree(p);
    return out;
}

static std::wstring ReadTextUtf8(const fs::path &p)
{
    std::ifstream f(p, std::ios::binary);
    if (!f)
        return L"";
    std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (s.empty())
        return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    if (!w.empty() && w[0] == 0xFEFF)
        w.erase(0, 1);
    return w;
}

static void RunHidden(const std::wstring &exe, const std::wstring &args, DWORD waitMs = 8000)
{
    SHELLEXECUTEINFOW sei = {sizeof(sei)};
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    sei.lpFile = exe.c_str();
    sei.lpParameters = args.c_str();
    sei.nShow = SW_HIDE;
    if (ShellExecuteExW(&sei) && sei.hProcess)
    {
        WaitForSingleObject(sei.hProcess, waitMs);
        CloseHandle(sei.hProcess);
    }
}

static bool RestoreLnk(const std::wstring &lnkPath, const std::wstring &origIconPath, int origIconIndex)
{
    IShellLinkW *psl = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void **)&psl)))
        return false;
    bool success = false;
    IPersistFile *ppf = nullptr;
    if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (void **)&ppf)))
    {
        if (SUCCEEDED(ppf->Load(lnkPath.c_str(), STGM_READ)))
        {
            psl->SetIconLocation(origIconPath.c_str(), origIconIndex);
            success = SUCCEEDED(ppf->Save(lnkPath.c_str(), TRUE));
        }
        ppf->Release();
    }
    psl->Release();
    return success;
}

static bool RestoreUrl(const std::wstring &urlPath, const std::wstring &origIconPath, int origIconIndex)
{
    if (origIconPath.empty())
    {
        WritePrivateProfileStringW(L"InternetShortcut", L"IconFile", nullptr, urlPath.c_str());
        WritePrivateProfileStringW(L"InternetShortcut", L"IconIndex", nullptr, urlPath.c_str());
        return true;
    }
    BOOL a = WritePrivateProfileStringW(L"InternetShortcut", L"IconFile", origIconPath.c_str(), urlPath.c_str());
    BOOL b = WritePrivateProfileStringW(L"InternetShortcut", L"IconIndex", std::to_wstring(origIconIndex).c_str(), urlPath.c_str());
    return a && b;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    // 1. Stop the tinter
    RunHidden(L"taskkill.exe", L"/F /IM LivelyIconTinter.exe");

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    fs::path baseDir = KnownFolder(FOLDERID_LocalAppData) / L"LivelyIconTinter";
    fs::path dbFile = baseDir / L"original_icons.txt";

    std::error_code ec;
    if (!fs::exists(dbFile, ec))
    {
        MessageBoxW(nullptr, L"No icon backup file (original_icons.txt) was found.", L"Restore Icons", MB_OK | MB_ICONINFORMATION);
        CoUninitialize();
        return 0;
    }

    // The db is append-only: if a shortcut appears several times, the last line wins
    struct Entry
    {
        std::wstring path, icon;
        int idx = 0;
    };
    std::map<std::wstring, Entry> entries;
    std::wstring text = ReadTextUtf8(dbFile);
    size_t pos = 0;
    while (pos <= text.size())
    {
        size_t nl = text.find(L'\n', pos);
        std::wstring line = text.substr(pos, nl == std::wstring::npos ? std::wstring::npos : nl - pos);
        pos = (nl == std::wstring::npos) ? text.size() + 1 : nl + 1;
        while (!line.empty() && line.back() == L'\r')
            line.pop_back();
        size_t s1 = line.find(L'|'), s2 = line.rfind(L'|');
        if (s1 == std::wstring::npos || s1 == s2)
            continue;
        Entry e;
        e.path = line.substr(0, s1);
        e.icon = line.substr(s1 + 1, s2 - s1 - 1);
        try
        {
            e.idx = std::stoi(line.substr(s2 + 1));
        }
        catch (...)
        {
            continue;
        }
        entries[ToLower(e.path)] = e;
    }

    int restored = 0, failed = 0, missing = 0;
    for (auto &kv : entries)
    {
        const Entry &e = kv.second;
        if (!fs::exists(e.path, ec))
        {
            missing++;
            continue;
        }
        std::wstring ext = ToLower(fs::path(e.path).extension().wstring());
        bool ok = (ext == L".url") ? RestoreUrl(e.path, e.icon, e.idx) : RestoreLnk(e.path, e.icon, e.idx);
        ok ? restored++ : failed++;
    }

    // 2. Delete only the generated tinted icons, and only if every shortcut was restored
    //    (otherwise the failed ones would point at deleted files and show blank icons).
    //    The db and Backup\ are kept on purpose.
    if (failed == 0)
    {
        fs::remove_all(baseDir / L"Desktop", ec);
        fs::remove_all(baseDir / L"StartMenu", ec);
        fs::remove_all(baseDir / L"Taskbar", ec);
    }

    // 3. Make Explorer / Start / taskbar reload the restored icons
    RunHidden(L"taskkill.exe", L"/F /IM StartMenuExperienceHost.exe");
    if (RESTART_EXPLORER)
    {
        RunHidden(L"taskkill.exe", L"/F /IM explorer.exe");
        if (CLEAR_ICON_CACHE)
        {
            fs::path local = KnownFolder(FOLDERID_LocalAppData);
            fs::remove(local / L"IconCache.db", ec);
            for (auto &f : fs::directory_iterator(local / L"Microsoft" / L"Windows" / L"Explorer", ec))
            {
                std::wstring n = ToLower(f.path().filename().wstring());
                if (n.rfind(L"iconcache_", 0) == 0)
                    fs::remove(f.path(), ec);
            }
        }
        bool back = false;
        for (int i = 0; i < 16 && !back; ++i)
        {
            Sleep(500);
            back = FindWindowW(L"Shell_TrayWnd", nullptr) != nullptr;
        }
        if (!back)
            ShellExecuteW(nullptr, L"open", L"explorer.exe", nullptr, nullptr, SW_SHOWNORMAL);
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST | SHCNF_FLUSH, nullptr, nullptr);

    CoUninitialize();

    std::wstring msg = L"Restored " + std::to_wstring(restored) + L" icons to their originals.";
    if (failed)
        msg += L"\n" + std::to_wstring(failed) + L" could not be restored (run as administrator). The tinted icons were kept so nothing goes blank - run this again as administrator.";
    if (missing)
        msg += L"\n" + std::to_wstring(missing) + L" shortcuts no longer exist and were skipped.";
    msg += L"\n\nYour original-icon records and .lnk backups were kept in:\n" + baseDir.wstring();
    MessageBoxW(nullptr, msg.c_str(), L"Restore Icons", MB_OK | MB_ICONINFORMATION);
    return 0;
}
