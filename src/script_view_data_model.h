#ifndef SCRIPTVIEWDATAMODEL_H
#define SCRIPTVIEWDATAMODEL_H

#include "src/models/script_model.h"
#include <QObject>
#include <QAbstractListModel>

class ScriptViewDataModel : public QAbstractListModel
{
    Q_OBJECT
public:
    explicit ScriptViewDataModel(QObject *parent = nullptr);

    enum Roles {
        ScriptPathRole = Qt::UserRole + 1,
        ScriptLanguageRole,
        ScriptTitleRole,
        ScriptExtensionRole,
        ScriptExtensionLanguageRole,
        ScriptLocationRole,
        ScriptModelRole,
    };

    
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    
    void addScript(const ScriptModel &scriptModel);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void reloadData();
    
    
    Q_INVOKABLE QStringList getSections() const;
    Q_INVOKABLE QVariantList getScriptsForSection(const QString& section) const;
    Q_INVOKABLE void setSectionExpanded(const QString& section, bool expanded);
    Q_INVOKABLE bool isSectionExpanded(const QString& section) const;
    Q_INVOKABLE void setSearchFilter(const QString& searchText);
    Q_INVOKABLE void refreshScript(const QString& path);
    Q_INVOKABLE void updateScriptRunningState(const QString& path, bool isRunning);
    
private:
    struct ScriptData {
        
        const ScriptModel *data;
        QString path;
        QString language;
        QString title;
        QString extension;
        QString extensionLanguage;
        QString location;
    };

    QList<ScriptData> m_scripts;
    QString m_searchFilter;
};

#endif 
