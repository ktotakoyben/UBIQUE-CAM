#include "ubique-backup.h"
#include <obs-frontend-api.h>
#include <util/base.h>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QUuid>

namespace UbiqueBackup {

static const qint64 kMaxAssetBytes = 80LL * 1024LL * 1024LL; // 80 MB per asset file

static QString obsConfigRoot()
{
    QString appData = qEnvironmentVariable("APPDATA");
    if (!appData.isEmpty()) {
        return QDir::cleanPath(appData + "/obs-studio");
    }
    return QDir::cleanPath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/../obs-studio");
}

static bool isPackableAssetExt(const QString &extLower)
{
    static const QSet<QString> kExts = {
        "png", "jpg", "jpeg", "webp", "bmp", "gif", "svg", "tga",
        "mp4", "mov", "webm", "mkv", "avi",
        "mp3", "wav", "ogg", "flac",
        "cube", "effect", "html", "css", "js", "ttf", "otf"
    };
    return kExts.contains(extLower);
}

static QJsonValue rewriteJsonForExport(const QJsonValue &val,
                                       const QString &assetsDir,
                                       QHash<QString, QString> &copiedMap,
                                       int &assetCounter)
{
    if (val.isObject()) {
        QJsonObject obj = val.toObject();
        for (auto it = obj.begin(); it != obj.end(); ++it) {
            it.value() = rewriteJsonForExport(it.value(), assetsDir, copiedMap, assetCounter);
        }
        return obj;
    }
    if (val.isArray()) {
        QJsonArray arr = val.toArray();
        for (int i = 0; i < arr.size(); i++) {
            arr[i] = rewriteJsonForExport(arr[i], assetsDir, copiedMap, assetCounter);
        }
        return arr;
    }
    if (val.isString()) {
        QString s = val.toString();
        if (s.size() >= 4 && s.size() < 512 && !s.startsWith("http://") && !s.startsWith("https://")) {
            QFileInfo fi(s);
            if (fi.exists() && fi.isFile() && fi.size() > 0 && fi.size() <= kMaxAssetBytes) {
                QString ext = fi.suffix().toLower();
                if (isPackableAssetExt(ext)) {
                    QString canon = fi.canonicalFilePath();
                    if (canon.isEmpty()) canon = fi.absoluteFilePath();
                    QString token = copiedMap.value(canon);
                    if (token.isEmpty()) {
                        assetCounter++;
                        QString safeFile = QString("%1_%2").arg(assetCounter, 3, 10, QChar('0')).arg(fi.fileName());
                        QString dest = assetsDir + "/" + safeFile;
                        if (QFile::copy(canon, dest)) {
                            token = "UBIQUE_ASSET://" + safeFile;
                            copiedMap.insert(canon, token);
                        }
                    }
                    if (!token.isEmpty()) return token;
                }
            }
        }
    }
    return val;
}

static QJsonValue rewriteJsonForImport(const QJsonValue &val, const QString &assetsTargetDir)
{
    if (val.isObject()) {
        QJsonObject obj = val.toObject();
        for (auto it = obj.begin(); it != obj.end(); ++it) {
            it.value() = rewriteJsonForImport(it.value(), assetsTargetDir);
        }
        return obj;
    }
    if (val.isArray()) {
        QJsonArray arr = val.toArray();
        for (int i = 0; i < arr.size(); i++) {
            arr[i] = rewriteJsonForImport(arr[i], assetsTargetDir);
        }
        return arr;
    }
    if (val.isString()) {
        QString s = val.toString();
        if (s.startsWith("UBIQUE_ASSET://")) {
            QString rel = QFileInfo(s.mid(QString("UBIQUE_ASSET://").size())).fileName();
            if (!rel.isEmpty() && rel != "." && rel != "..") {
                return QDir::fromNativeSeparators(QDir::cleanPath(assetsTargetDir + "/" + rel));
            }
        }
    }
    return val;
}

static QString findCurrentSceneCollectionFile(const QString &scenesDir, const QString &collectionName)
{
    QDir dir(scenesDir);
    QStringList files = dir.entryList(QStringList() << "*.json", QDir::Files);
    for (const QString &fn : files) {
        QString full = dir.absoluteFilePath(fn);
        QFile f(full);
        if (!f.open(QIODevice::ReadOnly)) continue;
        QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        f.close();
        if (doc.isObject() && doc.object()["name"].toString() == collectionName) {
            return full;
        }
    }
    // Fallback: match sanitized filename
    QString guess = dir.absoluteFilePath(collectionName + ".json");
    if (QFile::exists(guess)) return guess;
    return QString();
}

bool exportFullSetupZip(const QString &zipPath, QString *summaryOut, QString *errOut)
{
    if (zipPath.isEmpty()) {
        if (errOut) *errOut = "Не указан путь для сохранения";
        return false;
    }

    // Flush current OBS scene collection & filter settings to disk
    obs_frontend_save();

    char *colNameC = obs_frontend_get_current_scene_collection();
    QString colName = colNameC ? QString::fromUtf8(colNameC) : QString();
    bfree(colNameC);

    if (colName.isEmpty()) {
        if (errOut) *errOut = "Не удалось определить текущую коллекцию сцен OBS";
        return false;
    }

    QString scenesDir = obsConfigRoot() + "/basic/scenes";
    QString srcJsonPath = findCurrentSceneCollectionFile(scenesDir, colName);
    if (srcJsonPath.isEmpty()) {
        if (errOut) *errOut = "Файл коллекции сцен не найден в " + scenesDir;
        return false;
    }

    QFile inFile(srcJsonPath);
    if (!inFile.open(QIODevice::ReadOnly)) {
        if (errOut) *errOut = "Не удалось прочитать " + srcJsonPath;
        return false;
    }
    QJsonDocument doc = QJsonDocument::fromJson(inFile.readAll());
    inFile.close();
    if (!doc.isObject()) {
        if (errOut) *errOut = "Повреждённый JSON коллекции сцен";
        return false;
    }

    // Prepare temporary staging directory
    QString stageDir = QDir::tempPath() + "/ubique_export_" + QUuid::createUuid().toString(QUuid::Id128);
    QString assetsDir = stageDir + "/assets";
    QDir().mkpath(assetsDir);

    QHash<QString, QString> copiedMap;
    int assetCounter = 0;
    QJsonObject rewritten = rewriteJsonForExport(doc.object(), assetsDir, copiedMap, assetCounter).toObject();

    // Write portable scene collection JSON
    QFile outJson(stageDir + "/scene_collection.json");
    if (!outJson.open(QIODevice::WriteOnly)) {
        QDir(stageDir).removeRecursively();
        if (errOut) *errOut = "Не удалось записать scene_collection.json";
        return false;
    }
    outJson.write(QJsonDocument(rewritten).toJson(QJsonDocument::Indented));
    outJson.close();

    // Write manifest
    QJsonObject manifest;
    manifest["format"] = "ubique-full-backup-v1";
    manifest["collection_name"] = colName;
    manifest["exported_at"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    manifest["assets_count"] = assetCounter;
    QFile manFile(stageDir + "/manifest.json");
    if (manFile.open(QIODevice::WriteOnly)) {
        manFile.write(QJsonDocument(manifest).toJson(QJsonDocument::Indented));
        manFile.close();
    }

    if (QFile::exists(zipPath)) QFile::remove(zipPath);

    // Pack using built-in Windows tar.exe (creates standard ZIP with -a)
    QProcess proc;
    proc.start("tar.exe", {"-a", "-c", "-f", QDir::toNativeSeparators(zipPath), "-C", QDir::toNativeSeparators(stageDir), "."});
    bool finished = proc.waitForFinished(60000);
    int exitCode = proc.exitCode();
    QDir(stageDir).removeRecursively();

    if (!finished || exitCode != 0 || !QFile::exists(zipPath)) {
        if (errOut) *errOut = "Ошибка упаковки архива (tar.exe)";
        return false;
    }

    int sourcesCount = rewritten["sources"].toArray().size();
    if (summaryOut) {
        *summaryOut = QString("Экспортировано: коллекция «%1», %2 источников/сцен и %3 медиа-файлов")
                          .arg(colName)
                          .arg(sourcesCount)
                          .arg(assetCounter);
    }
    blog(LOG_INFO, "[ubique-cam] Exported full OBS setup backup: %s (%d sources, %d assets)",
         zipPath.toUtf8().constData(), sourcesCount, assetCounter);
    return true;
}

bool importFullSetupZip(const QString &zipPath, QString *importedNameOut, QString *summaryOut, QString *errOut)
{
    if (zipPath.isEmpty() || !QFile::exists(zipPath)) {
        if (errOut) *errOut = "Файл бэкапа не найден";
        return false;
    }

    QString tmpDir = QDir::tempPath() + "/ubique_import_" + QUuid::createUuid().toString(QUuid::Id128);
    QDir().mkpath(tmpDir);

    QProcess proc;
    proc.start("tar.exe", {"-x", "-f", QDir::toNativeSeparators(zipPath), "-C", QDir::toNativeSeparators(tmpDir)});
    bool finished = proc.waitForFinished(60000);
    if (!finished || proc.exitCode() != 0) {
        QDir(tmpDir).removeRecursively();
        if (errOut) *errOut = "Не удалось распаковать архив бэкапа";
        return false;
    }

    QFile scFile(tmpDir + "/scene_collection.json");
    if (!scFile.open(QIODevice::ReadOnly)) {
        QDir(tmpDir).removeRecursively();
        if (errOut) *errOut = "В архиве нет scene_collection.json (неверный формат)";
        return false;
    }
    QJsonDocument doc = QJsonDocument::fromJson(scFile.readAll());
    scFile.close();
    if (!doc.isObject()) {
        QDir(tmpDir).removeRecursively();
        if (errOut) *errOut = "Повреждённый scene_collection.json";
        return false;
    }

    QJsonObject root = doc.object();
    QString origName = root["name"].toString();
    if (origName.isEmpty()) origName = "UBIQUE_Backup";

    QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmm");
    QString newName = QString("%1 (Import %2)").arg(origName, stamp);
    QString safeSlug = newName;
    safeSlug.replace(QRegularExpression("[^A-Za-z0-9_\\-\\x{0400}-\\x{04FF}]+"), "_");
    safeSlug = safeSlug.trimmed();
    if (safeSlug.isEmpty() || safeSlug == "_") safeSlug = "UBIQUE_Backup";

    // Copy bundled assets to %APPDATA%/obs-studio/ubique-assets/<safeSlug>/
    QString targetAssetsDir = obsConfigRoot() + "/ubique-assets/" + safeSlug;
    QDir().mkpath(targetAssetsDir);

    int copiedAssets = 0;
    QDir srcAssets(tmpDir + "/assets");
    if (srcAssets.exists()) {
        for (const QFileInfo &fi : srcAssets.entryInfoList(QDir::Files)) {
            QString dst = targetAssetsDir + "/" + fi.fileName();
            if (QFile::exists(dst)) QFile::remove(dst);
            if (QFile::copy(fi.absoluteFilePath(), dst)) copiedAssets++;
        }
    }

    // Rewrite portable tokens to real paths on this PC
    QJsonObject restored = rewriteJsonForImport(root, targetAssetsDir).toObject();
    restored["name"] = newName;

    QString scenesDir = obsConfigRoot() + "/basic/scenes";
    QDir().mkpath(scenesDir);
    QString destJsonPath = scenesDir + "/" + safeSlug + ".json";
    QFile outF(destJsonPath);
    if (!outF.open(QIODevice::WriteOnly)) {
        QDir(tmpDir).removeRecursively();
        if (errOut) *errOut = "Не удалось сохранить коллекцию сцен в " + destJsonPath;
        return false;
    }
    outF.write(QJsonDocument(restored).toJson(QJsonDocument::Indented));
    outF.close();

    QDir(tmpDir).removeRecursively();

    if (importedNameOut) *importedNameOut = newName;
    if (summaryOut) {
        *summaryOut = QString("Импортировано «%1» (%2 файлов). Перезапусти OBS и выбери её в меню «Коллекция сцен».")
                          .arg(newName)
                          .arg(copiedAssets);
    }
    blog(LOG_INFO, "[ubique-cam] Imported OBS setup backup as '%s' (%d assets)",
         newName.toUtf8().constData(), copiedAssets);
    return true;
}

} // namespace UbiqueBackup
