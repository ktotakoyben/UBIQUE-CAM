#pragma once
#include <QString>

namespace UbiqueBackup {

// Export the entire current OBS Scene Collection (all scenes, sources, filters, UBIQUE settings)
// PLUS all referenced local image/overlay/audio/LUT assets into a single portable .zip file.
bool exportFullSetupZip(const QString &zipPath, QString *summaryOut = nullptr, QString *errOut = nullptr);

// Import a .zip created by exportFullSetupZip():
// extracts assets to %APPDATA%/obs-studio/ubique-assets/<name>/, rewrites paths,
// and installs the restored Scene Collection into %APPDATA%/obs-studio/basic/scenes/.
bool importFullSetupZip(const QString &zipPath, QString *importedNameOut = nullptr,
                        QString *summaryOut = nullptr, QString *errOut = nullptr);

} // namespace UbiqueBackup
