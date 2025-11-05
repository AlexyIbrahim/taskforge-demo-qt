#include "utils.h"
#include <QDebug>
#include <QStandardPaths>
#include <QSettings>
#include <QCoreApplication>
#include "src/core/app/app.h"
#include "src/core/database/storage_service.h"
#include <QAction>
#include <QIcon>


Utils::Utils(QObject *parent)
    : QObject{parent}
{
}

QGuiApplication& Utils::getQApp() {
    QGuiApplication *app = qobject_cast<QGuiApplication *>(QCoreApplication::instance());
    return *app;
}

App& Utils::getApp() {
    App& app = App::getInstance();
    return app;
}

StorageService& Utils::getStorageService() {
    App& app = App::getInstance();
    return app.storageService;
}

Config& Utils::getConfig() {
    App& app = App::getInstance();
    return app.config;
}

QString Utils::localFilePath(const QString& path) {
    QUrl url(path);
    if (url.isLocalFile()) {
        return url.toLocalFile();
    }

    return path;
}

QFileInfo Utils::getFileInfoFromPath(const QString& path) {
    QString localPath = localFilePath(path);

    QFileInfo fileInfo(localPath);
    return fileInfo;
}

bool Utils::isFile(const QString& path) {
    return getFileInfoFromPath(path).isFile();
}

bool Utils::isDir(const QString& path) {
    return getFileInfoFromPath(path).isDir();
}

QString Utils::getFilenameFromPath(const QString& path) {
    return getFileInfoFromPath(path).fileName();
}

ScriptLanguageInfo Utils::getScriptLanguageInfo(ScriptLanguageEnum language) {
    switch (language) {
    case ScriptLanguageEnum::JavaScript:
        return {"javascript", "JavaScript", "js"};
    case ScriptLanguageEnum::Python:
        return {"python", "Python", "py"};
    default:
        return {"unknown", "Unknown", "N/A"};
    }
}

std::optional<ScriptLanguageInfo> Utils::getScriptLanguageByExtension(const QString &extension) {
    ScriptLanguageEnum language = extensionLanguagesMap.value(extension, ScriptLanguageEnum::Unknown);
    return getScriptLanguageInfo(language);
}














void Utils::deleteFile(const QString &path) {
    QFile file(path);
    file.remove();
}

bool Utils::fileExists(const QString &path) {
    return QFile::exists(path);
}

bool Utils::createAlias(const QString &sourceFilePath, const QString &aliasPath) {
    
    if (!QFile::exists(sourceFilePath)) {
        qDebug() << "Source file does not exist!";
        return false;
    }

    
    QFileInfo aliasInfo(aliasPath);
    if (aliasInfo.isDir()) {
        qDebug() << "Alias path is a directory!";
        return false;
    }

    
    QString command = "ln -s \"" + sourceFilePath + "\" \"" + aliasPath + "\"";
    int result = system(command.toStdString().c_str());
    if (result != 0) {
        qDebug() << "Failed to create alias!";
        return false;
    }

    qDebug() << "Alias created successfully!";
    return true;
}
