#pragma once

#include <3ds.h>
#include <string>
#include <vector>

struct LeaderboardEntry {
    char name[11]; // Max 10 characters + '\0' terminator
    int score;
    int wave;
};

enum class NetStatus {
    IDLE,
    LOADING,
    SUCCESS,
    ERROR_NO_WIFI,
    ERROR_HTTP,
    ERROR_INVALID_NAME
};

class LeaderboardManager {
public:
    LeaderboardManager();
    ~LeaderboardManager();

    void init();
    void exit();

    void fetchTop10();
    void submitScore(const char* consoleId, const char* playerName, int score, int wave);
    bool promptPlayerName(char* outName, const char* currentName);

    NetStatus getStatus() const { return status; }
    std::vector<LeaderboardEntry> getEntries();

private:
    LightLock lock;
    volatile NetStatus status;
    std::vector<LeaderboardEntry> entries;
    Thread workerThread;
    volatile bool threadRunning;

    bool isPostTask;
    std::string postPayload;

    static void threadEntry(void* arg);
    void runTask();

    static std::string computeHmacSha256(const std::string& key, const std::string& message);
    static void parseJsonEntries(const std::string& json, std::vector<LeaderboardEntry>& outEntries);
};