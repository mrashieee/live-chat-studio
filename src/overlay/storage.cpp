// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"

std::string base64_encode(const std::string& input)
{
    static const char table[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((input.size() + 2) / 3 * 4);
    size_t i = 0;
    while (i + 2 < input.size()) {
        unsigned n = (static_cast<unsigned char>(input[i]) << 16) |
                     (static_cast<unsigned char>(input[i + 1]) << 8) |
                     static_cast<unsigned char>(input[i + 2]);
        out.push_back(table[(n >> 18) & 63]);
        out.push_back(table[(n >> 12) & 63]);
        out.push_back(table[(n >> 6) & 63]);
        out.push_back(table[n & 63]);
        i += 3;
    }
    if (i + 1 == input.size()) {
        unsigned n = static_cast<unsigned char>(input[i]) << 16;
        out.push_back(table[(n >> 18) & 63]);
        out.push_back(table[(n >> 12) & 63]);
        out.push_back('=');
        out.push_back('=');
    } else if (i + 2 == input.size()) {
        unsigned n = static_cast<unsigned char>(input[i]) << 16 |
                     (static_cast<unsigned char>(input[i + 1]) << 8);
        out.push_back(table[(n >> 18) & 63]);
        out.push_back(table[(n >> 12) & 63]);
        out.push_back(table[(n >> 6) & 63]);
        out.push_back('=');
    }
    return out;
}

std::string base64_decode(const std::string& input)
{
    static const int8_t table[256] = {
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,-1,-1,-1,63,
        52,53,54,55,56,57,58,59,60,61,-1,-1,-1,-1,-1,-1,
        -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,
        15,16,17,18,19,20,21,22,23,24,25,-1,-1,-1,-1,-1,
        -1,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,
        41,42,43,44,45,46,47,48,49,50,51,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1
    };
    std::string out;
    out.reserve(input.size() * 3 / 4 + 3);
    int val = 0;
    int bits = -8;
    for (unsigned char c : input) {
        if (c == '=')
            break;
        int8_t d = table[c];
        if (d < 0)
            continue;
        val = (val << 6) + d;
        bits += 6;
        if (bits >= 0) {
            out.push_back(static_cast<char>((val >> bits) & 0xFF));
            bits -= 8;
        }
    }
    return out;
}

static const char* const kPlatformPrefixes[3] = {"yt_", "tw_", "kk_"};

static int platform_index(const std::string& platform)
{
    if (platform == "yt") return 0;
    if (platform == "tw") return 1;
    if (platform == "kk") return 2;
    return -1;
}

static void read_counter_kv(const fs::path& path, StreamCounters& c, const std::string& prefix = "")
{
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        std::string key = trim_copy(line.substr(0, eq));
        std::string val = trim_copy(line.substr(eq + 1));
        if (!prefix.empty()) {
            if (key.rfind(prefix, 0) != 0)
                continue;
            key = key.substr(prefix.size());
        }
        try {
            if (key == "comments") c.comments = std::stoll(val);
            else if (key == "subs") c.subs = std::stoll(val);
            else if (key == "global_subs") c.global_subs = std::stoll(val);
            else if (key == "gifts") c.gifts = std::stoll(val);
            else if (key == "raids") c.raids = std::stoll(val);
            else if (key == "likes") c.likes = std::stoll(val);
            else if (key == "views") c.views = std::stoll(val);
            else if (key == "superchat_count") c.superchat_count = std::stoll(val);
            else if (key == "superchat_total") c.superchat_total = std::stod(val);
            else if (key == "superchat_currency" && !val.empty()) c.superchat_currency = val;
        } catch (...) {
        }
    }
}

