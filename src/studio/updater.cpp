// Copyright (c) 2026 Muhammad Rashid K
// In-app update checker and installer for every Live Chat Studio package port.
#include "updater.hpp"

#include <gio/gio.h>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#else
#include <windows.h>
#endif

#include <chrono>
#include <functional>
#include <sstream>
#include <thread>

#ifndef LIVE_CHAT_OVERLAY_VERSION
#define LIVE_CHAT_OVERLAY_VERSION "0.6.0"
#endif

namespace {

constexpr const char* kReleasesApi =
    "https://api.github.com/repos/mrashieee/live-chat-studio/releases/latest";
constexpr const char* kReleasesPage =
    "https://github.com/mrashieee/live-chat-studio/releases";
constexpr const char* kRepoFlake = "github:mrashieee/live-chat-studio";

enum class UpdateKind { Windows, Deb, Rpm, Arch, AppImage, Nix, Flatpak, Source, LinuxGeneric };

struct UpdateAsset {
    std::string name;
    std::string url;
};

struct UpdateInfo {
    bool ok = false;
    std::string error;
    std::string current_version = LIVE_CHAT_OVERLAY_VERSION;
    std::string latest_version;
    std::string tag;
    std::string html_url;
    std::string asset_name;
    std::string asset_url;
    std::vector<UpdateAsset> assets;
    UpdateKind kind = UpdateKind::LinuxGeneric;
    bool update_available = false;
};

struct InstallResult {
    bool ok = false;
    bool quit_after = false;
    std::string message;
    std::string restart_exe;
};

UpdateInfo g_info;
bool g_busy = false;
AdwActionRow* g_update_row = nullptr;
GtkWidget* g_check_btn = nullptr;
GtkWidget* g_install_btn = nullptr;
GtkWidget* g_restart_btn = nullptr;
GtkWidget* g_release_btn = nullptr;
std::string g_restart_exe;

std::string lower_copy(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool ends_with(const std::string& s, const std::string& suffix)
{
    return s.size() >= suffix.size() &&
           s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

fs::path executable_path()
{
#ifdef _WIN32
    wchar_t buf[32768];
    DWORD n = GetModuleFileNameW(nullptr, buf, 32768);
    if (n == 0)
        return {};
    gchar* utf8 = g_utf16_to_utf8(reinterpret_cast<const gunichar2*>(buf), n,
                                  nullptr, nullptr, nullptr);
    if (!utf8)
        return {};
    fs::path p = fs::path(utf8);
    g_free(utf8);
    return p;
#else
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0)
        return {};
    buf[n] = '\0';
    return fs::path(buf);
#endif
}

bool read_text_file(const fs::path& path, std::string& out)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
        return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

UpdateKind detect_update_kind()
{
    if (const char* forced = g_getenv("LIVE_CHAT_STUDIO_PACKAGE_KIND"); forced && *forced) {
        std::string k = lower_copy(forced);
        if (k == "windows") return UpdateKind::Windows;
        if (k == "deb" || k == "debian" || k == "ubuntu") return UpdateKind::Deb;
        if (k == "rpm" || k == "fedora" || k == "suse") return UpdateKind::Rpm;
        if (k == "arch") return UpdateKind::Arch;
        if (k == "appimage") return UpdateKind::AppImage;
        if (k == "nix") return UpdateKind::Nix;
        if (k == "flatpak") return UpdateKind::Flatpak;
        if (k == "source") return UpdateKind::Source;
        if (k == "linux") return UpdateKind::LinuxGeneric;
    }
#ifdef _WIN32
    return UpdateKind::Windows;
#else
    const char* flatpak = g_getenv("FLATPAK_ID");
    if ((flatpak && *flatpak) || fs::exists("/.flatpak-info"))
        return UpdateKind::Flatpak;
    if (const char* appimage = g_getenv("APPIMAGE"); appimage && *appimage)
        return UpdateKind::AppImage;
    fs::path exe = executable_path();
    std::string exe_s = exe.string();
    if (exe_s.rfind("/nix/store/", 0) == 0 || project_root().rfind("/nix/store/", 0) == 0)
        return UpdateKind::Nix;
    if (ends_with(exe_s, ".AppImage") || exe_s.find(".mount_") != std::string::npos)
        return UpdateKind::AppImage;
    if (fs::exists(fs::path(project_root()) / ".git") ||
        fs::exists(fs::path(project_root()) / "meson.build"))
        return UpdateKind::Source;
    std::string os_release;
    if (read_text_file("/etc/os-release", os_release)) {
        std::string lo = lower_copy(os_release);
        if (lo.find("debian") != std::string::npos || lo.find("ubuntu") != std::string::npos ||
            lo.find("linuxmint") != std::string::npos || lo.find("pop!_os") != std::string::npos)
            return UpdateKind::Deb;
        if (lo.find("fedora") != std::string::npos || lo.find("rhel") != std::string::npos ||
            lo.find("centos") != std::string::npos || lo.find("suse") != std::string::npos)
            return UpdateKind::Rpm;
        if (lo.find("arch") != std::string::npos || lo.find("manjaro") != std::string::npos ||
            lo.find("endeavouros") != std::string::npos)
            return UpdateKind::Arch;
    }
    if (!exe_s.empty() && exe_s[0] != '/')
        return UpdateKind::LinuxGeneric;
    if (exe_s.rfind("/usr/", 0) != 0)
        return UpdateKind::Source;
    return UpdateKind::LinuxGeneric;
#endif
}

std::string kind_label(UpdateKind kind)
{
    switch (kind) {
    case UpdateKind::Windows: return "Windows portable ZIP";
    case UpdateKind::Deb: return "Debian / Ubuntu package (.deb)";
    case UpdateKind::Rpm: return "Fedora / RPM package (.rpm)";
    case UpdateKind::Arch: return "Arch package (.pkg.tar.zst)";
    case UpdateKind::AppImage: return "AppImage";
    case UpdateKind::Nix: return "Nix / NixOS";
    case UpdateKind::Flatpak: return "Flatpak";
    case UpdateKind::Source: return "source checkout";
    default: return "generic Linux install";
    }
}

bool kind_has_asset(UpdateKind kind)
{
    return kind == UpdateKind::Windows || kind == UpdateKind::Deb || kind == UpdateKind::Rpm ||
           kind == UpdateKind::Arch || kind == UpdateKind::AppImage;
}

void select_asset(UpdateInfo& info)
{
    info.asset_name.clear();
    info.asset_url.clear();
    for (const auto& a : info.assets) {
        std::string n = a.name;
        std::string lo = lower_copy(n);
        bool match = false;
        switch (info.kind) {
        case UpdateKind::Windows:
            match = ends_with(lo, ".zip") && lo.find("windows") != std::string::npos &&
                    (lo.find("x64") != std::string::npos || lo.find("x86_64") != std::string::npos);
            break;
        case UpdateKind::Deb:
            match = ends_with(lo, ".deb") && lo.find("amd64") != std::string::npos &&
                    lo.find("dbgsym") == std::string::npos && lo.find("debug") == std::string::npos;
            break;
        case UpdateKind::Rpm:
            match = ends_with(lo, ".rpm") && lo.find("x86_64") != std::string::npos &&
                    lo.find("debuginfo") == std::string::npos &&
                    lo.find("debugsource") == std::string::npos;
            break;
        case UpdateKind::Arch:
            match = ends_with(lo, ".pkg.tar.zst") && lo.find("x86_64") != std::string::npos &&
                    lo.find("debug") == std::string::npos;
            break;
        case UpdateKind::AppImage:
            match = ends_with(lo, ".appimage");
            break;
        default:
            break;
        }
        if (match) {
            info.asset_name = a.name;
            info.asset_url = a.url;
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Minimal JSON parser for GitHub's latest-release response
// ---------------------------------------------------------------------------

size_t skip_ws(const std::string& s, size_t p)
{
    while (p < s.size() && (s[p] == ' ' || s[p] == '\n' || s[p] == '\r' || s[p] == '\t'))
        ++p;
    return p;
}

bool parse_json_string(const std::string& s, size_t& p, std::string& out)
{
    p = skip_ws(s, p);
    if (p >= s.size() || s[p] != '"')
        return false;
    ++p;
    out.clear();
    while (p < s.size()) {
        char c = s[p++];
        if (c == '"')
            return true;
        if (c != '\\') {
            out.push_back(c);
            continue;
        }
        if (p >= s.size())
            return false;
        char e = s[p++];
        switch (e) {
        case '"': out.push_back('"'); break;
        case '\\': out.push_back('\\'); break;
        case '/': out.push_back('/'); break;
        case 'b': out.push_back('\b'); break;
        case 'f': out.push_back('\f'); break;
        case 'n': out.push_back('\n'); break;
        case 'r': out.push_back('\r'); break;
        case 't': out.push_back('\t'); break;
        case 'u': {
            if (p + 4 > s.size())
                return false;
            unsigned code = 0;
            for (int i = 0; i < 4; ++i) {
                char h = s[p++];
                code <<= 4;
                if (h >= '0' && h <= '9') code |= static_cast<unsigned>(h - '0');
                else if (h >= 'a' && h <= 'f') code |= static_cast<unsigned>(h - 'a' + 10);
                else if (h >= 'A' && h <= 'F') code |= static_cast<unsigned>(h - 'A' + 10);
                else return false;
            }
            if (code < 0x80) {
                out.push_back(static_cast<char>(code));
            } else if (code < 0x800) {
                out.push_back(static_cast<char>(0xC0 | (code >> 6)));
                out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
            } else {
                out.push_back(static_cast<char>(0xE0 | (code >> 12)));
                out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
            }
            break;
        }
        default:
            out.push_back(e);
            break;
        }
    }
    return false;
}

bool skip_json_value(const std::string& s, size_t& p)
{
    p = skip_ws(s, p);
    if (p >= s.size())
        return false;
    char c = s[p];
    if (c == '"') {
        std::string tmp;
        return parse_json_string(s, p, tmp);
    }
    if (c == '{' || c == '[') {
        char open = c, close = c == '{' ? '}' : ']';
        ++p;
        p = skip_ws(s, p);
        if (p < s.size() && s[p] == close) {
            ++p;
            return true;
        }
        for (;;) {
            p = skip_ws(s, p);
            if (open == '{') {
                std::string key;
                if (!parse_json_string(s, p, key))
                    return false;
                p = skip_ws(s, p);
                if (p >= s.size() || s[p] != ':')
                    return false;
                ++p;
            }
            if (!skip_json_value(s, p))
                return false;
            p = skip_ws(s, p);
            if (p >= s.size())
                return false;
            if (s[p] == ',') {
                ++p;
                continue;
            }
            if (s[p] == close) {
                ++p;
                return true;
            }
            return false;
        }
    }
    while (p < s.size() && s[p] != ',' && s[p] != '}' && s[p] != ']' &&
           s[p] != ' ' && s[p] != '\n' && s[p] != '\r' && s[p] != '\t')
        ++p;
    return true;
}

bool parse_asset_object(const std::string& s, size_t& p, UpdateAsset& asset)
{
    p = skip_ws(s, p);
    if (p >= s.size() || s[p] != '{')
        return false;
    ++p;
    for (;;) {
        p = skip_ws(s, p);
        if (p < s.size() && s[p] == '}') {
            ++p;
            return true;
        }
        std::string key;
        if (!parse_json_string(s, p, key))
            return false;
        p = skip_ws(s, p);
        if (p >= s.size() || s[p] != ':')
            return false;
        ++p;
        p = skip_ws(s, p);
        if (key == "name") {
            if (!parse_json_string(s, p, asset.name))
                return false;
        } else if (key == "browser_download_url") {
            if (!parse_json_string(s, p, asset.url))
                return false;
        } else if (!skip_json_value(s, p)) {
            return false;
        }
        p = skip_ws(s, p);
        if (p >= s.size())
            return false;
        if (s[p] == ',') {
            ++p;
            continue;
        }
        if (s[p] == '}') {
            ++p;
            return true;
        }
        return false;
    }
}

bool parse_assets_array(const std::string& s, size_t& p, std::vector<UpdateAsset>& assets)
{
    p = skip_ws(s, p);
    if (p >= s.size() || s[p] != '[')
        return false;
    ++p;
    for (;;) {
        p = skip_ws(s, p);
        if (p < s.size() && s[p] == ']') {
            ++p;
            return true;
        }
        UpdateAsset a;
        if (!parse_asset_object(s, p, a))
            return false;
        assets.push_back(std::move(a));
        p = skip_ws(s, p);
        if (p >= s.size())
            return false;
        if (s[p] == ',') {
            ++p;
            continue;
        }
        if (s[p] == ']') {
            ++p;
            return true;
        }
        return false;
    }
}

bool parse_release_json(const std::string& s, UpdateInfo& info)
{
    size_t p = skip_ws(s, 0);
    if (p >= s.size() || s[p] != '{')
        return false;
    ++p;
    for (;;) {
        p = skip_ws(s, p);
        if (p < s.size() && s[p] == '}') {
            ++p;
            break;
        }
        std::string key;
        if (!parse_json_string(s, p, key))
            return false;
        p = skip_ws(s, p);
        if (p >= s.size() || s[p] != ':')
            return false;
        ++p;
        p = skip_ws(s, p);
        if (key == "tag_name") {
            if (!parse_json_string(s, p, info.tag))
                return false;
        } else if (key == "html_url") {
            if (!parse_json_string(s, p, info.html_url))
                return false;
        } else if (key == "assets") {
            if (!parse_assets_array(s, p, info.assets))
                return false;
        } else if (!skip_json_value(s, p)) {
            return false;
        }
        p = skip_ws(s, p);
        if (p >= s.size())
            return false;
        if (s[p] == ',') {
            ++p;
            continue;
        }
        if (s[p] == '}') {
            ++p;
            break;
        }
        return false;
    }
    return !info.tag.empty();
}

std::vector<int> version_parts(const std::string& raw)
{
    std::string v = raw;
    while (!v.empty() && (v[0] == 'v' || v[0] == 'V'))
        v.erase(v.begin());
    size_t cut = v.find_first_of("-+ ");
    if (cut != std::string::npos)
        v = v.substr(0, cut);
    std::vector<int> parts;
    size_t pos = 0;
    while (pos <= v.size()) {
        size_t dot = v.find('.', pos);
        std::string n = v.substr(pos, dot == std::string::npos ? std::string::npos : dot - pos);
        try {
            parts.push_back(std::stoi(n));
        } catch (...) {
            parts.push_back(0);
        }
        if (dot == std::string::npos)
            break;
        pos = dot + 1;
    }
    return parts;
}

int compare_versions(const std::string& a, const std::string& b)
{
    auto pa = version_parts(a);
    auto pb = version_parts(b);
    size_t n = std::max(pa.size(), pb.size());
    for (size_t i = 0; i < n; ++i) {
        int va = i < pa.size() ? pa[i] : 0;
        int vb = i < pb.size() ? pb[i] : 0;
        if (va != vb)
            return va < vb ? -1 : 1;
    }
    auto pre = [](const std::string& v) {
        size_t cut = v.find('-');
        return cut != std::string::npos && cut + 1 < v.size();
    };
    bool pra = pre(a), prb = pre(b);
    if (pra != prb)
        return pra ? -1 : 1;
    return 0;
}

std::string find_program(std::initializer_list<const char*> names)
{
    for (const char* n : names) {
        if (char* p = g_find_program_in_path(n)) {
            std::string result = p;
            g_free(p);
            return result;
        }
    }
    return {};
}

bool run_capture(const std::vector<std::string>& args, std::string& out, std::string& err)
{
    std::string combined;
    int rc = run_cmd(args, &combined);
    out = combined;
    if (rc != 0) {
        std::string trimmed = trim_copy(combined);
        if (trimmed.size() > 300)
            trimmed = trimmed.substr(0, 300) + "...";
        err = trimmed.empty() ? ("command failed: " + args.front()) : trimmed;
        return false;
    }
    return true;
}

bool http_get_text(const std::string& url, std::string& out, std::string& err)
{
    std::string curl = find_program({"curl.exe", "curl"});
    if (!curl.empty()) {
        std::vector<std::string> args = {curl, "-fsSL", "--max-time", "20", "-A",
            std::string("LiveChatStudio/") + LIVE_CHAT_OVERLAY_VERSION, "-H",
            "Accept: application/vnd.github+json", url};
        return run_capture(args, out, err);
    }
    std::string wget = find_program({"wget"});
    if (!wget.empty()) {
        std::vector<std::string> args = {wget, "-qO-", "--timeout=20", "--header",
            "Accept: application/vnd.github+json", url};
        return run_capture(args, out, err);
    }
    err = "Neither curl nor wget was found. Install curl to use in-app updates.";
    return false;
}

bool http_download(const std::string& url, const fs::path& dest, std::string& err,
                   const std::function<void()>& on_downloading = {})
{
    if (on_downloading)
        on_downloading();
    std::error_code ec;
    fs::create_directories(dest.parent_path(), ec);
    fs::remove(dest, ec);
    std::string curl = find_program({"curl.exe", "curl"});
    if (!curl.empty()) {
        std::string out;
        std::vector<std::string> args = {curl, "-fL", "--retry", "2", "--max-time", "300",
            "-A", std::string("LiveChatStudio/") + LIVE_CHAT_OVERLAY_VERSION,
            "-o", dest.string(), url};
        if (!run_capture(args, out, err))
            return false;
    } else {
        std::string wget = find_program({"wget"});
        if (wget.empty()) {
            err = "Neither curl nor wget was found.";
            return false;
        }
        std::string out;
        std::vector<std::string> args = {wget, "-q", "--timeout=300", "-O", dest.string(), url};
        if (!run_capture(args, out, err))
            return false;
    }
    return fs::exists(dest, ec) && fs::file_size(dest, ec) > 0;
}

fs::path downloads_dir()
{
    std::error_code ec;
    fs::path tmp = fs::temp_directory_path(ec);
    if (ec)
        tmp = "/tmp";
    return tmp / "live-chat-studio-updates";
}

UpdateInfo check_impl()
{
    UpdateInfo info;
    info.kind = detect_update_kind();
    std::string json, err;
    if (!http_get_text(kReleasesApi, json, err)) {
        info.error = err.empty() ? "Could not check for updates" : err;
        return info;
    }
    if (!parse_release_json(json, info)) {
        info.error = "Unexpected response from GitHub Releases";
        return info;
    }
    if (info.html_url.empty())
        info.html_url = kReleasesPage;
    info.latest_version = info.tag;
    while (!info.latest_version.empty() &&
           (info.latest_version[0] == 'v' || info.latest_version[0] == 'V'))
        info.latest_version.erase(info.latest_version.begin());
    select_asset(info);
    info.update_available = compare_versions(info.tag, info.current_version) > 0;
    info.ok = true;
    return info;
}

void post_status(const std::string& text)
{
    auto* heap = new std::string(text);
    g_idle_add([](gpointer data) -> gboolean {
        auto* textp = static_cast<std::string*>(data);
        if (g_update_row)
            set_row_subtitle(GTK_WIDGET(g_update_row), *textp);
        delete textp;
        return G_SOURCE_REMOVE;
    }, heap);
}

#ifdef _WIN32
bool spawn_windows_update_helper(const UpdateInfo& info, const fs::path& zip_path,
                                 std::string& err)
{
    fs::path root = project_root();
    fs::path exe = root / "live-chat-studio.exe";
    fs::path script = downloads_dir() / "install-update.ps1";
    auto ps_quote = [](const std::string& s) {
        std::string out = "'";
        for (char c : s) {
            if (c == '\'')
                out += "''";
            else
                out.push_back(c);
        }
        out += "'";
        return out;
    };
    std::ostringstream script_body;
    script_body << "param()\r\n"
                << "$ErrorActionPreference = 'Stop'\r\n"
                << "$pidToWait = " << GetCurrentProcessId() << "\r\n"
                << "$zip = " << ps_quote(zip_path.string()) << "\r\n"
                << "$dest = " << ps_quote(root.string()) << "\r\n"
                << "$exe = " << ps_quote(exe.string()) << "\r\n"
                << "Wait-Process -Id $pidToWait -ErrorAction SilentlyContinue\r\n"
                << "Start-Sleep -Milliseconds 500\r\n"
                << "$stage = Join-Path $env:TEMP ('lcs-update-' + [guid]::NewGuid().ToString('N'))\r\n"
                << "Expand-Archive -LiteralPath $zip -DestinationPath $stage -Force\r\n"
                << "$src = Join-Path $stage 'LiveChatStudio'\r\n"
                << "if (-not (Test-Path (Join-Path $src 'live-chat-studio.exe'))) { $src = $stage }\r\n"
                << "robocopy $src $dest /E /R:2 /W:1 /NFL /NDL /NJH /NJS /NP | Out-Null\r\n"
                << "if ($LASTEXITCODE -ge 8) { exit $LASTEXITCODE }\r\n"
                << "Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue\r\n"
                << "Start-Process -FilePath $exe -WorkingDirectory $dest\r\n";
    {
        std::ofstream out(script);
        if (!out) {
            err = "Could not write update helper script";
            return false;
        }
        out << script_body.str();
    }
    std::string powershell = find_program({"powershell.exe", "pwsh.exe", "powershell", "pwsh"});
    if (powershell.empty()) {
        err = "PowerShell was not found; extract the downloaded ZIP manually.";
        return false;
    }
    std::vector<std::string> args = {powershell, "-NoProfile", "-ExecutionPolicy", "Bypass",
                                     "-WindowStyle", "Hidden", "-File", script.string()};
    gchar* argv_child[] = {const_cast<gchar*>(args[0].c_str()),
                           const_cast<gchar*>(args[1].c_str()),
                           const_cast<gchar*>(args[2].c_str()),
                           const_cast<gchar*>(args[3].c_str()),
                           const_cast<gchar*>(args[4].c_str()),
                           const_cast<gchar*>(args[5].c_str()),
                           const_cast<gchar*>(args[6].c_str()), nullptr};
    GError* gerr = nullptr;
    if (!g_spawn_async(nullptr, argv_child, nullptr,
                       static_cast<GSpawnFlags>(G_SPAWN_SEARCH_PATH |
                                                G_SPAWN_STDOUT_TO_DEV_NULL |
                                                G_SPAWN_STDERR_TO_DEV_NULL),
                       nullptr, nullptr, nullptr, &gerr)) {
        err = gerr ? gerr->message : "Could not start update helper";
        if (gerr)
            g_error_free(gerr);
        return false;
    }
    return true;
}
#endif

InstallResult install_impl(const UpdateInfo& info)
{
    InstallResult result;
    if (!info.update_available) {
        result.message = "Already up to date";
        return result;
    }
    if (!kind_has_asset(info.kind) || info.asset_url.empty()) {
        if (info.kind == UpdateKind::Nix) {
            // Build the latest flake first, then swap the profile entry.
            std::string out, err;
            char* path = g_find_program_in_path("nix");
            if (!path) {
                result.message = "Nix was not found in PATH. Run: nix profile install " +
                                 std::string(kRepoFlake);
                return result;
            }
            g_free(path);
            post_status("Building the latest Nix package from GitHub...");
            if (!run_capture({"nix", "build", kRepoFlake, "--no-link"},
                             out, err)) {
                result.message = "Nix build failed: " + err;
                return result;
            }
            std::string rm_out;
            run_cmd({"nix", "profile", "remove", "live-chat-overlay"}, &rm_out);
            post_status("Updating the Nix profile...");
            std::vector<std::string> install_args = {"nix", "profile", "add", kRepoFlake};
            if (!run_capture(install_args, out, err)) {
                result.message = "Nix profile update failed: " + err +
                                 " — run: nix profile add " + kRepoFlake;
                return result;
            }
            const char* home = g_getenv("HOME");
            fs::path profile_bin = fs::path(home ? home : "") / ".nix-profile" / "bin" /
                                   "live-chat-studio";
            result.ok = true;
            result.message = "Updated to " + info.latest_version + ". Restart Studio to use it.";
            result.restart_exe = fs::exists(profile_bin) ? profile_bin.string() : "";
            return result;
        }
        if (info.kind == UpdateKind::Flatpak) {
            result.message = "Update through your software center or run: flatpak update";
            return result;
        }
        result.message = "No automatic installer for this install type. Open the release page.";
        return result;
    }

    fs::path dest = downloads_dir() / info.asset_name;
    std::string err;
    if (!http_download(info.asset_url, dest, err,
                       [] { post_status("Downloading update..."); })) {
        result.message = "Download failed: " + err;
        return result;
    }

    if (info.kind == UpdateKind::Windows) {
#ifdef _WIN32
        if (!spawn_windows_update_helper(info, dest, err)) {
            result.message = err;
            return result;
        }
        result.ok = true;
        result.quit_after = true;
        result.message = "Update downloaded. Restarting Studio to install...";
        return result;
#else
        result.message = "Windows update can only be installed on Windows.";
        return result;
#endif
    }

    if (info.kind == UpdateKind::AppImage) {
        const char* appimage = g_getenv("APPIMAGE");
        if (!appimage || !*appimage) {
            result.message = "APPIMAGE path not found; replace the AppImage manually.";
            return result;
        }
        post_status("Installing AppImage update...");
        std::error_code ec;
        fs::path target(appimage);
        fs::path new_path = target;
        new_path += ".new";
        fs::remove(new_path, ec);
        fs::copy_file(dest, new_path, fs::copy_options::overwrite_existing, ec);
        if (ec) {
            result.message = "Could not stage AppImage update: " + ec.message();
            return result;
        }
#ifndef _WIN32
        fs::permissions(new_path,
                        fs::perms::owner_all | fs::perms::group_read | fs::perms::group_exec |
                        fs::perms::others_read | fs::perms::others_exec,
                        fs::perm_options::add, ec);
#endif
        fs::rename(new_path, target, ec);
        if (ec) {
            // Cross-device or atomic rename issue: remove old then move.
            fs::remove(target, ec);
            fs::rename(new_path, target, ec);
        }
        if (ec) {
            result.message = "Could not replace AppImage: " + ec.message();
            return result;
        }
        result.ok = true;
        result.message = "Updated AppImage to " + info.latest_version + ". Restart Studio to use it.";
        result.restart_exe = target.string();
        return result;
    }

    std::string pkexec = find_program({"pkexec"});
    if (pkexec.empty()) {
        result.message = "pkexec was not found. Download saved to " + dest.string();
        return result;
    }
    std::string apt = find_program({"apt-get"});
    std::string dnf = find_program({"dnf"});
    std::string zypper = find_program({"zypper"});
    std::string pacman = find_program({"pacman"});
    std::string dpkg = find_program({"dpkg"});
    std::vector<std::string> cmd;
    if (info.kind == UpdateKind::Deb) {
        if (!apt.empty())
            cmd = {pkexec, apt, "install", "-y", "--no-install-recommends", dest.string()};
        else if (!dpkg.empty())
            cmd = {pkexec, dpkg, "-i", dest.string()};
    } else if (info.kind == UpdateKind::Rpm) {
        if (!dnf.empty())
            cmd = {pkexec, dnf, "install", "-y", dest.string()};
        else if (!zypper.empty())
            cmd = {pkexec, zypper, "--non-interactive", "install", dest.string()};
        else if (char* rpm = g_find_program_in_path("rpm")) {
            cmd = {pkexec, rpm, "-U", dest.string()};
            g_free(rpm);
        }
    } else if (info.kind == UpdateKind::Arch) {
        if (!pacman.empty())
            cmd = {pkexec, pacman, "-U", "--noconfirm", dest.string()};
    }
    if (cmd.empty()) {
        result.message = "No matching package installer found. File saved to " + dest.string();
        return result;
    }
    post_status("Installing update (authenticate in the system dialog)...");
    std::string out, install_err;
    if (!run_capture(cmd, out, install_err)) {
        result.message = "Install failed: " + install_err;
        return result;
    }
    result.ok = true;
    result.message = "Updated to " + info.latest_version + ". Restart Studio to use it.";
    if (char* installed = g_find_program_in_path("live-chat-studio")) {
        result.restart_exe = installed;
        g_free(installed);
    } else {
        result.restart_exe = executable_path().string();
    }
    return result;
}

void open_uri(const std::string& uri)
{
    if (uri.empty())
        return;
    GtkUriLauncher* launcher = gtk_uri_launcher_new(uri.c_str());
    gtk_uri_launcher_launch(launcher, g_main_window, nullptr,
        +[](GObject* source, GAsyncResult* result, gpointer) {
            GError* err = nullptr;
            if (!gtk_uri_launcher_launch_finish(GTK_URI_LAUNCHER(source), result, &err)) {
                if (err)
                    g_error_free(err);
            }
        }, nullptr);
    g_object_unref(launcher);
}

void set_update_busy(bool busy)
{
    g_busy = busy;
    if (g_check_btn)
        gtk_widget_set_sensitive(g_check_btn, !busy);
    if (g_install_btn)
        gtk_widget_set_sensitive(g_install_btn, !busy);
}

void update_ui_after_check()
{
    if (!g_update_row)
        return;
    std::string subtitle;
    if (!g_info.ok) {
        subtitle = "Update check failed: " + g_info.error;
    } else {
        subtitle = "Installed " + g_info.current_version + " (" +
                   kind_label(g_info.kind) + ")";
    }
    set_row_subtitle(GTK_WIDGET(g_update_row), subtitle);
    if (!g_info.ok) {
        if (g_install_btn)
            gtk_widget_set_visible(g_install_btn, FALSE);
        if (g_release_btn)
            gtk_widget_set_visible(g_release_btn, TRUE);
        return;
    }
    if (g_release_btn)
        gtk_widget_set_visible(g_release_btn, TRUE);
    if (!g_info.update_available) {
        set_row_subtitle(GTK_WIDGET(g_update_row),
                         "You are on the latest version (" + g_info.tag + ")");
        if (g_install_btn)
            gtk_widget_set_visible(g_install_btn, FALSE);
        if (g_restart_btn)
            gtk_widget_set_visible(g_restart_btn, FALSE);
        return;
    }
    set_row_subtitle(GTK_WIDGET(g_update_row),
                     "New version " + g_info.tag + " is available (installed " +
                     g_info.current_version + ")");
    if (g_install_btn) {
        bool can = kind_has_asset(g_info.kind) || g_info.kind == UpdateKind::Nix;
        gtk_widget_set_visible(g_install_btn, can);
        set_content_button_label(g_install_btn,
            g_info.kind == UpdateKind::Nix ? "Update with Nix" : "Install update");
    }
}

void on_check_clicked(GtkButton*, gpointer)
{
    updates_check_async();
}

void on_install_clicked(GtkButton*, gpointer)
{
    if (g_busy || !g_info.ok || !g_info.update_available)
        return;
    set_update_busy(true);
    set_row_subtitle(GTK_WIDGET(g_update_row), "Preparing update...");
    if (g_install_btn)
        gtk_widget_set_visible(g_install_btn, FALSE);
    UpdateInfo info = g_info;
    g_thread_unref(g_thread_new("update-install", [](gpointer data) -> gpointer {
        auto* infop = static_cast<UpdateInfo*>(data);
        auto* result = new InstallResult(install_impl(*infop));
        delete infop;
        g_idle_add([](gpointer data) -> gboolean {
            auto* res = static_cast<InstallResult*>(data);
            set_update_busy(false);
            if (g_update_row)
                set_row_subtitle(GTK_WIDGET(g_update_row), res->message);
            if (res->ok) {
                if (!res->restart_exe.empty()) {
                    g_restart_exe = res->restart_exe;
                    if (g_restart_btn)
                        gtk_widget_set_visible(g_restart_btn, TRUE);
                }
                if (res->quit_after) {
                    g_timeout_add(900, [](gpointer) -> gboolean {
                        GApplication* app = g_application_get_default();
                        if (app)
                            g_application_quit(app);
                        return G_SOURCE_REMOVE;
                    }, nullptr);
                }
            }
            delete res;
            return G_SOURCE_REMOVE;
        }, result);
        return nullptr;
    }, new UpdateInfo(info)));
}

void on_restart_clicked(GtkButton*, gpointer)
{
    if (g_restart_exe.empty())
        return;
    gchar* argv_child[] = {const_cast<gchar*>(g_restart_exe.c_str()), nullptr};
    GError* err = nullptr;
    g_spawn_async(nullptr, argv_child, nullptr,
                  static_cast<GSpawnFlags>(G_SPAWN_SEARCH_PATH |
                                           G_SPAWN_STDOUT_TO_DEV_NULL |
                                           G_SPAWN_STDERR_TO_DEV_NULL),
                  nullptr, nullptr, nullptr, &err);
    if (err) {
        if (g_update_row)
            set_row_subtitle(GTK_WIDGET(g_update_row),
                             std::string("Could not restart: ") + err->message);
        g_error_free(err);
        return;
    }
    g_timeout_add(250, [](gpointer) -> gboolean {
        GApplication* app = g_application_get_default();
        if (app)
            g_application_quit(app);
        return G_SOURCE_REMOVE;
    }, nullptr);
}

GtkWidget* make_update_button(const char* label, const char* icon, const char* css,
                                 GCallback cb)
{
    GtkWidget* btn = make_content_button(label, icon, css);
    gtk_widget_set_valign(btn, GTK_ALIGN_CENTER);
    g_signal_connect(btn, "clicked", cb, nullptr);
    return btn;
}

} // namespace

AdwPreferencesGroup* build_update_group()
{
    AdwPreferencesGroup* group = ADW_PREFERENCES_GROUP(make_group("App updates"));
    adw_preferences_group_set_description(group,
        "Checks GitHub Releases on demand and installs the right package for this port "
        "(Windows ZIP, .deb, .rpm, Arch package, AppImage or Nix). Nothing is sent until you press Check.");

    g_update_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(g_update_row), "Live Chat Studio updates");
    std::string installed_subtitle = std::string("Installed ") +
        LIVE_CHAT_OVERLAY_VERSION + " (" + kind_label(detect_update_kind()) + ")";
    adw_action_row_set_subtitle(g_update_row, installed_subtitle.c_str());
    adw_action_row_set_subtitle_lines(g_update_row, 2);

    g_check_btn = make_update_button("Check", "view-refresh-symbolic", nullptr,
                                     G_CALLBACK(on_check_clicked));
    adw_action_row_add_suffix(g_update_row, g_check_btn);
    g_install_btn = make_update_button("Install update", "software-update-available-symbolic",
                                       "suggested-action", G_CALLBACK(on_install_clicked));
    gtk_widget_set_visible(g_install_btn, FALSE);
    adw_action_row_add_suffix(g_update_row, g_install_btn);
    g_restart_btn = make_update_button("Restart Studio", "view-refresh-symbolic",
                                       "suggested-action", G_CALLBACK(on_restart_clicked));
    gtk_widget_set_visible(g_restart_btn, FALSE);
    adw_action_row_add_suffix(g_update_row, g_restart_btn);
    g_release_btn = make_update_button("Release page", "web-browser-symbolic", "flat",
        G_CALLBACK(+[](GtkButton*, gpointer) {
            open_uri(g_info.html_url.empty() ? kReleasesPage : g_info.html_url);
        }));
    gtk_widget_set_visible(g_release_btn, FALSE);
    adw_action_row_add_suffix(g_update_row, g_release_btn);
    adw_preferences_group_add(group, GTK_WIDGET(g_update_row));
    return group;
}

void updates_check_async()
{
    if (g_busy)
        return;
    set_update_busy(true);
    if (g_update_row)
        set_row_subtitle(GTK_WIDGET(g_update_row), "Checking GitHub Releases...");
    g_thread_unref(g_thread_new("update-check", [](gpointer) -> gpointer {
        auto* info = new UpdateInfo(check_impl());
        g_idle_add([](gpointer data) -> gboolean {
            auto* infop = static_cast<UpdateInfo*>(data);
            g_info = *infop;
            delete infop;
            set_update_busy(false);
            update_ui_after_check();
            return G_SOURCE_REMOVE;
        }, info);
        return nullptr;
    }, nullptr));
}

int updates_cli_check()
{
    UpdateInfo info = check_impl();
    if (!info.ok) {
        std::fprintf(stderr, "Update check failed: %s\n", info.error.c_str());
        return 1;
    }
    std::printf("current=%s latest=%s port=%s update_available=%s assets=%zu\n",
                info.current_version.c_str(), info.latest_version.c_str(),
                kind_label(info.kind).c_str(), info.update_available ? "yes" : "no",
                info.assets.size());
    if (!info.asset_name.empty())
        std::printf("asset=%s\n", info.asset_name.c_str());
    return 0;
}
