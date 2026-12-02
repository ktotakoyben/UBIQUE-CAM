#pragma once
#include <QList>
#include <QString>

namespace UbiqueDShow {

struct CameraInfo {
    QString friendlyName;
    QString devicePath;
    QString displayName;
};

// Enumerate all connected Windows DirectShow video capture devices (with unique DevicePath)
QList<CameraInfo> listCameras();

// Read all IAMVideoProcAmp and IAMCameraControl properties as compact JSON.
// deviceId can be a DevicePath (preferred) or FriendlyName (legacy fallback).
QString captureCameraSettingsJson(const QString &deviceId, QString *errOut = nullptr);

// Apply saved JSON properties back to the DirectShow camera.
// deviceId can be a DevicePath (preferred) or FriendlyName (legacy fallback).
bool applyCameraSettingsJson(const QString &deviceId, const QString &jsonStr, QString *errOut = nullptr);

} // namespace UbiqueDShow
