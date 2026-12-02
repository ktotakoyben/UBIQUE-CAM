#include "ubique-hud.h"
#include "ubique-theme.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "winhttp.lib")
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif
#endif

#include <QColor>
#include <QDateTime>
#include <QFont>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QScreen>
#include <QSettings>
#include <QTextLayout>
#include <QTime>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace UbiqueHud {

struct ChatMessage {
    quint64 id = 0;
    QString user;
    QString text;
    QString emotesTag;
    QColor color;
    qint64 timestampMs = 0;
};

struct DonationEvent {
    QString user;
    QString amountText;
    qint64 timestampMs = 0;
};

// ============================================================================
//  DonationAlerts Real-Time Widget WebSocket Client (WinHTTP Socket.IO EIO=3)
// ============================================================================
class DonationAlertsClient {
public:
    DonationAlertsClient() = default;
    ~DonationAlertsClient() { stop(); }

    static QString extractToken(const QString &raw)
    {
        QString s = raw.trimmed();
        if (s.isEmpty()) return QString();
        int idx = s.indexOf("token=", 0, Qt::CaseInsensitive);
        if (idx >= 0) {
            s = s.mid(idx + 6);
            int end = s.indexOf('&');
            if (end >= 0) s = s.left(end);
            int hash = s.indexOf('#');
            if (hash >= 0) s = s.left(hash);
            s = s.trimmed();
        }
        return s;
    }

    void setToken(const QString &rawTokenOrUrl)
    {
        QString clean = extractToken(rawTokenOrUrl);
        if (clean == m_token && m_running.load()) return;
        stop();
        m_token = clean;
        if (m_token.isEmpty()) return;
        m_running.store(true);
        std::string tokUtf8 = m_token.toUtf8().toStdString();
        m_thread = std::thread([this, tokUtf8]() { wsLoop(tokUtf8); });
    }

    void stop()
    {
        m_running.store(false);
#ifdef _WIN32
        {
            std::lock_guard<std::mutex> lock(m_wsMutex);
            if (m_activeWs) {
                WinHttpCloseHandle(m_activeWs);
                m_activeWs = nullptr;
            }
        }
#endif
        if (m_thread.joinable()) m_thread.join();
    }

    void pushTestDonation()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_latest.user = "ktotakoyben";
        m_latest.amountText = "500 ₽";
        m_latest.timestampMs = QDateTime::currentMSecsSinceEpoch();
    }

    bool getLatest(DonationEvent &out)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_latest.timestampMs == 0) return false;
        out = m_latest;
        return true;
    }

private:
    QString m_token;
    std::atomic<bool> m_running{false};
    std::thread m_thread;
    mutable std::mutex m_mutex;
    DonationEvent m_latest;
#ifdef _WIN32
    std::mutex m_wsMutex;
    HINTERNET m_activeWs = nullptr;
