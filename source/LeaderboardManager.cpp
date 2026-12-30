#include "LeaderboardManager.hpp"
#include "SecretKey.hpp"

#include <curl/curl.h>
#include <malloc.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

// Buffer for network sockets (required by socInit on the 3DS to use libcurl)
constexpr u32 SOC_ALIGN = 0x1000;
constexpr u32 SOC_BUFFERSIZE = 0x100000; // 1 MB
u32* socBuffer = nullptr;
bool socInitialized = false;

size_t curlWriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t totalSize = size * nmemb;
    static_cast<std::string*>(userp)->append(static_cast<char*>(contents), totalSize);
    return totalSize;
}

// ============================================================================
// SHA-256 & HMAC-SHA256 standalone
// ============================================================================
struct Sha256Ctx {
    u32 state[8];
    u64 bitlen;
    u8 data[64];
    u32 datalen;
};

constexpr u32 K256[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

inline u32 rotr(u32 x, u32 n) { return (x >> n) | (x << (32 - n)); }

void sha256Transform(Sha256Ctx& ctx, const u8 data[]) {
    u32 m[64];
    for (int i = 0, j = 0; i < 16; ++i, j += 4)
        m[i] = (data[j] << 24) | (data[j + 1] << 16) | (data[j + 2] << 8) | (data[j + 3]);
    for (int i = 16; i < 64; ++i) {
        u32 s0 = rotr(m[i - 15], 7) ^ rotr(m[i - 15], 18) ^ (m[i - 15] >> 3);
        u32 s1 = rotr(m[i - 2], 17) ^ rotr(m[i - 2], 19) ^ (m[i - 2] >> 10);
        m[i] = m[i - 16] + s0 + m[i - 7] + s1;
    }

    u32 a = ctx.state[0], b = ctx.state[1], c = ctx.state[2], d = ctx.state[3];
    u32 e = ctx.state[4], f = ctx.state[5], g = ctx.state[6], h = ctx.state[7];

    for (int i = 0; i < 64; ++i) {
        u32 S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        u32 ch = (e & f) ^ ((~e) & g);
        u32 temp1 = h + S1 + ch + K256[i] + m[i];
        u32 S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        u32 maj = (a & b) ^ (a & c) ^ (b & c);
        u32 temp2 = S0 + maj;

        h = g; g = f; f = e; e = d + temp1;
        d = c; c = b; b = a; a = temp1 + temp2;
    }

    ctx.state[0] += a; ctx.state[1] += b; ctx.state[2] += c; ctx.state[3] += d;
    ctx.state[4] += e; ctx.state[5] += f; ctx.state[6] += g; ctx.state[7] += h;
}

void sha256Init(Sha256Ctx& ctx) {
    ctx.datalen = 0;
    ctx.bitlen = 0;
    ctx.state[0] = 0x6a09e667; ctx.state[1] = 0xbb67ae85;
    ctx.state[2] = 0x3c6ef372; ctx.state[3] = 0xa54ff53a;
    ctx.state[4] = 0x510e527f; ctx.state[5] = 0x9b05688c;
    ctx.state[6] = 0x1f83d9ab; ctx.state[7] = 0x5be0cd19;
}

void sha256Update(Sha256Ctx& ctx, const u8* data, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        ctx.data[ctx.datalen++] = data[i];
        if (ctx.datalen == 64) {
            sha256Transform(ctx, ctx.data);
            ctx.bitlen += 512;
            ctx.datalen = 0;
        }
    }
}

void sha256Final(Sha256Ctx& ctx, u8 hash[32]) {
    u32 i = ctx.datalen;
    ctx.data[i++] = 0x80;
    if (i > 56) {
        while (i < 64) ctx.data[i++] = 0x00;
        sha256Transform(ctx, ctx.data);
        i = 0;
    }
    while (i < 56) ctx.data[i++] = 0x00;

    ctx.bitlen += ctx.datalen * 8;
    for (int j = 0; j < 8; ++j)
        ctx.data[63 - j] = (ctx.bitlen >> (j * 8)) & 0xff;
    sha256Transform(ctx, ctx.data);

    for (int j = 0; j < 4; ++j) {
        for (int k = 0; k < 8; ++k)
            hash[k * 4 + j] = (ctx.state[k] >> (24 - j * 8)) & 0xff;
    }
}

} // namespace

// ============================================================================
// LeaderboardManager
// ============================================================================

LeaderboardManager::LeaderboardManager()
    : status(NetStatus::IDLE), workerThread(nullptr), threadRunning(false), isPostTask(false) {
    LightLock_Init(&lock);
}

