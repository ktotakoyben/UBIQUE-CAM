#pragma once

#ifdef __cplusplus
#include <QList>
#include <QString>

namespace UbiqueKeyTyper {

struct PresetInfo {
    QString id;
    QString name;
    QString subtitle;
};

struct Config {
    bool enabled = false;
    QString presetId = "leobog_hi8se";
    int volumePct = 75;     // 0..100
    bool randomPitch = true;
    bool monitorLocal = false; // Also monitor in streamer's headphones
};

QList<PresetInfo> listPresets();
Config getConfig();
void applyConfig(const Config &cfg);
void triggerTestKey();
bool isRunning();

} // namespace UbiqueKeyTyper

extern "C" {
#endif

void ubique_keytyper_register_source(void);
void ubique_keytyper_init_frontend(void);
void ubique_keytyper_shutdown(void);

#ifdef __cplusplus
}
#endif