#endif

    static QString formatCurrency(const QString &cur)
    {
        QString u = cur.trimmed().toUpper();
        if (u == "RUB" || u == "RUR") return QString::fromUtf8("₽");
        if (u == "USD") return "$";
        if (u == "EUR") return QString::fromUtf8("€");
        if (u == "UAH") return QString::fromUtf8("₴");
        if (u == "KZT") return QString::fromUtf8("₸");
        if (u == "GBP") return QString::fromUtf8("£");
        if (u == "BYN") return "Br";
        return u;
    }

    void handleFrame(const std::string &msg, const std::string &tokUtf8, HINTERNET hWs)
    {
#ifdef _WIN32
        if (msg.empty()) return;
        // Socket.IO open packet ("0{...}") or connect ("40") -> authenticate with add-user
        if (msg[0] == '0' || msg == "40") {
            std::string auth = "42[\"add-user\",{\"token\":\"" + tokUtf8 + "\",\"type\":\"alert_widget\"}]";
            WinHttpWebSocketSend(hWs, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,
                                 (PVOID)auth.data(), (DWORD)auth.size());
            return;
        }
        // Socket.IO event packet ("42[...]")
        if (msg.size() > 2 && msg[0] == '4' && msg[1] == '2') {
            QJsonDocument doc = QJsonDocument::fromJson(QByteArray(msg.data() + 2, (int)msg.size() - 2));
            if (!doc.isArray()) return;
            QJsonArray arr = doc.array();
            if (arr.size() < 2 || arr[0].toString() != "donation") return;

            QJsonObject obj;
            if (arr[1].isObject()) {
                obj = arr[1].toObject();
            } else if (arr[1].isString()) {
                QJsonDocument inner = QJsonDocument::fromJson(arr[1].toString().toUtf8());
                if (inner.isObject()) obj = inner.object();
            }
            if (obj.isEmpty()) return;

            QString user = obj.value("username").toString().trimmed();
            if (user.isEmpty()) user = "Аноним";

            QString amtStr;
            if (obj.contains("amount_formatted") && obj.value("amount_formatted").isString()) {
                amtStr = obj.value("amount_formatted").toString().trimmed();
            } else if (obj.value("amount").isString()) {
                amtStr = obj.value("amount").toString().trimmed();
            } else {
                double av = obj.value("amount").toDouble(0.0);
                amtStr = (std::abs(av - std::round(av)) < 0.005)
                    ? QString::number((long long)std::llround(av))
                    : QString::number(av, 'f', 2);
            }
            QString sym = formatCurrency(obj.value("currency").toString("RUB"));

            std::lock_guard<std::mutex> lock(m_mutex);
            m_latest.user = user;
            m_latest.amountText = sym.isEmpty() ? amtStr : QString("%1 %2").arg(amtStr, sym);
            m_latest.timestampMs = QDateTime::currentMSecsSinceEpoch();
        }
#else
        (void)msg; (void)tokUtf8; (void)hWs;
#endif
    }

    void wsLoop(const std::string &tokUtf8)
    {
#ifdef _WIN32
        while (m_running.load()) {
            HINTERNET hSession = WinHttpOpen(L"UBIQUE-Studio/1.2",
                WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
            if (!hSession) {
                for (int i = 0; i < 40 && m_running.load(); i++)
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }
            WinHttpSetTimeouts(hSession, 6000, 6000, 6000, 12000);

            HINTERNET hConn = WinHttpConnect(hSession, L"socket.donationalerts.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
            HINTERNET hReq = hConn ? WinHttpOpenRequest(hConn, L"GET",
                L"/socket.io/?EIO=3&transport=websocket",
                NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : nullptr;

            HINTERNET hWs = nullptr;
            const wchar_t *extraHdrs = L"Origin: https://www.donationalerts.com\r\n";
            if (hReq &&
                WinHttpSetOption(hReq, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, NULL, 0) &&
                WinHttpSendRequest(hReq, extraHdrs, (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
                WinHttpReceiveResponse(hReq, NULL)) {
                hWs = WinHttpWebSocketCompleteUpgrade(hReq, 0);
            }
            if (hReq) WinHttpCloseHandle(hReq);

            if (hWs) {
                {
                    std::lock_guard<std::mutex> lock(m_wsMutex);
                    m_activeWs = hWs;
                }
                // Send auth immediately as well as on EIO open/connect packet
                std::string auth = "42[\"add-user\",{\"token\":\"" + tokUtf8 + "\",\"type\":\"alert_widget\"}]";
                WinHttpWebSocketSend(hWs, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,
                                     (PVOID)auth.data(), (DWORD)auth.size());

                auto lastPing = std::chrono::steady_clock::now();
                std::string acc;
                char buf[4096];

                while (m_running.load()) {
                    DWORD bytesRead = 0;
                    WINHTTP_WEB_SOCKET_BUFFER_TYPE bufType = WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE;
                    DWORD err = WinHttpWebSocketReceive(hWs, buf, sizeof(buf), &bytesRead, &bufType);
                    if (!m_running.load()) break;

                    if (err == ERROR_WINHTTP_TIMEOUT) {
                        auto now = std::chrono::steady_clock::now();
                        if (std::chrono::duration_cast<std::chrono::seconds>(now - lastPing).count() >= 20) {
                            const char *ping = "2";
                            WinHttpWebSocketSend(hWs, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE, (PVOID)ping, 1);
                            lastPing = now;
                        }
                        continue;
                    }
                    if (err != NO_ERROR || bufType == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) {
                        break;
                    }
                    auto now = std::chrono::steady_clock::now();
                    if (std::chrono::duration_cast<std::chrono::seconds>(now - lastPing).count() >= 20) {
                        const char *ping = "2";
                        WinHttpWebSocketSend(hWs, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE, (PVOID)ping, 1);
                        lastPing = now;
                    }
                    if (bytesRead > 0) {
                        acc.append(buf, bytesRead);
                        if (acc.size() > 131072) acc.clear();
                    }
                    if (bufType == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE) {
                        handleFrame(acc, tokUtf8, hWs);
                        acc.clear();
                    }
                }

                {
                    std::lock_guard<std::mutex> lock(m_wsMutex);
                    if (m_activeWs == hWs) {
                        WinHttpCloseHandle(hWs);
                        m_activeWs = nullptr;
                    }
                }
            }

            if (hConn) WinHttpCloseHandle(hConn);
            WinHttpCloseHandle(hSession);

            for (int i = 0; i < 40 && m_running.load(); i++) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
#else
        (void)tokUtf8;
#endif
    }
};

// ============================================================================
//  Lightweight Anonymous Twitch IRC (read-only) + Viewer Count Poller
// ============================================================================
class TwitchClient {
public:
    TwitchClient() = default;
    ~TwitchClient() { stop(); }

    void setChannel(const QString &rawChannel, bool enableViewers = true)
    {
        QString clean = rawChannel.trimmed().toLower();
        if (clean.startsWith('#')) clean.remove(0, 1);
        if (clean.startsWith("https://twitch.tv/")) clean.remove(0, 18);
        if (clean.startsWith("https://www.twitch.tv/")) clean.remove(0, 22);
        if (clean.startsWith("twitch.tv/")) clean.remove(0, 10);
        int slash = clean.indexOf('/');
        if (slash >= 0) clean = clean.left(slash);

        if (clean == m_channel && m_running.load()) return;

        stop();
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_channel = clean;
            m_messages.clear();
            m_roomId.clear();
            m_thirdPartyEmotes.clear();
            m_emotesVer++;
            m_viewers = -1;
            m_connected = false;
        }
        if (clean.isEmpty()) return;

        m_running.store(true);
        std::string chUtf8 = clean.toStdString();
        std::wstring chWide = clean.toStdWString();
        m_ircThread = std::thread([this, chUtf8]() { ircLoop(chUtf8); });
        if (enableViewers) {
            m_viewerThread = std::thread([this, chWide]() { viewerLoop(chWide); });
        }
    }

    void stop()
    {
        m_running.store(false);
#ifdef _WIN32
        {
            std::lock_guard<std::mutex> lock(m_wsMutex);
            if (m_activeWs) {
                WinHttpCloseHandle(m_activeWs);
                m_activeWs = nullptr;
            }
            if (m_activeSession) {
                WinHttpCloseHandle(m_activeSession);
                m_activeSession = nullptr;
            }
            if (m_emoteSession) {
                WinHttpCloseHandle(m_emoteSession);
                m_emoteSession = nullptr;
            }
        }
#endif
        if (m_ircThread.joinable()) m_ircThread.join();
        if (m_viewerThread.joinable()) m_viewerThread.join();
        if (m_emoteThread.joinable()) m_emoteThread.join();
    }

    void getSnapshot(std::vector<ChatMessage> &outMsgs, int &outViewers, bool &outConnected, quint64 *outEmotesVer = nullptr)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        outMsgs.assign(m_messages.begin(), m_messages.end());
        outViewers = m_viewers;
        outConnected = m_connected;
        if (outEmotesVer) *outEmotesVer = m_emotesVer;
    }

    QByteArray getEmotesJson()
    {
        QJsonObject mapObj;
        quint64 ver = 0;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            ver = m_emotesVer;
            for (auto it = m_thirdPartyEmotes.constBegin(); it != m_thirdPartyEmotes.constEnd(); ++it) {
                mapObj[it.key()] = it.value();
            }
        }
        QJsonObject root;
        root["ver"] = (qint64)ver;
        root["map"] = mapObj;
        return QJsonDocument(root).toJson(QJsonDocument::Compact);
    }

    QString channel() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_channel;
    }

private:
    QString m_channel;
    std::atomic<bool> m_running{false};
    std::thread m_ircThread;
    std::thread m_viewerThread;
    std::thread m_emoteThread;
    mutable std::mutex m_mutex;
    std::mutex m_wsMutex;
#ifdef _WIN32
    HINTERNET m_activeWs = nullptr;
    HINTERNET m_activeSession = nullptr;
    HINTERNET m_emoteSession = nullptr;
#endif
    std::deque<ChatMessage> m_messages;
    quint64 m_nextMsgId = 1;
    QString m_roomId;
    QHash<QString, QString> m_thirdPartyEmotes;
    quint64 m_emotesVer = 1;
    int m_viewers = -1;
    bool m_connected = false;

    void triggerEmoteLoadIfNeeded(const QString &roomId)
    {
        if (roomId.isEmpty() || !m_running.load()) return;
        bool shouldStart = false;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_roomId != roomId) {
                m_roomId = roomId;
                shouldStart = true;
            }
        }
        if (!shouldStart) return;
        if (m_emoteThread.joinable()) m_emoteThread.join();
        std::wstring ridWide = roomId.toStdWString();
        m_emoteThread = std::thread([this, ridWide]() { loadThirdPartyEmotes(ridWide); });
    }

    QByteArray fetchHttpsQuick(HINTERNET hSession, const wchar_t *host, const std::wstring &path)
    {
        QByteArray out;
#ifdef _WIN32
        if (!hSession || !m_running.load()) return out;
        HINTERNET hConn = WinHttpConnect(hSession, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
        if (!hConn) return out;
        HINTERNET hReq = WinHttpOpenRequest(hConn, L"GET", path.c_str(), nullptr,
                                            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
        if (hReq) {
            if (WinHttpSendRequest(hReq, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
                WinHttpReceiveResponse(hReq, nullptr)) {
                DWORD statusCode = 0, sz = sizeof(statusCode);
                WinHttpQueryHeaders(hReq, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                    WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &sz, WINHTTP_NO_HEADER_INDEX);
                if (statusCode == 200) {
                    DWORD avail = 0;
                    while (m_running.load() && WinHttpQueryDataAvailable(hReq, &avail) && avail > 0 && out.size() < 2097152) {
                        QByteArray chunk((int)avail, '\0');
                        DWORD read = 0;
                        if (WinHttpReadData(hReq, chunk.data(), avail, &read) && read > 0) {
                            out.append(chunk.constData(), (int)read);
                        } else break;
                    }
                }
            }
            WinHttpCloseHandle(hReq);
        }
        WinHttpCloseHandle(hConn);
#else
        (void)hSession; (void)host; (void)path;
#endif
        return out;
    }

    void loadThirdPartyEmotes(const std::wstring &roomId)
    {
#ifdef _WIN32
        if (!m_running.load()) return;
        HINTERNET hSess = WinHttpOpen(L"UBIQUE-Studio/1.3",
            WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!hSess) return;
        // Short timeouts so blocked hosts in RU never stall or delay OBS shutdown
        WinHttpSetTimeouts(hSess, 2500, 2500, 2500, 3000);
        {
            std::lock_guard<std::mutex> lock(m_wsMutex);
            m_emoteSession = hSess;
        }

        QHash<QString, QString> merged;

        auto parseBttvArray = [&](const QJsonArray &arr) {
            for (const auto &v : arr) {
                QJsonObject o = v.toObject();
                QString code = o.value("code").toString().trimmed();
                QString id = o.value("id").toString().trimmed();
                if (!code.isEmpty() && !id.isEmpty()) {
                    merged[code] = QString("https://cdn.betterttv.net/emote/%1/2x.webp").arg(id);
                }
            }
        };

        auto parse7tvArray = [&](const QJsonArray &arr) {
            for (const auto &v : arr) {
                QJsonObject o = v.toObject();
                QString name = o.value("name").toString().trimmed();
                QString id = o.value("id").toString().trimmed();
                if (!name.isEmpty() && !id.isEmpty()) {
                    merged[name] = QString("https://cdn.7tv.app/emote/%1/2x.webp").arg(id);
                }
            }
        };

        // 1. BetterTTV Global & Channel
        if (m_running.load()) {
            QByteArray raw = fetchHttpsQuick(hSess, L"api.betterttv.net", L"/3/cached/emotes/global");
            if (!raw.isEmpty()) {
                QJsonDocument doc = QJsonDocument::fromJson(raw);
                if (doc.isArray()) parseBttvArray(doc.array());
            }
        }
        if (m_running.load() && !roomId.empty()) {
            QByteArray raw = fetchHttpsQuick(hSess, L"api.betterttv.net", L"/3/cached/users/twitch/" + roomId);
            if (!raw.isEmpty()) {
                QJsonDocument doc = QJsonDocument::fromJson(raw);
                if (doc.isObject()) {
                    parseBttvArray(doc.object().value("channelEmotes").toArray());
                    parseBttvArray(doc.object().value("sharedEmotes").toArray());
                }
            }
        }

        // 2. 7TV Global & Channel (overrides BTTV on name collision)
        if (m_running.load()) {
            QByteArray raw = fetchHttpsQuick(hSess, L"7tv.io", L"/v3/emote-sets/global");
            if (!raw.isEmpty()) {
                QJsonDocument doc = QJsonDocument::fromJson(raw);
                if (doc.isObject()) parse7tvArray(doc.object().value("emotes").toArray());
            }
        }
        if (m_running.load() && !roomId.empty()) {
            QByteArray raw = fetchHttpsQuick(hSess, L"7tv.io", L"/v3/users/twitch/" + roomId);
            if (!raw.isEmpty()) {
                QJsonDocument doc = QJsonDocument::fromJson(raw);
                if (doc.isObject()) {
                    parse7tvArray(doc.object().value("emote_set").toObject().value("emotes").toArray());
                }
            }
        }

        if (!merged.isEmpty() && m_running.load()) {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_thirdPartyEmotes = std::move(merged);
            m_emotesVer++;
        }

        {
            std::lock_guard<std::mutex> lock(m_wsMutex);
            if (m_emoteSession == hSess) {
                WinHttpCloseHandle(hSess);
                m_emoteSession = nullptr;
            }
        }
#else
        (void)roomId;
#endif
    }

    void parseIrcLine(const std::string &raw)
    {
        std::string line = raw;
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line.empty()) return;

        QString displayName;
        QString emotesTag;
        QString roomId;
        QColor userColor;
        size_t idx = 0;
        if (line[0] == '@') {
            size_t sp = line.find(' ');
            if (sp == std::string::npos) return;
            std::string tags = line.substr(1, sp - 1);
            idx = sp + 1;

            size_t pos = 0;
            while (pos < tags.size()) {
                size_t semi = tags.find(';', pos);
                std::string kv = (semi == std::string::npos) ? tags.substr(pos) : tags.substr(pos, semi - pos);
                size_t eq = kv.find('=');
                if (eq != std::string::npos) {
                    std::string k = kv.substr(0, eq);
                    std::string v = kv.substr(eq + 1);
                    if (k == "display-name" && !v.empty()) {
                        displayName = QString::fromUtf8(v.c_str(), (int)v.size());
                    } else if (k == "color" && v.size() == 7 && v[0] == '#') {
                        QColor parsed(QString::fromLatin1(v.c_str(), (int)v.size()));
                        if (parsed.isValid()) userColor = parsed;
                    } else if (k == "emotes" && !v.empty()) {
                        emotesTag = QString::fromLatin1(v.c_str(), (int)v.size());
                    } else if (k == "room-id" && !v.empty()) {
                        roomId = QString::fromLatin1(v.c_str(), (int)v.size());
                    }
                }
                if (semi == std::string::npos) break;
                pos = semi + 1;
            }
        }

        if (!roomId.isEmpty()) {
            triggerEmoteLoadIfNeeded(roomId);
        }

        size_t privPos = line.find(" PRIVMSG #", idx);
        if (privPos == std::string::npos) return;

        if (displayName.isEmpty() && idx < line.size() && line[idx] == ':') {
            size_t bang = line.find('!', idx + 1);
            if (bang != std::string::npos && bang < privPos) {
                displayName = QString::fromUtf8(line.c_str() + idx + 1, (int)(bang - idx - 1));
            }
        }
        if (displayName.isEmpty()) displayName = "viewer";

        size_t msgColon = line.find(" :", privPos + 10);
        if (msgColon == std::string::npos) return;
        std::string msgUtf8 = line.substr(msgColon + 2);
        QString text = QString::fromUtf8(msgUtf8.c_str(), (int)msgUtf8.size());
        if (text.startsWith("\x01" "ACTION ") && text.endsWith('\x01')) {
            text = text.mid(8, text.size() - 9);
        }
        text = text.trimmed();
        if (text.isEmpty()) return;

        if (!userColor.isValid()) {
            static const char *kTwitchFallback[] = {
                "#FF6B6B", "#4ECDC4", "#FFD93D", "#A78BFA", "#38BDF8",
                "#FB923C", "#34D399", "#F472B6", "#60A5FA", "#C084FC"
            };
            size_t h = qHash(displayName.toLower());
            userColor = QColor(kTwitchFallback[h % (sizeof(kTwitchFallback) / sizeof(kTwitchFallback[0]))]);
        }

        ChatMessage cm;
        cm.user = displayName;
        cm.text = text;
        cm.emotesTag = emotesTag;
        cm.color = userColor;
        cm.timestampMs = QDateTime::currentMSecsSinceEpoch();

        std::lock_guard<std::mutex> lock(m_mutex);
        cm.id = m_nextMsgId++;
        m_messages.push_back(std::move(cm));
        while (m_messages.size() > 64) m_messages.pop_front();
    }

    void ircLoop(const std::string &channel)
    {
#ifdef _WIN32
        while (m_running.load()) {
            HINTERNET hSession = WinHttpOpen(L"UBIQUE-Studio/1.3",
                WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
            if (!hSession) {
                for (int i = 0; i < 30 && m_running.load(); i++)
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }
            // Short connect/send timeouts; stop() closes m_activeWs/m_activeSession to unblock Receive instantly
            WinHttpSetTimeouts(hSession, 4000, 4000, 4000, 4000);
            {
                std::lock_guard<std::mutex> lock(m_wsMutex);
                m_activeSession = hSession;
            }

            HINTERNET hConn = WinHttpConnect(hSession, L"irc-ws.chat.twitch.tv", INTERNET_DEFAULT_HTTPS_PORT, 0);
            HINTERNET hReq = hConn ? WinHttpOpenRequest(hConn, L"GET", L"/",
                NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : nullptr;

            HINTERNET hWs = nullptr;
            if (hReq &&
                WinHttpSetOption(hReq, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, NULL, 0) &&
                WinHttpSendRequest(hReq, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
                WinHttpReceiveResponse(hReq, NULL)) {
                hWs = WinHttpWebSocketCompleteUpgrade(hReq, 0);
            }
            if (hReq) WinHttpCloseHandle(hReq);

            if (hWs) {
                {
                    std::lock_guard<std::mutex> lock(m_wsMutex);
                    m_activeWs = hWs;
                }
                auto sendWs = [&](const std::string &msg) -> bool {
                    return WinHttpWebSocketSend(hWs, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,
                                                (PVOID)msg.data(), (DWORD)msg.size()) == NO_ERROR;
                };

                qint64 seed = QDateTime::currentMSecsSinceEpoch();
                int rnum = 10000 + (int)(seed % 89000);
                bool okInit =
                    sendWs("CAP REQ :twitch.tv/tags twitch.tv/commands") &&
                    sendWs("PASS SCHMOOPIIE") &&
                    sendWs("NICK justinfan" + std::to_string(rnum)) &&
                    sendWs("JOIN #" + channel);

                if (okInit) {
                    {
                        std::lock_guard<std::mutex> lock(m_mutex);
                        m_connected = true;
                    }

                    std::string frameAcc;
                    char buf[8192];
                    auto lastRx = std::chrono::steady_clock::now();
                    auto lastPingSent = lastRx;
                    bool waitingPong = false;

                    while (m_running.load()) {
                        DWORD bytesRead = 0;
                        WINHTTP_WEB_SOCKET_BUFFER_TYPE bufType = WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE;
                        DWORD err = WinHttpWebSocketReceive(hWs, buf, sizeof(buf), &bytesRead, &bufType);
                        auto now = std::chrono::steady_clock::now();

                        if (err == ERROR_WINHTTP_TIMEOUT) {
                            auto idleSec = std::chrono::duration_cast<std::chrono::seconds>(now - lastRx).count();
                            if (!waitingPong && idleSec >= 45) {
                                if (!sendWs("PING :tmi.twitch.tv")) break;
                                waitingPong = true;
                                lastPingSent = now;
                            } else if (waitingPong &&
                                       std::chrono::duration_cast<std::chrono::seconds>(now - lastPingSent).count() >= 15) {
                                // Dead connection -> reconnect immediately
                                break;
                            }
                            continue;
                        }
                        if (err != NO_ERROR || bufType == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) {
                            break;
                        }

                        lastRx = now;
                        waitingPong = false;

                        if (bytesRead > 0) {
                            frameAcc.append(buf, bytesRead);
                            if (frameAcc.size() > 131072) frameAcc.clear();
                        }

                        if (bufType == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE) {
                            bool needReconnect = false;
                            size_t start = 0;
                            while (start < frameAcc.size()) {
                                size_t nl = frameAcc.find('\n', start);
                                std::string line = (nl == std::string::npos)
                                    ? frameAcc.substr(start)
                                    : frameAcc.substr(start, nl - start);
                                start = (nl == std::string::npos) ? frameAcc.size() : (nl + 1);
                                while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
                                if (line.empty()) continue;

                                if (line.rfind("PING", 0) == 0) {
                                    std::string payload = (line.size() > 5) ? line.substr(5) : ":tmi.twitch.tv";
                                    if (!sendWs("PONG " + payload)) {
                                        needReconnect = true;
                                        break;
                                    }
                                } else if (line.find(" RECONNECT") != std::string::npos || line == "RECONNECT") {
                                    needReconnect = true;
                                    break;
                                } else {
                                    parseIrcLine(line);
                                }
                            }
                            frameAcc.clear();
                            if (needReconnect) break;
                        }
                    }
                }

                {
                    std::lock_guard<std::mutex> lock(m_wsMutex);
                    if (m_activeWs == hWs) {
                        WinHttpCloseHandle(hWs);
                        m_activeWs = nullptr;
                    }
                }
            }

            if (hConn) WinHttpCloseHandle(hConn);
            {
                std::lock_guard<std::mutex> lock(m_wsMutex);
                if (m_activeSession == hSession) {
                    WinHttpCloseHandle(hSession);
                    m_activeSession = nullptr;
                }
            }

            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_connected = false;
            }
            for (int i = 0; i < 20 && m_running.load(); i++)
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
#else
        (void)channel;
#endif
    }

    void viewerLoop(const std::wstring &channel)
    {
#ifdef _WIN32
        while (m_running.load()) {
            int fetched = -1;
            HINTERNET hSess = WinHttpOpen(L"UBIQUE-HUD/1.1", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                          WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
            if (hSess) {
                WinHttpSetTimeouts(hSess, 4000, 4000, 4000, 4000);
                HINTERNET hConn = WinHttpConnect(hSess, L"decapi.me", INTERNET_DEFAULT_HTTPS_PORT, 0);
                if (hConn) {
                    std::wstring path = L"/twitch/viewercount/" + channel;
                    HINTERNET hReq = WinHttpOpenRequest(hConn, L"GET", path.c_str(), nullptr,
                                                        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                                        WINHTTP_FLAG_SECURE);
                    if (hReq) {
                        if (WinHttpSendRequest(hReq, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                               WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
                            WinHttpReceiveResponse(hReq, nullptr)) {
                            std::string body;
                            DWORD avail = 0;
                            while (WinHttpQueryDataAvailable(hReq, &avail) && avail > 0) {
                                std::string chunk(avail, '\0');
                                DWORD read = 0;
                                if (WinHttpReadData(hReq, chunk.data(), avail, &read) && read > 0) {
                                    body.append(chunk.data(), read);
                                } else break;
                            }
                            bool ok = false;
                            int val = QString::fromStdString(body).trimmed().toInt(&ok);
                            if (ok && val >= 0) fetched = val;
                        }
                        WinHttpCloseHandle(hReq);
                    }
                    WinHttpCloseHandle(hConn);
                }
                WinHttpCloseHandle(hSess);
            }

            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_viewers = fetched;
            }

            for (int i = 0; i < 250 && m_running.load(); i++) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
#endif
    }
};

// ============================================================================
//  Pure GHOSTLINE Floating Text HUD (Topmost, Click-through, Hidden from OBS)
// ============================================================================
class UbiqueHudWindow : public QWidget {
public:
    UbiqueHudWindow() : QWidget(nullptr)
    {
        setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setAttribute(Qt::WA_ShowWithoutActivating, true);

        QSettings prefs("UbiqueStudio", "UbiqueCam");
        move(prefs.value("hudX", 28).toInt(), prefs.value("hudY", 28).toInt());

        m_timer = new QTimer(this);
        connect(m_timer, &QTimer::timeout, this, [this]() {
            if (!isVisible()) return;

            const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
            const int dtMs = (m_lastTickMs > 0) ? (int)std::clamp<qint64>(nowMs - m_lastTickMs, 1, 250) : 100;
            m_lastTickMs = nowMs;

            float norm = std::clamp((m_tel.micDb + 60.0f) / 60.0f, 0.0f, 1.0f);
            if (m_tel.micMuted) norm = 0.0f;
            float alpha = (norm > m_smoothMic) ? 0.45f : 0.16f;
            m_smoothMic += (norm - m_smoothMic) * alpha;
            if (m_smoothMic < 0.004f) m_smoothMic = 0.0f;

            // Adaptive 60 FPS during donation pop-in/fade-out, 10 FPS idle
            bool animatingDonation = false;
            if (m_hasDonationBanner) {
                qint64 age = nowMs - m_curDonation.timestampMs;
                if (age < 380 || (!m_cfg.pinLastDonation && age >= 13350 && age <= 15200)) {
                    animatingDonation = true;
                }
            }
            const int desiredInterval = animatingDonation ? 16 : 100;
            if (m_timer->interval() != desiredInterval) {
                m_timer->setInterval(desiredInterval);
            }

            m_chatAccMs += dtMs;
            if (m_chatAccMs >= 400) {
                m_chatAccMs = 0;
                refreshChatAndSize();
            }

            m_topmostAccMs += dtMs;
            if (m_topmostAccMs >= 3200) {
                m_topmostAccMs = 0;
                enforceWin32Flags();
            }

            update();
        });
        // Started only when HUD is visible (0% CPU when hidden)
    }

    ~UbiqueHudWindow() override
    {
        m_da.stop();
        m_twitch.stop();
    }

    void applyConfig(const HudConfig &cfg)
    {
        m_cfg = cfg;
        m_cfg.colorScheme = std::clamp(m_cfg.colorScheme, 0, UbiqueTheme::SCHEME_COUNT - 1);
        m_pal = UbiqueTheme::getPalette(m_cfg.colorScheme, effectiveDark());
        m_twitch.setChannel((cfg.visible && cfg.showChat) ? cfg.twitchChannel : QString());
        m_da.setToken((cfg.visible && cfg.showDonations) ? cfg.daToken : QString());
        setWindowOpacity(std::clamp(cfg.opacityPct, 15, 100) / 100.0);

        if (cfg.visible) {
            refreshChatAndSize();
            if (!m_timer->isActive()) m_timer->start(100);
            if (!isVisible()) show();
            enforceWin32Flags();
        } else {
            if (m_timer->isActive()) m_timer->stop();
            if (isVisible()) hide();
        }
        update();
    }

    void triggerTestDonation()
    {
        m_da.pushTestDonation();
        refreshChatAndSize();
        update();
    }

    void updateTelemetry(const HudTelemetry &t)
    {
        m_tel = t;
    }

    QString activeChannel() const { return m_twitch.channel(); }

    static QByteArray buildChatJson(TwitchClient &client)
    {
        std::vector<ChatMessage> msgs;
        int viewers = -1;
        bool conn = false;
        quint64 emotesVer = 0;
        client.getSnapshot(msgs, viewers, conn, &emotesVer);

        static const char *kUserCols[6] = {"#38BDF8", "#A78BFA", "#34D399", "#F472B6", "#FBBF24", "#FB7185"};
        QJsonArray arr;
        for (const auto &m : msgs) {
            QJsonObject o;
            o["id"] = (qint64)m.id;
            o["u"] = m.user;
            o["c"] = QString::fromLatin1(kUserCols[qHash(m.user) % 6]);
            o["t"] = m.text;
            if (!m.emotesTag.isEmpty()) o["e"] = m.emotesTag;
            o["ts"] = m.timestampMs;
            arr.append(o);
        }
        QJsonObject root;
        root["channel"] = client.channel();
        root["connected"] = conn;
        root["viewers"] = viewers;
        root["emotesVer"] = (qint64)emotesVer;
        root["messages"] = arr;
        return QJsonDocument(root).toJson(QJsonDocument::Compact);
    }

    QByteArray getRecentChatJson()
    {
        return buildChatJson(m_twitch);
    }

    void snapToCorner(int corner)
    {
        QScreen *scr = QGuiApplication::primaryScreen();
        if (!scr) return;
        QRect g = scr->availableGeometry();
        refreshChatAndSize();
        int margin = 24;
        int x = g.left() + margin;
        int y = g.top() + margin;
        if (corner == 1) { x = g.right() - width() - margin; y = g.top() + margin; }
        else if (corner == 2) { x = g.left() + margin; y = g.bottom() - height() - margin; }
        else if (corner == 3) { x = g.right() - width() - margin; y = g.bottom() - height() - margin; }
        move(x, y);
        savePos();
    }

protected:
    void showEvent(QShowEvent *e) override
    {
        QWidget::showEvent(e);
        enforceWin32Flags();
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        if (!m_cfg.clickThrough && e->button() == Qt::LeftButton) {
            m_dragging = true;
            m_dragOffset = e->globalPosition().toPoint() - frameGeometry().topLeft();
            e->accept();
        }
    }

    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (m_dragging && !m_cfg.clickThrough) {
            move(e->globalPosition().toPoint() - m_dragOffset);
            e->accept();
        }
    }

    void mouseReleaseEvent(QMouseEvent *e) override
    {
        if (m_dragging) {
            m_dragging = false;
            savePos();
            e->accept();
        }
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        qreal y = 2.0;

        if (!m_cfg.clickThrough) {
            drawDragBanner(p, QRectF(2.0, y, width() - 4.0, 24.0));
            y += 30.0;
        }

        if (m_cfg.showStatusBar) {
            drawOptionalStatusBar(p, QRectF(2.0, y, width() - 4.0, 28.0));
            y += 36.0;
        }

        if (m_hasDonationBanner) {
            const qint64 age = QDateTime::currentMSecsSinceEpoch() - m_curDonation.timestampMs;
            qreal dAlpha = 1.0;
            qreal slideY = 0.0;
            if (age < 320) {
                qreal t = std::clamp((qreal)age / 320.0, 0.0, 1.0);
                qreal ease = 1.0 - std::pow(1.0 - t, 3.0);
                dAlpha = ease;
                slideY = (1.0 - ease) * -10.0;
            } else if (!m_cfg.pinLastDonation && age >= 13500) {
                qreal t = std::clamp((qreal)(age - 13500) / 1500.0, 0.0, 1.0);
                qreal smooth = t * t * (3.0 - 2.0 * t);
                dAlpha = 1.0 - smooth;
                slideY = -smooth * 6.0;
            }
            if (dAlpha > 0.005) {
                drawDonationBanner(p, QRectF(2.0, y + slideY, width() - 4.0, 34.0), dAlpha);
            }
            y += 42.0;
        }

        paintGhostline(p, y);
    }

private:
    struct RenderedMsg {
        QString elidedUser;
        QColor userColor;
        qreal alpha = 1.0;
        qreal userColW = 0.0;
        qreal textW = 0.0;
        qreal textH = 0.0;
        std::shared_ptr<QTextLayout> bodyLayout;
    };

    static constexpr int kHudWidth = 442;

    HudConfig m_cfg;
    UbiqueTheme::Palette m_pal = UbiqueTheme::getPalette(0, true);
    HudTelemetry m_tel;
    TwitchClient m_twitch;
    DonationAlertsClient m_da;
    QTimer *m_timer = nullptr;

    std::vector<RenderedMsg> m_msgs;
    DonationEvent m_curDonation;
    bool m_hasDonationBanner = false;
    qreal m_donationAlpha = 0.0;
    int m_viewers = -1;
    bool m_ircConnected = false;

    float m_smoothMic = 0.0f;
    qint64 m_lastTickMs = 0;
    int m_chatAccMs = 0;
    int m_topmostAccMs = 0;
    bool m_dragging = false;
    QPoint m_dragOffset;

    bool effectiveDark() const { return m_cfg.alwaysDark || m_cfg.darkTheme; }

    bool hasChatChannel() const
    {
        return m_cfg.showChat && !m_cfg.twitchChannel.trimmed().isEmpty();
    }

    QFont uiFont(qreal px, QFont::Weight weight = QFont::Normal) const
    {
        QFont f("Inter");
        f.setPixelSize((int)std::round(px));
        f.setWeight(weight);
        return f;
    }

    QFont monoFont(qreal px, QFont::Weight weight = QFont::Bold) const
    {
        QFont f("Cascadia Mono");
        f.setPixelSize((int)std::round(px));
        f.setWeight(weight);
        return f;
    }

    static QString formatTimer(int secs)
    {
        int h = secs / 3600;
        int m = (secs % 3600) / 60;
        int s = secs % 60;
        if (h > 0)
            return QString("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
        return QString("%1:%2").arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
    }

    static std::shared_ptr<QTextLayout> buildBodyLayout(
        const QString &text, const QColor &bodyColor, const QFont &font,
        qreal maxW, qreal &outW, qreal &outH)
    {
        auto layout = std::make_shared<QTextLayout>();
        layout->setText(text);
        layout->setFont(font);

        QTextOption opt;
        opt.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        layout->setTextOption(opt);

        QList<QTextLayout::FormatRange> fmts;
        QTextLayout::FormatRange bf;
        bf.start = 0;
        bf.length = (int)text.length();
        bf.format.setForeground(bodyColor);
        bf.format.setFontWeight(QFont::Normal);
        fmts.append(bf);
        layout->setFormats(fmts);

        layout->beginLayout();
        qreal y = 0.0;
        qreal w = 0.0;
        int lines = 0;
        while (lines < 3) {
            QTextLine ln = layout->createLine();
            if (!ln.isValid()) break;
            ln.setLineWidth(std::max(60.0, maxW));
            ln.setPosition(QPointF(0.0, y));
            y += ln.height() + 2.5;
            if (ln.naturalTextWidth() > w) w = ln.naturalTextWidth();
            lines++;
        }
        layout->endLayout();

        outW = std::min(w, maxW);
        outH = std::max(y - 2.5, (qreal)font.pixelSize() + 4.0);
        return layout;
    }

    void refreshChatAndSize()
    {
        std::vector<ChatMessage> raw;
        m_twitch.getSnapshot(raw, m_viewers, m_ircConnected);

        const bool dark = effectiveDark();
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const qint64 fadeStartMs = 15000;
        const qint64 fadeEndMs = 18500;

        int fs = std::clamp(m_cfg.chatFontSize, 11, 18);
        QFont bodyFont = uiFont(fs, QFont::Normal);
        QFont userFont = uiFont(fs, QFont::DemiBold);
        QFontMetricsF fmUser(userFont);

        QColor bodyCol = dark ? QColor(255, 255, 255, 245) : QColor(15, 23, 42, 244);

        m_msgs.clear();
        if (hasChatChannel()) {
            size_t startIdx = raw.size() > 6 ? (raw.size() - 6) : 0;
            for (size_t idx = startIdx; idx < raw.size(); idx++) {
                const auto &m = raw[idx];
                qint64 age = now - m.timestampMs;
                qreal alpha = 1.0;
                if (m_cfg.autoFadeChat) {
                    if (age >= fadeEndMs) continue;
                    if (age > fadeStartMs) {
                        alpha = 1.0 - (qreal)(age - fadeStartMs) / (qreal)(fadeEndMs - fadeStartMs);
                    }
                }

                RenderedMsg rm;
                rm.alpha = std::clamp(alpha, 0.0, 1.0);
                rm.elidedUser = fmUser.elidedText(m.user + ":", Qt::ElideRight, 136.0);
                QColor uc = m.color.isValid() ? m.color : QColor("#38BDF8");
                // Ensure high contrast on dark games (lift too-dark Twitch blues/purples) or light pills
                int h = 0, s = 0, l = 0;
                uc.getHsl(&h, &s, &l);
                if (dark && l < 155) {
                    uc = QColor::fromHsl(h, std::max(s, 155), 168);
                } else if (!dark && l > 125) {
                    uc = QColor::fromHsl(h, std::max(s, 165), 102);
                }
                rm.userColor = uc;
                rm.userColW = fmUser.horizontalAdvance(rm.elidedUser);
                qreal maxTextW = (qreal)kHudWidth - (10.0 + rm.userColW + 8.0 + 10.0);
                rm.bodyLayout = buildBodyLayout(m.text, bodyCol, bodyFont, maxTextW, rm.textW, rm.textH);
                m_msgs.push_back(std::move(rm));
            }

            // Gradual fade-out ladder (newest 1.00 -> oldest 0.36)
            const size_t n = m_msgs.size();
            if (n >= 2) {
                static const qreal kFadeLadder[6] = {1.00, 0.96, 0.90, 0.77, 0.58, 0.36};
                for (size_t i = 0; i < n; i++) {
                    size_t fromBottom = (n - 1) - i;
                    m_msgs[i].alpha *= kFadeLadder[std::min(fromBottom, (size_t)5)];
                }
            }
        }

        // Check DonationAlerts banner visibility & fade
        m_hasDonationBanner = false;
        m_donationAlpha = 0.0;
        if (m_cfg.showDonations && m_da.getLatest(m_curDonation)) {
            qint64 age = now - m_curDonation.timestampMs;
            if (m_cfg.pinLastDonation) {
                m_hasDonationBanner = true;
                m_donationAlpha = 1.0;
            } else if (age < 15000) {
                m_hasDonationBanner = true;
                m_donationAlpha = (age > 13500)
                    ? std::clamp(1.0 - (qreal)(age - 13500) / 1500.0, 0.0, 1.0)
                    : 1.0;
            }
        }

        qreal y = 2.0;
        if (!m_cfg.clickThrough) y += 30.0;
        if (m_cfg.showStatusBar) y += 36.0;
        if (m_hasDonationBanner) y += 42.0;

        if (hasChatChannel() && !m_msgs.empty()) {
            for (size_t i = 0; i < m_msgs.size(); i++) {
                y += m_msgs[i].textH + (i + 1 < m_msgs.size() ? 12.0 : 0.0);
            }
            y += 6.0;
        } else if (!m_cfg.clickThrough) {
            y += 26.0;
        }

        int finalH = std::max(12, (int)std::ceil(y) + 2);
        if (width() != kHudWidth || height() != finalH) {
            setFixedSize(kHudWidth, finalH);
        }
    }

    void drawDragBanner(QPainter &p, const QRectF &r)
    {
        QPainterPath path;
        path.addRoundedRect(r, 12.0, 12.0);
        QColor bg = m_pal.accent;
        bg.setAlpha(232);
        p.fillPath(path, bg);
        p.setPen(QColor("#FFFFFF"));
        p.setFont(uiFont(11.0, QFont::DemiBold));
        p.drawText(r, Qt::AlignCenter, "✥ Перетащи чат в нужное место  •  Закрепи для клика сквозь");
    }

    void drawEyeIcon(QPainter &p, QPointF center, qreal sz, const QColor &col)
    {
        p.save();
        p.setPen(QPen(col, 1.25));
        p.setBrush(Qt::NoBrush);
        QPainterPath eye;
        eye.moveTo(center.x() - sz, center.y());
        eye.quadTo(center.x(), center.y() - sz * 0.72, center.x() + sz, center.y());
        eye.quadTo(center.x(), center.y() + sz * 0.72, center.x() - sz, center.y());
        p.drawPath(eye);
        p.setPen(Qt::NoPen);
        p.setBrush(col);
        p.drawEllipse(center, sz * 0.28, sz * 0.28);
        p.restore();
    }

    void drawDonationBanner(QPainter &p, const QRectF &bar, qreal alpha)
    {
        const bool dark = effectiveDark();
        p.save();
        p.setOpacity(alpha);

        QPainterPath pp;
        pp.addRoundedRect(bar, 11.0, 11.0);
        if (dark) {
            p.fillPath(pp, QColor(18, 20, 28, 214));
            p.setPen(QPen(QColor(251, 191, 36, 145), 1.2));
        } else {
            p.fillPath(pp, QColor(255, 255, 255, 236));
            p.setPen(QPen(QColor(217, 119, 6, 120), 1.2));
        }
        p.drawPath(pp);

        // Warm gold coin dot on the left
        QPointF dotC(bar.left() + 16.0, bar.center().y());
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(251, 191, 36, 55));
        p.drawEllipse(dotC, 7.5, 7.5);
        p.setBrush(QColor("#FBBF24"));
        p.drawEllipse(dotC, 4.2, 4.2);

        // Amount pill on the right (monospace tabular)
        QFont amtFont = monoFont(13.0, QFont::ExtraBold);
        QFontMetricsF fmAmt(amtFont);
        qreal amtW = fmAmt.horizontalAdvance(m_curDonation.amountText) + 18.0;
        QRectF amtRect(bar.right() - amtW - 8.0, bar.top() + 5.0, amtW, bar.height() - 10.0);
        p.setBrush(dark ? QColor(251, 191, 36, 36) : QColor(245, 158, 11, 32));
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(amtRect, 7.5, 7.5);
        p.setFont(amtFont);
        p.setPen(dark ? QColor("#FDE68A") : QColor("#B45309"));
        p.drawText(amtRect, Qt::AlignCenter, m_curDonation.amountText);

        // Donor username on the left
        QFont uFont = uiFont(13.0, QFont::Bold);
        QFontMetricsF fmU(uFont);
        qreal maxUW = std::max(40.0, amtRect.left() - (bar.left() + 30.0) - 8.0);
        QString elidedU = fmU.elidedText(m_curDonation.user, Qt::ElideRight, maxUW);
        p.setFont(uFont);
        p.setPen(dark ? QColor("#FFFFFF") : QColor("#0F172A"));
        p.drawText(QRectF(bar.left() + 30.0, bar.top(), maxUW, bar.height()),
                   Qt::AlignVCenter | Qt::AlignLeft, elidedU);

        p.restore();
    }

    void drawOptionalStatusBar(QPainter &p, const QRectF &bar)
    {
        const bool dark = effectiveDark();
        QPainterPath pp;
        pp.addRoundedRect(bar, 14.0, 14.0);
        p.fillPath(pp, dark ? QColor(14, 15, 18, 172) : QColor(255, 255, 255, 224));
        p.setPen(QPen(dark ? QColor(255, 255, 255, 30) : QColor(15, 23, 42, 30), 1.0));
        p.drawPath(pp);

        const qreal cy = bar.center().y() - 0.5;
        qreal lx = bar.left() + 12.0;

        QColor dotCol = m_tel.isStreaming ? QColor("#EF4444")
                      : (m_tel.isRecording ? m_pal.accent
                      : (m_tel.isTalking ? m_pal.signal : QColor("#64748B")));
        p.setPen(Qt::NoPen);
        p.setBrush(dotCol);
        p.drawEllipse(QPointF(lx, cy), 3.0, 3.0);
        lx += 8.0;

        QString liveTxt = m_tel.isStreaming ? ("LIVE " + formatTimer(m_tel.streamSeconds))
                        : (m_tel.isRecording ? ("REC " + formatTimer(m_tel.streamSeconds)) : "OFFLINE");
        QFont fLive = monoFont(10.5, QFont::Bold);
        p.setFont(fLive);
        p.setPen(m_tel.isStreaming ? QColor("#F87171") : (dark ? QColor(255, 255, 255, 180) : m_pal.hudMuted));
        qreal lw = QFontMetricsF(fLive).horizontalAdvance(liveTxt);
        p.drawText(QRectF(lx, bar.top(), lw + 4.0, bar.height()), Qt::AlignVCenter | Qt::AlignLeft, liveTxt);
        lx += lw + 10.0;

        if (m_viewers >= 0) {
            drawEyeIcon(p, QPointF(lx + 4.5, cy), 4.2, m_pal.accent);
            lx += 12.0;
            p.setFont(monoFont(10.5, QFont::Bold));
            p.setPen(dark ? QColor(255, 255, 255, 225) : m_pal.hudText);
            p.drawText(QRectF(lx, bar.top(), 48.0, bar.height()), Qt::AlignVCenter | Qt::AlignLeft, QString::number(m_viewers));
        }

        qreal rx = bar.right() - 12.0;
        QString rightInfo = QString("%1 FPS · %2")
            .arg((int)std::round(m_tel.fps))
            .arg(QTime::currentTime().toString("HH:mm"));
        if (m_tel.micMuted) rightInfo = "⚠ МЬЮТ · " + rightInfo;
        else if (m_tel.privacyBlur) rightInfo = "БЛЮР · " + rightInfo;

        QFont fR = monoFont(10.0, QFont::Medium);
        p.setFont(fR);
        p.setPen(m_tel.micMuted ? QColor("#EF4444") : (dark ? QColor(255, 255, 255, 160) : m_pal.hudMuted));
        p.drawText(QRectF(bar.left(), bar.top(), rx - bar.left(), bar.height()),
                   Qt::AlignVCenter | Qt::AlignRight, rightInfo);

        if (m_smoothMic > 0.01f && !m_tel.micMuted) {
            qreal mw = (bar.width() - 24.0) * (qreal)m_smoothMic;
            p.fillRect(QRectF(bar.left() + 12.0, bar.bottom() - 2.2, mw, 1.8), m_pal.accent);
        }
    }

    void paintGhostline(QPainter &p, qreal y)
    {
        const bool dark = effectiveDark();
        int fs = std::clamp(m_cfg.chatFontSize, 11, 18);
        QFont userFont = uiFont(fs, QFont::DemiBold);

        if (!hasChatChannel() || m_msgs.empty()) {
            if (!m_cfg.clickThrough) {
                p.setFont(uiFont(13.0, QFont::Normal));
                p.setPen(dark ? QColor(255, 255, 255, 165) : QColor(15, 23, 42, 165));
                p.drawText(QRectF(10.0, y, width() - 20.0, 22.0), Qt::AlignLeft | Qt::AlignVCenter,
                           hasChatChannel() ? QString("Ожидание сообщений #%1...").arg(m_twitch.channel())
                                            : "Введи ник Twitch в настройках HUD");
            }
            return;
        }

        qreal cy = y;
        for (const auto &rm : m_msgs) {
            p.save();
            p.setOpacity(rm.alpha);

            qreal ux = 10.0;
            qreal tx = ux + rm.userColW + 8.0;

            if (!dark) {
                qreal pillW = std::min((tx + rm.textW) - ux + 14.0, (qreal)width() - 8.0);
                QPainterPath fp;
                fp.addRoundedRect(QRectF(4.0, cy - 2.0, pillW, rm.textH + 4.0), 7.0, 7.0);
                p.fillPath(fp, QColor(255, 255, 255, 195));
            }

            p.setFont(userFont);
            if (dark) {
                p.setPen(QColor(0, 0, 0, 238));
                p.drawText(QRectF(ux, cy + 1.0, rm.userColW + 4.0, fs + 8.0), Qt::AlignLeft | Qt::AlignTop, rm.elidedUser);
                p.setPen(QColor(0, 0, 0, 165));
                p.drawText(QRectF(ux + 0.8, cy + 2.2, rm.userColW + 4.0, fs + 8.0), Qt::AlignLeft | Qt::AlignTop, rm.elidedUser);
                p.setPen(rm.userColor.isValid() ? rm.userColor : QColor("#38BDF8"));
            } else {
                p.setPen(rm.userColor.isValid() ? rm.userColor : QColor("#0E7490"));
            }
            p.drawText(QRectF(ux, cy, rm.userColW + 4.0, fs + 8.0), Qt::AlignLeft | Qt::AlignTop, rm.elidedUser);

            QPointF msgPos(tx, cy);
            if (dark) {
                QList<QTextLayout::FormatRange> sh1, sh2;
                int msgLen = (int)rm.bodyLayout->text().length();
                QTextLayout::FormatRange f1{0, msgLen, {}};
                f1.format.setForeground(QColor(0, 0, 0, 238));
                sh1.append(f1);
                QTextLayout::FormatRange f2{0, msgLen, {}};
                f2.format.setForeground(QColor(0, 0, 0, 165));
                sh2.append(f2);
                rm.bodyLayout->draw(&p, msgPos + QPointF(0.0, 1.0), sh1);
                rm.bodyLayout->draw(&p, msgPos + QPointF(0.8, 2.2), sh2);
            }
            rm.bodyLayout->draw(&p, msgPos);

            p.restore();
            cy += rm.textH + 12.0;
        }
    }

    void savePos()
    {
        QSettings prefs("UbiqueStudio", "UbiqueCam");
        prefs.setValue("hudX", x());
        prefs.setValue("hudY", y());
    }

    void enforceWin32Flags()
    {
#ifdef _WIN32
        HWND hwnd = reinterpret_cast<HWND>(winId());
        if (!hwnd) return;

        SetWindowDisplayAffinity(hwnd, m_cfg.hideFromCapture ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE);

        LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        ex |= (WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE);
        if (m_cfg.clickThrough) ex |= WS_EX_TRANSPARENT;
        else ex &= ~WS_EX_TRANSPARENT;
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);

        SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
#endif
    }
};

// ============================================================================
//  Singleton State + Public API
// ============================================================================
static QPointer<UbiqueHudWindow> g_hudWin;
static HudConfig g_hudCfg;
static bool g_hudInited = false;
static TwitchClient g_sceneTwitch;
static QString g_sceneChannel;
static TwitchClient g_smsTwitch;
static QString g_smsChannel;

static void loadSavedConfig()
{
    QSettings prefs("UbiqueStudio", "UbiqueCam");
    g_hudCfg.visible = prefs.value("hudVisible", false).toBool();
    g_hudCfg.hideFromCapture = prefs.value("hudHideFromCapture", true).toBool();
    g_hudCfg.clickThrough = prefs.value("hudClickThrough", true).toBool();
    g_hudCfg.showChat = prefs.value("hudShowChat", true).toBool();
    g_hudCfg.autoFadeChat = prefs.value("hudAutoFadeChat", true).toBool();
    g_hudCfg.showStatusBar = prefs.value("hudShowStatusBar", false).toBool();
    g_hudCfg.darkTheme = prefs.value("darkTheme", true).toBool();
    g_hudCfg.alwaysDark = prefs.value("hudAlwaysDark", true).toBool();
    g_hudCfg.colorScheme = std::clamp(prefs.value("colorScheme", 0).toInt(), 0, UbiqueTheme::SCHEME_COUNT - 1);
    g_hudCfg.opacityPct = std::clamp(prefs.value("hudOpacity", 92).toInt(), 15, 100);
    g_hudCfg.chatFontSize = std::clamp(prefs.value("hudChatFont", 15).toInt(), 11, 18);
    g_hudCfg.twitchChannel = prefs.value("hudTwitchChannel", "").toString();
    g_hudCfg.daToken = prefs.value("hudDaToken", "").toString();
    g_hudCfg.showDonations = prefs.value("hudShowDonations", true).toBool();
    g_hudCfg.pinLastDonation = prefs.value("hudPinLastDonation", false).toBool();
}

static void saveConfig()
{
    QSettings prefs("UbiqueStudio", "UbiqueCam");
    prefs.setValue("hudVisible", g_hudCfg.visible);
    prefs.setValue("hudHideFromCapture", g_hudCfg.hideFromCapture);
    prefs.setValue("hudClickThrough", g_hudCfg.clickThrough);
    prefs.setValue("hudShowChat", g_hudCfg.showChat);
    prefs.setValue("hudAutoFadeChat", g_hudCfg.autoFadeChat);
    prefs.setValue("hudShowStatusBar", g_hudCfg.showStatusBar);
    prefs.setValue("hudAlwaysDark", g_hudCfg.alwaysDark);
    prefs.setValue("hudOpacity", g_hudCfg.opacityPct);
    prefs.setValue("hudChatFont", g_hudCfg.chatFontSize);
    prefs.setValue("hudTwitchChannel", g_hudCfg.twitchChannel);
    prefs.setValue("hudDaToken", g_hudCfg.daToken);
    prefs.setValue("hudShowDonations", g_hudCfg.showDonations);
    prefs.setValue("hudPinLastDonation", g_hudCfg.pinLastDonation);
}

static std::mutex g_hudWinMutex;
static std::mutex g_sceneChatMutex;
void setSceneChatChannel(const QString &channel);

void init()
{
    if (g_hudInited) return;
    g_hudInited = true;
    loadSavedConfig();
    {
        std::lock_guard<std::mutex> lk(g_hudWinMutex);
        g_hudWin = new UbiqueHudWindow();
        g_hudWin->applyConfig(g_hudCfg);
    }
    // Auto-connect Scene Chat (Общение / Экран) immediately on OBS startup from saved settings
    QSettings s("UbiqueStudio", "UbiqueCam");
    QString scCh = s.value("SceneStudio/twitchChannel").toString().trimmed();
    if (scCh.isEmpty()) scCh = s.value("Toybox/twitchChannel").toString().trimmed();
    if (scCh.isEmpty()) scCh = g_hudCfg.twitchChannel.trimmed();
    if (!scCh.isEmpty()) setSceneChatChannel(scCh);
}

void shutdown()
{
    g_sceneTwitch.stop();
    g_sceneChannel.clear();
    g_smsTwitch.stop();
    g_smsChannel.clear();
    UbiqueHudWindow *w = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_hudWinMutex);
        w = g_hudWin;
        g_hudWin = nullptr;
    }
    if (w) {
        w->hide();
        delete w;
    }
    g_hudInited = false;
}

HudConfig getConfig()
{
    if (!g_hudInited) loadSavedConfig();
    return g_hudCfg;
}

void applyConfig(const HudConfig &cfg)
{
    g_hudCfg = cfg;
    saveConfig();
    if (!g_hudWin) init();
    if (g_hudWin) g_hudWin->applyConfig(g_hudCfg);
}

void toggleVisible()
{
    HudConfig c = getConfig();
    c.visible = !c.visible;
    applyConfig(c);
}

void toggleClickThrough()
{
    HudConfig c = getConfig();
    c.clickThrough = !c.clickThrough;
    applyConfig(c);
}

bool isVisible()
{
    return g_hudCfg.visible;
}

bool isClickThrough()
{
    return g_hudCfg.clickThrough;
}

void snapToCorner(int corner)
{
    if (!g_hudWin) init();
    if (g_hudWin) g_hudWin->snapToCorner(corner);
}

void pushTelemetry(const HudTelemetry &t)
{
    if (g_hudWin) g_hudWin->updateTelemetry(t);
}

void triggerTestDonation()
{
    if (!g_hudWin) init();
    if (g_hudWin) g_hudWin->triggerTestDonation();
}

void setSceneChatChannel(const QString &channel)
{
    QString clean = channel.trimmed().toLower();
    if (clean.startsWith('#')) clean = clean.mid(1);
    if (clean.startsWith('@')) clean = clean.mid(1);
    std::lock_guard<std::mutex> lock(g_sceneChatMutex);
    g_sceneChannel = clean;
    // Always keep dedicated scene Twitch WSS socket independent from HUD visibility!
    g_sceneTwitch.setChannel(clean, false);
}

QByteArray getSceneChatJson()
{
    return UbiqueHudWindow::buildChatJson(g_sceneTwitch);
}

QByteArray getSceneEmotesJson()
{
    return g_sceneTwitch.getEmotesJson();
}

QByteArray getRecentChatJson()
{
    std::lock_guard<std::mutex> lk(g_hudWinMutex);
    if (g_hudWin) return g_hudWin->getRecentChatJson();
    return QByteArray("{\"channel\":\"\",\"connected\":false,\"viewers\":-1,\"messages\":[]}");
}

void setSmsChatChannel(const QString &channel)
{
    QString clean = channel.trimmed().toLower();
    if (clean.startsWith('#')) clean = clean.mid(1);
    if (clean.startsWith('@')) clean = clean.mid(1);
    if (clean == g_smsChannel) return;
    g_smsChannel = clean;
    g_smsTwitch.setChannel(clean, false);
}

std::vector<SmsChatMsg> getSmsChatMessages()
{
    std::vector<SmsChatMsg> out;
    if (g_smsChannel.isEmpty()) return out;
    std::vector<ChatMessage> raw;
    int v = -1;
    bool conn = false;
    g_smsTwitch.getSnapshot(raw, v, conn);
    out.reserve(raw.size());
    for (const auto &m : raw) {
        out.push_back({m.user, m.text, m.color, m.timestampMs});
    }
    return out;
}

} // namespace UbiqueHud
