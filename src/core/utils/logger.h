#ifndef LOGGER_H
#define LOGGER_H

#include "QtCore/qfileinfo.h"
#include <QDebug>

enum class LogLevel {
    DEBUG,
    WARNING,
    ERROR,
    INFO,
};

struct ColorOutput {
    QString color = "default"; 
    LogLevel level = LogLevel::DEBUG; 
    QString colorCode = "\033[0m";
    QString tag = "";
};

inline std::unordered_map<LogLevel, ColorOutput> levelColorMap = {
    {LogLevel::DEBUG, {"blue", LogLevel::DEBUG, "\033[34m"}},
    {LogLevel::WARNING, {"yellow", LogLevel::WARNING, "\033[33m"}},
    {LogLevel::ERROR, {"red", LogLevel::ERROR, "\033[31m"}},
    {LogLevel::INFO, {"green", LogLevel::INFO, "\033[32m"}},
};

inline std::unordered_map<QString, QString> colorCodeMap = {
    {"default", "\033[0m"},
    {"red", "\033[31m"},
    {"green", "\033[32m"},
    {"blue", "\033[34m"},
    {"yellow", "\033[33m"},
    {"cyan", "\033[36m"},
    {"magenta", "\033[35m"},
    {"white", "\033[37m"},
    {"black", "\033[30m"},
    {"gray", "\033[90m"},
    {"light_red", "\033[91m"},
    {"light_green", "\033[92m"},
    {"light_blue", "\033[94m"},
    {"light_cyan", "\033[96m"},
    {"light_magenta", "\033[95m"},
    {"light_yellow", "\033[93m"},
    {"orange", "\033[33m"},
};

#pragma region qLog

inline ColorOutput qLog(const QString& tag, const std::optional<LogLevel>& level, const QString& color) {
    QString usedColor;
    QString usedColorCode;
    LogLevel tmpLevel;

    if (!level.has_value()) {
        tmpLevel = LogLevel::INFO;
    } else {
        tmpLevel = level.value();
    }

    if (!color.isNull() && !color.isEmpty()) {
        
        usedColor = color;
        usedColorCode = colorCodeMap[usedColor];
    } else {
        
        auto it = levelColorMap.find(tmpLevel);
        if (it != levelColorMap.end()) {
            usedColor = it->second.color;
            usedColorCode = it->second.colorCode;
        } else {
            
            usedColor = "default";
            usedColorCode = "\033[0m";
        }
    }

    return {usedColor, tmpLevel, usedColorCode, tag};
}

inline ColorOutput qLog() {
    return qLog("", LogLevel::DEBUG, "");
}

inline ColorOutput qLog(const std::optional<LogLevel>& level) {
    return qLog("", level, "");
}

inline ColorOutput qLog(const std::optional<LogLevel>& level, const QString& color) {
    return qLog("", level, color);
}

inline ColorOutput qLog(const QString& tag) {
    return qLog(tag, LogLevel::DEBUG, "");
}

inline ColorOutput qLog(const QString& tag, const QString& color) {
    return qLog(tag, LogLevel::DEBUG, color);
}
#pragma endregion

inline QString getFileName(const char* filePath) {
    QFileInfo fileInfo(filePath);
    return fileInfo.fileName();
}

inline QDebug operator<<(const ColorOutput& out, const QString& msg) {
    QString logLevel;
    if (out.level == LogLevel::DEBUG)
        logLevel = "DEBUG";
    else if (out.level == LogLevel::WARNING)
        logLevel = "WARNING";
    else if (out.level == LogLevel::ERROR)
        logLevel = "ERROR";
    else
        logLevel = "INFO"; 

    
    

    
    

    if (out.tag.isNull() || out.tag.isEmpty()) {
        return qDebug().noquote() << QString(out.colorCode + "[%1] %2\033[0m").arg(logLevel, msg);
    } else {
        return qDebug().noquote() << QString(out.colorCode + "[%1] [%2] %3\033[0m").arg(logLevel, out.tag, msg);
    }
}

#endif 