static std::string counter_kv(const StreamCounters& c, const std::string& prefix = "")
{
    std::string out;
    out += prefix + "comments=" + std::to_string(c.comments) + "\n";
    out += prefix + "subs=" + std::to_string(c.subs) + "\n";
    out += prefix + "global_subs=" + std::to_string(c.global_subs) + "\n";
    out += prefix + "gifts=" + std::to_string(c.gifts) + "\n";
    out += prefix + "raids=" + std::to_string(c.raids) + "\n";
    out += prefix + "likes=" + std::to_string(c.likes) + "\n";
    out += prefix + "views=" + std::to_string(c.views) + "\n";
    out += prefix + "superchat_count=" + std::to_string(c.superchat_count) + "\n";
    out += prefix + "superchat_total=" + fmt_num_plain(c.superchat_total) + "\n";
    out += prefix + "superchat_currency=" + c.superchat_currency + "\n";
    return out;
}

static void write_state_file(const fs::path& path, const std::string& content)
{
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    fs::path tmp = path;
    tmp += ".tmp";
    {
        std::ofstream out(tmp);
        if (!out)
            return;
        out << content;
    }
    fs::rename(tmp, path, ec);
}

bool load_counters()
{
    if (counters_loaded)
        return true;
    counters_loaded = true;
    counters = StreamCounters{};
    for (int i = 0; i < 3; ++i)
        platform_counters[i] = StreamCounters{};
    read_counter_kv(counters_file(), counters);
    for (int i = 0; i < 3; ++i)
        read_counter_kv(counters_file(), platform_counters[i], kPlatformPrefixes[i]);
    load_session();
    return true;
}

void save_counters()
{
    if (!stats_mode)
        return;
    std::string out = counter_kv(counters);
    for (int i = 0; i < 3; ++i)
        out += counter_kv(platform_counters[i], kPlatformPrefixes[i]);
    write_state_file(counters_file(), out);
    counters_dirty = false;
    counters_chat_since_save = 0;
}

void load_session()
{
    if (session_loaded)
        return;
    session_loaded = true;
    session_counters = StreamCounters{};
    for (int i = 0; i < 3; ++i)
        session_platform_counters[i] = StreamCounters{};
    session_active = false;
    std::ifstream in(session_file());
    std::string line;
    bool active_read = false;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        std::string key = trim_copy(line.substr(0, eq));
        std::string val = trim_copy(line.substr(eq + 1));
        if (key == "active") {
            session_active = parse_bool_value(val, false);
            active_read = true;
        }
    }
    if (active_read) {
        read_counter_kv(session_file(), session_counters);
        for (int i = 0; i < 3; ++i)
            read_counter_kv(session_file(), session_platform_counters[i], kPlatformPrefixes[i]);
    }
}

void save_session()
{
    std::string out = "active=" + std::string(session_active ? "true" : "false") + "\n";
    out += counter_kv(session_counters);
    for (int i = 0; i < 3; ++i)
        out += counter_kv(session_platform_counters[i], kPlatformPrefixes[i]);
    write_state_file(session_file(), out);
    stats_session_dirty = false;
}

void archive_session()
{
    auto now = std::time(nullptr);
    char ts[64];
    std::strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    std::string line = std::string(ts) + "\t" +
                       std::to_string(session_counters.subs) + "\t" +
                       std::to_string(session_counters.gifts) + "\t" +
                       std::to_string(session_counters.raids) + "\t" +
                       std::to_string(session_counters.superchat_count) + "\t" +
                       fmt_num_plain(session_counters.superchat_total) + "\t" +
                       std::to_string(session_counters.comments) + "\n";
    std::error_code ec;
    fs::create_directories(state_dir(), ec);
    std::ofstream out(sessions_archive_file(), std::ios::app);
    if (out)
        out << line;
}

void start_session()
{
    load_counters();
    session_counters = StreamCounters{};
    for (int i = 0; i < 3; ++i)
        session_platform_counters[i] = StreamCounters{};
    session_active = true;
    save_session();
    std::fprintf(stderr, "[stats] stream session started\n");
    request_render();
}

void end_session()
{
    load_counters();
    bool had = session_active || session_counters.comments > 0 || session_counters.subs > 0 ||
               session_counters.gifts > 0 || session_counters.raids > 0 ||
               session_counters.superchat_count > 0;
    if (had) {
        archive_session();
        std::fprintf(stderr, "[stats] stream session archived\n");
    }
    session_active = false;
    session_counters = StreamCounters{};
    for (int i = 0; i < 3; ++i)
        session_platform_counters[i] = StreamCounters{};
    save_session();
    request_render();
}

