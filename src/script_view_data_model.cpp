#include "script_view_data_model.h"
#include "src/core/database/storage_service.h"
#include "src/core/utils.h"
#include "src/models/script_model.h"
#include "src/core/config/settings_service.h"
#include <QSet>
#include <QDebug>

ScriptViewDataModel::ScriptViewDataModel(QObject *parent)
    : QAbstractListModel{parent}
{}

int ScriptViewDataModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_scripts.count();
}

QVariant ScriptViewDataModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid()) return QVariant();

    const ScriptData &script = m_scripts[index.row()];
    switch (role) {
    case ScriptPathRole:
        return script.path;
    case ScriptLanguageRole:
        return script.language;
    case ScriptTitleRole:
        return script.title;
    case ScriptExtensionRole:
        return script.extension;
    case ScriptExtensionLanguageRole:
        return script.extensionLanguage;
    case ScriptLocationRole:
        return script.location;
    case ScriptModelRole:
        
        return QVariant::fromValue(script.data);
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> ScriptViewDataModel::roleNames() const {
    QHash<int, QByteArray> roles;
    roles[ScriptTitleRole] = "title";
    roles[ScriptPathRole] = "path";
    roles[ScriptLocationRole] = "location";
    roles[ScriptModelRole] = "data";
    return roles;
}

void ScriptViewDataModel::addScript(const ScriptModel &scriptModel) {
    QString extension = QFileInfo(scriptModel.path).suffix();

    std::optional<ScriptLanguageInfo> languageInfo = Utils::getScriptLanguageByExtension(extension);

    QString displayName = "Unknown";
    if (languageInfo.has_value()) {
        displayName = languageInfo->displayName;
    }

    
    QString fileName;
    if (scriptModel.alias.isEmpty()) {
        fileName = Utils::getFilenameFromPath(scriptModel.path);
    } else {
        fileName = scriptModel.alias;
    }

    ScriptLocationEnum locationEnum = static_cast<ScriptLocationEnum>(scriptModel.location);
    QString locationName = scriptLocationDescription[locationEnum];

    beginInsertRows(QModelIndex(), rowCount(), rowCount());
    m_scripts.append(ScriptData{&scriptModel, scriptModel.path, scriptModel.language, fileName, extension, displayName, locationName});
    endInsertRows();
}

void ScriptViewDataModel::clear() {
    beginResetModel();
    m_scripts.clear();
    endResetModel();
}

void ScriptViewDataModel::reloadData() {
    StorageService& storageService = Utils::getStorageService();

    
    clear();

    
    QList<ScriptModel*> scripts = storageService.getAll<ScriptModel>();

    
    QSet<QString> seenPaths;

    
    for (ScriptModel* script : scripts) {
        if (!seenPaths.contains(script->path)) {
            seenPaths.insert(script->path);
            addScript(*script);
        } else {
            qWarning() << "Skipping duplicate script with path:" << script->path;
        }
    }
}

QStringList ScriptViewDataModel::getSections() const {
    QSet<QString> sections;
    
    
    for (const ScriptData& script : m_scripts) {
        if (script.data) {
            QString section = script.data->section.isEmpty() ? "Default" : script.data->section;
            
            
            if (!m_searchFilter.isEmpty()) {
                QString lower = m_searchFilter.toLower();
                bool matches = script.data->alias.toLower().contains(lower) ||
                              script.data->path.toLower().contains(lower) ||
                              script.data->language.toLower().contains(lower);
                if (!matches) continue;
            }
            
            sections.insert(section);
        }
    }
    
    
    QStringList result = sections.values();
    result.sort();
    
    
    if (result.contains("Default")) {
        result.removeAll("Default");
        result.prepend("Default");
    }
    
    return result;
}

QVariantList ScriptViewDataModel::getScriptsForSection(const QString& section) const {
    QVariantList result;
    
    for (const ScriptData& script : m_scripts) {
        if (script.data) {
            QString scriptSection = script.data->section.isEmpty() ? "Default" : script.data->section;
            
            if (scriptSection == section) {
                
                if (!m_searchFilter.isEmpty()) {
                    QString lower = m_searchFilter.toLower();
                    bool matches = script.data->alias.toLower().contains(lower) ||
                                  script.data->path.toLower().contains(lower) ||
                                  script.data->language.toLower().contains(lower);
                    if (!matches) continue;
                }
                
                result.append(QVariant::fromValue(script.data));
            }
        }
    }
    
    return result;
}

void ScriptViewDataModel::setSectionExpanded(const QString& section, bool expanded) {
    SettingsService::Instance().saveSectionState(section, expanded);
}

bool ScriptViewDataModel::isSectionExpanded(const QString& section) const {
    return SettingsService::Instance().getSectionState(section, true);
}

void ScriptViewDataModel::setSearchFilter(const QString& searchText) {
    m_searchFilter = searchText;
    
    emit dataChanged(index(0), index(rowCount() - 1));
}

void ScriptViewDataModel::refreshScript(const QString& path) {
    
    StorageService& storageService = Utils::getStorageService();
    
    for (int i = 0; i < m_scripts.size(); ++i) {
        if (m_scripts[i].path == path) {
            
            QList<ScriptModel*> scripts = storageService.getAll<ScriptModel>();
            for (ScriptModel* script : scripts) {
                if (script->path == path) {
                    
                    beginRemoveRows(QModelIndex(), i, i);
                    m_scripts.removeAt(i);
                    endRemoveRows();
                    
                    beginInsertRows(QModelIndex(), i, i);
                    addScript(*script);
                    endInsertRows();
                    break;
                }
            }
            break;
        }
    }
}

void ScriptViewDataModel::updateScriptRunningState(const QString& path, bool isRunning) {
    
    for (int i = 0; i < m_scripts.size(); ++i) {
        if (m_scripts[i].path == path && m_scripts[i].data) {
            ScriptModel* script = const_cast<ScriptModel*>(m_scripts[i].data);
            script->isRunning = isRunning;
            
            emit script->isRunningChanged();
            
            QModelIndex idx = index(i);
            emit dataChanged(idx, idx);
            break;
        }
    }
}
