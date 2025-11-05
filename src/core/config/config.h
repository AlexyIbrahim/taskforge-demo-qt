#ifndef CONFIG_H
#define CONFIG_H

#include "QtCore/qvariant.h"
#include "src/core/config/settings_service.h"
#include <QObject>

class Config : public QObject
{
    Q_OBJECT
public:
    explicit Config(QObject *parent = nullptr);

    Q_INVOKABLE bool getIsDebug();
private:
    SettingsService instance;
    bool isInitialized;
    SettingsService& Instance();
    void initDefaultValues();
signals:

};

#endif 
