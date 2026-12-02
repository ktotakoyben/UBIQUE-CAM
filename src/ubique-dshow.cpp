#include "ubique-dshow.h"
#include <util/base.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <dshow.h>

#pragma comment(lib, "strmiids.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")

#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>

namespace UbiqueDShow {

struct ComScope {
    bool needUninit = false;
    ComScope() {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (SUCCEEDED(hr)) needUninit = true;
    }
    ~ComScope() {
        if (needUninit) CoUninitialize();
    }
};

static QString readPropString(IPropertyBag *propBag, const wchar_t *propName)
{
    QString out;
    VARIANT var;
    VariantInit(&var);
    if (SUCCEEDED(propBag->Read(propName, &var, nullptr)) && var.vt == VT_BSTR && var.bstrVal) {
        out = QString::fromWCharArray(var.bstrVal);
    }
    VariantClear(&var);
    return out;
}

static IBaseFilter *findCameraFilter(const QString &targetId)
{
    ICreateDevEnum *devEnum = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_SystemDeviceEnum, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_ICreateDevEnum, (void **)&devEnum);
    if (FAILED(hr) || !devEnum) return nullptr;

    IEnumMoniker *enumMoniker = nullptr;
    hr = devEnum->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, &enumMoniker, 0);
    if (hr != S_OK || !enumMoniker) {
        devEnum->Release();
        return nullptr;
    }

    IBaseFilter *exactMatch = nullptr;
    IBaseFilter *nameFallback = nullptr;
    IMoniker *moniker = nullptr;
    while (enumMoniker->Next(1, &moniker, nullptr) == S_OK) {
        IPropertyBag *propBag = nullptr;
        hr = moniker->BindToStorage(nullptr, nullptr, IID_IPropertyBag, (void **)&propBag);
        if (SUCCEEDED(hr) && propBag) {
            QString devPath = readPropString(propBag, L"DevicePath");
            QString friendly = readPropString(propBag, L"FriendlyName");
            if (!devPath.isEmpty() && devPath == targetId) {
                moniker->BindToObject(nullptr, nullptr, IID_IBaseFilter, (void **)&exactMatch);
            } else if (!nameFallback && !friendly.isEmpty() && friendly == targetId) {
                moniker->BindToObject(nullptr, nullptr, IID_IBaseFilter, (void **)&nameFallback);
            }
            propBag->Release();
        }
        moniker->Release();
        if (exactMatch) break;
    }

    enumMoniker->Release();
    devEnum->Release();

    if (exactMatch) {
        if (nameFallback) nameFallback->Release();
        return exactMatch;
    }
    return nameFallback;
}

QList<CameraInfo> listCameras()
{
    QList<CameraInfo> list;
    ComScope com;

    ICreateDevEnum *devEnum = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_SystemDeviceEnum, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_ICreateDevEnum, (void **)&devEnum);
    if (FAILED(hr) || !devEnum) return list;

    IEnumMoniker *enumMoniker = nullptr;
    hr = devEnum->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, &enumMoniker, 0);
    if (hr != S_OK || !enumMoniker) {
        devEnum->Release();
        return list;
    }

    QHash<QString, int> nameCounts;
    IMoniker *moniker = nullptr;
    while (enumMoniker->Next(1, &moniker, nullptr) == S_OK) {
        IPropertyBag *propBag = nullptr;
        if (SUCCEEDED(moniker->BindToStorage(nullptr, nullptr, IID_IPropertyBag, (void **)&propBag)) && propBag) {
            QString friendly = readPropString(propBag, L"FriendlyName");
            QString devPath = readPropString(propBag, L"DevicePath");
            if (!friendly.isEmpty()) {
                int count = ++nameCounts[friendly];
                CameraInfo info;
                info.friendlyName = friendly;
                info.devicePath = devPath.isEmpty() ? friendly : devPath;
                info.displayName = (count > 1) ? QString("%1 #%2").arg(friendly).arg(count) : friendly;
                list.append(info);
            }
            propBag->Release();
        }
        moniker->Release();
    }

    enumMoniker->Release();
    devEnum->Release();
    return list;
}

static const long kProcAmpProps[] = {
    VideoProcAmp_Brightness,
    VideoProcAmp_Contrast,
    VideoProcAmp_Hue,
    VideoProcAmp_Saturation,
    VideoProcAmp_Sharpness,
    VideoProcAmp_Gamma,
    VideoProcAmp_ColorEnable,
    VideoProcAmp_WhiteBalance,
    VideoProcAmp_BacklightCompensation,
    VideoProcAmp_Gain
};

static const long kCamCtrlProps[] = {
    CameraControl_Pan,
    CameraControl_Tilt,
    CameraControl_Roll,
    CameraControl_Zoom,
    CameraControl_Exposure,
    CameraControl_Iris,
    CameraControl_Focus
};