LeaderboardManager::~LeaderboardManager() {
    exit();
}

void LeaderboardManager::init() {
    acInit();
    socBuffer = static_cast<u32*>(memalign(SOC_ALIGN, SOC_BUFFERSIZE));
    if (socBuffer && R_SUCCEEDED(socInit(socBuffer, SOC_BUFFERSIZE))) {
        socInitialized = true;
        curl_global_init(CURL_GLOBAL_DEFAULT);
    }
}

void LeaderboardManager::exit() {
    while (threadRunning) {
        svcSleepThread(10000000ULL);
    }
    if (socInitialized) {
        curl_global_cleanup();
        socExit();
        socInitialized = false;
    }
    if (socBuffer) {
        free(socBuffer);
        socBuffer = nullptr;
    }
    acExit();
}

std::string LeaderboardManager::computeHmacSha256(const std::string& key, const std::string& message) {
    u8 kPad[64] = {0};
    if (key.size() > 64) {
        Sha256Ctx ctx;
        sha256Init(ctx);
        sha256Update(ctx, reinterpret_cast<const u8*>(key.data()), key.size());
        sha256Final(ctx, kPad);
    } else {
        std::memcpy(kPad, key.data(), key.size());
    }

    u8 iKeyPad[64], oKeyPad[64];
    for (int i = 0; i < 64; ++i) {
        iKeyPad[i] = kPad[i] ^ 0x36;
        oKeyPad[i] = kPad[i] ^ 0x5c;
    }

    u8 innerHash[32];
    Sha256Ctx innerCtx;
    sha256Init(innerCtx);
    sha256Update(innerCtx, iKeyPad, 64);
    sha256Update(innerCtx, reinterpret_cast<const u8*>(message.data()), message.size());
    sha256Final(innerCtx, innerHash);

    u8 finalHash[32];
    Sha256Ctx outerCtx;
    sha256Init(outerCtx);
    sha256Update(outerCtx, oKeyPad, 64);
    sha256Update(outerCtx, innerHash, 32);
    sha256Final(outerCtx, finalHash);

    char hexStr[65];
    for (int i = 0; i < 32; ++i) {
        std::snprintf(hexStr + i * 2, 3, "%02x", finalHash[i]);
    }
    hexStr[64] = '\0';
    return std::string(hexStr);
}

void LeaderboardManager::fetchTop10() {
    if (threadRunning) return;

    isPostTask = false;
    status = NetStatus::LOADING;
    threadRunning = true;

    s32 prio = 0;
    svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
    bool isNew3DS = false;
    APT_CheckNew3DS(&isNew3DS);
    threadCreate(threadEntry, this, 32 * 1024, prio + 4, isNew3DS ? 2 : -2, true);
}

void LeaderboardManager::submitScore(const char* consoleId, const char* playerName, int score, int wave) {
    if (threadRunning || score <= 0) return;

    char cleanName[11] = {0};
    std::strncpy(cleanName, playerName, 10);

    char msgToSign[128];
    std::snprintf(msgToSign, sizeof(msgToSign), "%s:%s:%d:%d", consoleId, cleanName, score, wave);

    std::string secret = SecretConfig::HMAC_SECRET_ENC.decode();
    std::string sig = computeHmacSha256(secret, msgToSign);
    std::fill(secret.begin(), secret.end(), '\0');

    char jsonBuf[320];
    std::snprintf(jsonBuf, sizeof(jsonBuf),
        "{\"console_id\":\"%s\",\"name\":\"%s\",\"score\":%d,\"wave\":%d,\"sig\":\"%s\"}",
        consoleId, cleanName, score, wave, sig.c_str());

    postPayload = jsonBuf;
    isPostTask = true;
    status = NetStatus::LOADING;
    threadRunning = true;

    s32 prio = 0;
    svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
    bool isNew3DS = false;
    APT_CheckNew3DS(&isNew3DS);
    threadCreate(threadEntry, this, 32 * 1024, prio + 4, isNew3DS ? 2 : -2, true);
}

void LeaderboardManager::threadEntry(void* arg) {
    static_cast<LeaderboardManager*>(arg)->runTask();
}

