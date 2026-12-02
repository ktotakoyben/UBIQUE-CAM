#pragma once
#include <QJsonObject>
#include <QString>
#include <functional>
#include <vector>

namespace UbiqueRemote {

using ActionHandler = std::function<void(const QJsonObject &cmd)>;

struct Config {
    bool enabled = false;
    int port = 7842;
};

void init(ActionHandler onAction);
void shutdown();

Config getConfig();
void applyConfig(const Config &cfg);
bool isRunning();
bool hasRecentClient(int withinSeconds = 10);

// Returns e.g. "http://192.168.1.42:7842"
QString getAccessUrl();

// Called on Qt/OBS main thread periodically (~250ms) when server is running
void publishStateJson(const QByteArray &utf8Json);

// Lightweight native QR code matrix generator (returns N x N boolean grid, empty on error)
std::vector<std::vector<bool>> encodeQrMatrix(const QString &text);

} // namespace UbiqueRemote
