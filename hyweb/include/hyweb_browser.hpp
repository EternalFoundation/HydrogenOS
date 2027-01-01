// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hyweb {

struct TabState {
    uint64_t tab_id = 0;
    std::string title;
    std::string url;
    bool is_loading = false;
    bool is_secure_https = false;
    bool can_go_back = false;
    bool can_go_forward = false;
};

struct DownloadItem {
    uint64_t id = 0;
    std::string url;
    std::string target_path;
    uint64_t bytes_received = 0;
    uint64_t bytes_total = 0;
    bool completed = false;
};

struct HistoryEntry {
    std::string url;
    std::string title;
    uint64_t visited_epoch_ms = 0;
};

struct BrowserConfig {
    std::string user_data_dir;
    std::string cache_dir;
    std::string initial_url = "https://www.google.com";
    bool enable_gpu_acceleration = true;
    bool enable_wayland_ozone = true;
};

class IBrowserHost {
public:
    virtual ~IBrowserHost() = default;
    virtual uint64_t open_tab(const std::string &url) = 0;
    virtual void close_tab(uint64_t tab_id) = 0;
    virtual void navigate(uint64_t tab_id, const std::string &url) = 0;
    virtual void go_back(uint64_t tab_id) = 0;
    virtual void go_forward(uint64_t tab_id) = 0;
    virtual void reload(uint64_t tab_id) = 0;
    virtual std::vector<TabState> list_tabs() const = 0;
    virtual std::vector<DownloadItem> list_downloads() const = 0;
    virtual std::vector<HistoryEntry> list_history() const = 0;
};

}  // namespace hyweb