QString captureCameraSettingsJson(const QString &deviceId, QString *errOut)
{
    if (deviceId.isEmpty()) {
        if (errOut) *errOut = "Камера не выбрана";
        return QString();
    }

    ComScope com;
    IBaseFilter *cam = findCameraFilter(deviceId);
    if (!cam) {
        if (errOut) *errOut = "Камера не найдена";
        blog(LOG_WARNING, "[ubique-cam] DShow capture: camera not found (%s)", deviceId.toUtf8().constData());
        return QString();
    }

    QJsonObject root;
    QJsonObject procObj;
    QJsonObject ctrlObj;
    int savedCount = 0;

    IAMVideoProcAmp *procAmp = nullptr;
    if (SUCCEEDED(cam->QueryInterface(IID_IAMVideoProcAmp, (void **)&procAmp)) && procAmp) {
        for (long prop : kProcAmpProps) {
            long val = 0, flags = 0;
            if (SUCCEEDED(procAmp->Get(prop, &val, &flags))) {
                QJsonObject p;
                p["v"] = (int)val;
                p["f"] = (int)flags;
                procObj[QString::number(prop)] = p;
                savedCount++;
            }
        }
        procAmp->Release();
    }

    IAMCameraControl *camCtrl = nullptr;
    if (SUCCEEDED(cam->QueryInterface(IID_IAMCameraControl, (void **)&camCtrl)) && camCtrl) {
        for (long prop : kCamCtrlProps) {
            long val = 0, flags = 0;
            if (SUCCEEDED(camCtrl->Get(prop, &val, &flags))) {
                QJsonObject p;
                p["v"] = (int)val;
                p["f"] = (int)flags;
                ctrlObj[QString::number(prop)] = p;
                savedCount++;
            }
        }
        camCtrl->Release();
    }

    cam->Release();

    if (savedCount == 0) {
        if (errOut) *errOut = "Драйвер камеры не вернул параметры";
        return QString();
    }

    root["proc"] = procObj;
    root["ctrl"] = ctrlObj;
    blog(LOG_INFO, "[ubique-cam] DShow captured %d properties", savedCount);
    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
}

bool applyCameraSettingsJson(const QString &deviceId, const QString &jsonStr, QString *errOut)
{
    if (deviceId.isEmpty()) {
        if (errOut) *errOut = "Камера не выбрана";
        return false;
    }
    if (jsonStr.isEmpty()) {
        if (errOut) *errOut = "Слот пуст — сначала сохрани настройки";
        return false;
    }

    QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
    if (!doc.isObject()) {
        if (errOut) *errOut = "Повреждённые данные пресета";
        return false;
    }

    ComScope com;
    IBaseFilter *cam = findCameraFilter(deviceId);
    if (!cam) {
        if (errOut) *errOut = "Камера не найдена";
        blog(LOG_WARNING, "[ubique-cam] DShow apply: camera not found (%s)", deviceId.toUtf8().constData());
        return false;
    }

    QJsonObject root = doc.object();
    QJsonObject procObj = root["proc"].toObject();
    QJsonObject ctrlObj = root["ctrl"].toObject();
    int appliedCount = 0;
    int failedCount = 0;

    // Apply CameraControl first (Exposure / Focus / Zoom), then VideoProcAmp (Gain / WB / Brightness)
    // Logitech drivers can reset Gain when Exposure switches Auto->Manual, so this order is more reliable.
    IAMCameraControl *camCtrl = nullptr;
    if (SUCCEEDED(cam->QueryInterface(IID_IAMCameraControl, (void **)&camCtrl)) && camCtrl) {
        for (auto it = ctrlObj.begin(); it != ctrlObj.end(); ++it) {
            bool okKey = false;
            long prop = it.key().toLong(&okKey);
            if (!okKey) continue;
            QJsonObject p = it.value().toObject();
            long val = (long)p["v"].toInt();
            long flags = (long)p["f"].toInt();
            HRESULT hr = camCtrl->Set(prop, val, flags);
            if (FAILED(hr) && (flags & CameraControl_Flags_Manual)) {
                // Retry once after switching mode on finicky UVC/Logitech drivers
                hr = camCtrl->Set(prop, val, flags);
            }
            if (SUCCEEDED(hr)) {
                appliedCount++;
            } else {
                failedCount++;
                blog(LOG_DEBUG, "[ubique-cam] DShow CameraControl prop %ld failed (hr=0x%08lX)", prop, (unsigned long)hr);
            }
        }
        camCtrl->Release();
    }

    IAMVideoProcAmp *procAmp = nullptr;
    if (SUCCEEDED(cam->QueryInterface(IID_IAMVideoProcAmp, (void **)&procAmp)) && procAmp) {
        for (auto it = procObj.begin(); it != procObj.end(); ++it) {
            bool okKey = false;
            long prop = it.key().toLong(&okKey);
            if (!okKey) continue;
            QJsonObject p = it.value().toObject();
            long val = (long)p["v"].toInt();
            long flags = (long)p["f"].toInt();
            HRESULT hr = procAmp->Set(prop, val, flags);
            if (FAILED(hr) && (flags & VideoProcAmp_Flags_Manual)) {
                hr = procAmp->Set(prop, val, flags);
            }
            if (SUCCEEDED(hr)) {
                appliedCount++;
            } else {
                failedCount++;
                blog(LOG_DEBUG, "[ubique-cam] DShow VideoProcAmp prop %ld failed (hr=0x%08lX)", prop, (unsigned long)hr);
            }
        }
        procAmp->Release();
    }

    cam->Release();
    if (appliedCount == 0) {
        if (errOut) *errOut = "Не удалось применить параметры к камере";
        return false;
    }
    blog(LOG_INFO, "[ubique-cam] DShow applied %d properties (%d skipped)", appliedCount, failedCount);
    return true;
}

} // namespace UbiqueDShow

#else
namespace UbiqueDShow {
QList<CameraInfo> listCameras() { return {}; }
QString captureCameraSettingsJson(const QString &, QString *errOut) {
    if (errOut) *errOut = "Только для Windows";
    return {};
}
bool applyCameraSettingsJson(const QString &, const QString &, QString *errOut) {
    if (errOut) *errOut = "Только для Windows";
    return false;
}
} // namespace UbiqueDShow
#endif
