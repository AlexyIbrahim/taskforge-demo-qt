#include "process_manager.h"

ProcessManager::ProcessManager(QObject *parent)
    : QObject(parent), m_process(new QProcess(this))
{
    m_process->setReadChannel(QProcess::StandardOutput);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    
    env.insert("LC_ALL", "en_US.UTF-8");

    
    QStringList additionalPaths = {
        "/opt/homebrew/bin",
    };
    QString newPath = env.value("PATH");
    for(const QString& path : additionalPaths) {
        newPath += ":" + path;
    }
    env.insert("PATH", newPath);

    
    
    
    
    

    
    m_process->setProcessEnvironment(env);
}