void LeaderboardManager::runTask() {
    u32 wifiStatus = 0;
    if (R_FAILED(ACU_GetWifiStatus(&wifiStatus)) || wifiStatus == 0) {
        status = NetStatus::ERROR_NO_WIFI;
        threadRunning = false;
        return;
    }

    if (!socInitialized) {
        status = NetStatus::ERROR_HTTP;
        threadRunning = false;
        return;
    }

    CURL* curl = curl_easy_init();
    if (!curl) {
        status = NetStatus::ERROR_HTTP;
        threadRunning = false;
        return;
    }

    std::string workerUrl = SecretConfig::LEADERBOARD_URL_ENC.decode();
    std::string responseBody;
    struct curl_slist* headers = nullptr;

    // 1. If it's a POST request, it first sends the new record
    if (isPostTask) {
        curl_easy_setopt(curl, CURLOPT_URL, workerUrl.c_str());
        curl_easy_setopt(curl, CURLOPT_USERAGENT, "Centipede3DS/1.2");
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curlWriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseBody);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

        headers = curl_slist_append(headers, "Content-Type: application/json");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postPayload.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(postPayload.size()));

        CURLcode postRes = curl_easy_perform(curl);
        long postCode = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &postCode);

        if (headers) {
            curl_slist_free_all(headers);
            headers = nullptr;
        }

        if (postRes != CURLE_OK || postCode != 200) {
            curl_easy_cleanup(curl);
            std::fill(workerUrl.begin(), workerUrl.end(), '\0');
            status = (postCode == 400) ? NetStatus::ERROR_INVALID_NAME : NetStatus::ERROR_HTTP;
            threadRunning = false;
            return;
        }
        
        // Reset cURL to immediately download the updated Top 10
        curl_easy_reset(curl);
        responseBody.clear();
    }

    // 2. Always download the updated Top 10 (both after a POST request and a GET request)
    curl_easy_setopt(curl, CURLOPT_URL, workerUrl.c_str());
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "Centipede3DS/1.2");
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curlWriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseBody);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    CURLcode res = curl_easy_perform(curl);
    long httpCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);
    curl_easy_cleanup(curl);
    std::fill(workerUrl.begin(), workerUrl.end(), '\0');

    if (res != CURLE_OK || httpCode != 200) {
        status = NetStatus::ERROR_HTTP;
        threadRunning = false;
        return;
    }

    std::vector<LeaderboardEntry> parsed;
    parseJsonEntries(responseBody, parsed);
    LightLock_Lock(&lock);
    entries = std::move(parsed);
    LightLock_Unlock(&lock);

    status = NetStatus::SUCCESS;
    threadRunning = false;
}

std::vector<LeaderboardEntry> LeaderboardManager::getEntries() {
    LightLock_Lock(&lock);
    std::vector<LeaderboardEntry> copy = entries;
    LightLock_Unlock(&lock);
    return copy;
}

void LeaderboardManager::parseJsonEntries(const std::string& json, std::vector<LeaderboardEntry>& outEntries) {
    outEntries.clear();
    size_t pos = 0;

    while (outEntries.size() < 10) {
        size_t nameKey = json.find("\"name\":\"", pos);
        if (nameKey == std::string::npos) break;
        nameKey += 8;

        size_t nameEnd = json.find("\"", nameKey);
        if (nameEnd == std::string::npos) break;

        LeaderboardEntry entry{};
        size_t len = nameEnd - nameKey;
        if (len > 10) len = 10;
        std::memcpy(entry.name, json.data() + nameKey, len);
        entry.name[len] = '\0';

        size_t scoreKey = json.find("\"score\":", nameEnd);
        if (scoreKey == std::string::npos) break;
        entry.score = std::atoi(json.c_str() + scoreKey + 8);

        size_t waveKey = json.find("\"wave\":", scoreKey);
        if (waveKey == std::string::npos) break;
        entry.wave = std::atoi(json.c_str() + waveKey + 7);

        outEntries.push_back(entry);
        pos = waveKey + 7;
    }
}

bool LeaderboardManager::promptPlayerName(char* outName, const char* currentName) {
    SwkbdState swkbd;
    char inputBuf[16] = {0};

    swkbdInit(&swkbd, SWKBD_TYPE_NORMAL, 2, 10);
    swkbdSetInitialText(&swkbd, currentName);
    swkbdSetHintText(&swkbd, "Enter name (max 10 chars)");
    swkbdSetValidation(&swkbd, SWKBD_NOTEMPTY_NOTBLANK, 0, 0);

    SwkbdButton button = swkbdInputText(&swkbd, inputBuf, sizeof(inputBuf));
    if (button == SWKBD_BUTTON_CONFIRM) {
        int j = 0;
        for (int i = 0; inputBuf[i] != '\0' && j < 10; ++i) {
            unsigned char c = static_cast<unsigned char>(inputBuf[i]);
            if (c >= 32 && c <= 126 && c != '"' && c != '\\') {
                outName[j++] = static_cast<char>(c);
            }
        }
        outName[j] = '\0';
        return (j > 0);
    }
    return false;
}