void reset_session_counters()
{
    load_counters();
    session_counters = StreamCounters{};
    for (int i = 0; i < 3; ++i)
        session_platform_counters[i] = StreamCounters{};
    save_session();
    std::fprintf(stderr, "[stats] session counters reset\n");
    request_render();
}

void reset_all_counters()
{
    load_counters();
    counters = StreamCounters{};
    for (int i = 0; i < 3; ++i)
        platform_counters[i] = StreamCounters{};
    reset_session_counters();
    counters_dirty = true;
    save_counters();
    std::fprintf(stderr, "[stats] all counters reset\n");
    request_render();
}

void update_counter_set(StreamCounters& c, const ChatMessage& msg)
{
    if (msg.kind == "chat") {
        c.comments++;
    } else if (msg.kind == "sub") {
        if (msg.badge == "GIFT")
            c.gifts++;
        else if (msg.badge == "RAID")
            c.raids++;
        else
            c.subs++;
    } else if (msg.kind == "likes") {
        try {
            c.likes = std::max(0LL, std::stoll(trim_copy(msg.text)));
        } catch (...) {
        }
    } else if (msg.kind == "superchat") {
        std::string symbol;
        std::string digits;
        bool dot = false;
        for (char ch : msg.badge) {
            if (ch >= '0' && ch <= '9') {
                digits.push_back(ch);
            } else if (ch == ',' ) {
                continue;
            } else if (ch == '.' && !digits.empty() && !dot) {
                digits.push_back('.');
                dot = true;
            } else if (!digits.empty()) {
                break;
            } else if (!std::isspace(static_cast<unsigned char>(ch)) && ch != '-' && ch != '+') {
                symbol.push_back(ch);
            }
        }
        double amount = 0.0;
        try { amount = digits.empty() ? 0.0 : std::stod(digits); } catch (...) {}
        symbol = trim_copy(symbol);
        if (!symbol.empty() && symbol.size() <= 8)
            c.superchat_currency = symbol;
        c.superchat_count++;
        c.superchat_total += amount;
    }
}

void update_counters(const ChatMessage& msg)
{
    if (msg.kind == "system")
        return;
    load_counters();
    if (msg.kind == "subs_total") {
        try {
            long long value = std::max(0LL, std::stoll(trim_copy(msg.text)));
            counters.global_subs = value;
            platform_counters[0].global_subs = value;
            counters_dirty = true;
            save_counters();
        } catch (...) {
        }
        return;
    }
    int pidx = platform_index(msg.platform);
    if (msg.kind == "likes" || msg.kind == "views") {
        long long value = 0;
        try { value = std::max(0LL, std::stoll(trim_copy(msg.text))); } catch (...) { return; }
        if (msg.kind == "likes") {
            counters.likes = value;
            session_counters.likes = value;
            if (pidx >= 0) {
                platform_counters[pidx].likes = value;
                session_platform_counters[pidx].likes = value;
            }
        } else {
            counters.views = value;
            session_counters.views = value;
            if (pidx >= 0) {
                platform_counters[pidx].views = value;
                session_platform_counters[pidx].views = value;
            }
        }
        counters_dirty = true;
        if (session_active)
            save_session();
        save_counters();
        return;
    }
    update_counter_set(counters, msg);
    if (pidx >= 0)
        update_counter_set(platform_counters[pidx], msg);
    counters_dirty = true;
    bool save_now = false;
    if (msg.kind == "chat") {
        if (++counters_chat_since_save >= 50)
            save_now = true;
    } else {
        save_now = true;
    }
    if (session_active) {
        update_counter_set(session_counters, msg);
        if (pidx >= 0)
            update_counter_set(session_platform_counters[pidx], msg);
        save_session();
    }
    if (save_now && counters_dirty)
        save_counters();
}
