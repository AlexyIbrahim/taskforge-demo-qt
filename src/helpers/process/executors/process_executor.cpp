#include "process_executor.h"
#include "src/models/script_model.h"
#include "src/models/script_parameter.h"
#include <QFileInfo>
#include <QDir>
#include <QDebug>
#include <QRegularExpression>
#include <algorithm>
#include "src/core/utils/logger.h"

#ifdef Q_OS_UNIX
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <termios.h>
#ifdef Q_OS_MACOS
#include <util.h>  
#else
#include <pty.h>   
#endif
#include <errno.h>
#include <cstring>
#endif

#ifdef Q_OS_WIN
#include <windows.h>
#include <io.h>
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#define ENABLE_VIRTUAL_TERMINAL_INPUT 0x0200


typedef HRESULT (WINAPI *CreatePseudoConsolePtr)(
    COORD size, HANDLE hInput, HANDLE hOutput, DWORD dwFlags, HPCON* phPC);
typedef HRESULT (WINAPI *ResizePseudoConsolePtr)(HPCON hPC, COORD size);
typedef void (WINAPI *ClosePseudoConsolePtr)(HPCON hPC);

static CreatePseudoConsolePtr pCreatePseudoConsole = nullptr;
static ResizePseudoConsolePtr pResizePseudoConsole = nullptr;
static ClosePseudoConsolePtr pClosePseudoConsole = nullptr;
static bool conPtyFunctionsLoaded = false;
#endif

ProcessExecutor::ProcessExecutor(QObject *parent)
    : QObject{parent}
    , m_isRunning(false)
    , m_usePty(false)
    , m_process(nullptr)
    , m_killTimer(nullptr)
    , m_killTimeout(5000)
    , m_masterFd(-1)
    , m_slaveFd(-1)
    , m_readNotifier(nullptr)
#ifdef Q_OS_WIN
    , m_hPseudoConsoleIn(nullptr)
    , m_hPseudoConsoleOut(nullptr)
    , m_hpc(nullptr)
    , m_hPipeIn(nullptr)
    , m_hPipeOut(nullptr)
    , m_winReadNotifier(nullptr)
#endif
{
    m_process = new QProcess(this);
    m_killTimer = new QTimer(this);
    m_killTimer->setSingleShot(true);
    m_killTimer->setInterval(m_killTimeout);
    
    setupProcessConnections();
}

ProcessExecutor::~ProcessExecutor()
{
    if (m_isRunning) {
        stop(false);
    }
    closePty();
#ifdef Q_OS_WIN
    closeConPty();
#endif
}

bool ProcessExecutor::validateScript(const ScriptModel* script) const
{
    if (!script) {
        return false;
    }
    
    if (script->scriptType == "internal") {
        
        if (script->scriptContent.isEmpty()) {
            return false;
        }
        return true;
    } else {
        
        QString scriptPath = getScriptPath(script);
        if (scriptPath.isEmpty()) {
            return false;
        }
        
        QFileInfo fileInfo(scriptPath);
        if (!fileInfo.exists()) {
            return false;
        }
        
        if (!fileInfo.isReadable()) {
            return false;
        }
        
        return true;
    }
}

QString ProcessExecutor::getScriptPath(const ScriptModel* script) const
{
    if (!script) {
        return QString();
    }
    
    if (script->scriptType == "internal") {
        
        
        return script->path; 
    } else {
        return script->path;
    }
}

QStringList ProcessExecutor::parseParameters(const QString& parameters) const
{
    if (parameters.isEmpty()) {
        return QStringList();
    }
    
    
    QStringList result;
    QString current;
    bool inQuotes = false;
    
    for (int i = 0; i < parameters.length(); ++i) {
        QChar c = parameters.at(i);
        
        if (c == '"' && (i == 0 || parameters.at(i-1) != '\\')) {
            inQuotes = !inQuotes;
        } else if (c == ' ' && !inQuotes) {
            if (!current.isEmpty()) {
                result.append(current);
                current.clear();
            }
        } else {
            current.append(c);
        }
    }
    
    if (!current.isEmpty()) {
        result.append(current);
    }
    
    return result;
}

QStringList ProcessExecutor::parseCommandLine(const QString& command) const
{
    return parseParameters(command);
}

bool ProcessExecutor::isExecutable(const QString& path) const
{
    QFileInfo fileInfo(path);
    return fileInfo.exists() && fileInfo.isFile() && fileInfo.isExecutable();
}

QString ProcessExecutor::findExecutable(const QString& name) const
{
    
    if (QFileInfo(name).isAbsolute()) {
        return isExecutable(name) ? name : QString();
    }
    
    
    QStringList searchPaths;
    searchPaths << "/usr/bin" << "/usr/local/bin" << "/bin" << "/opt/homebrew/bin";
    
    for (const QString& path : searchPaths) {
        QString fullPath = QDir(path).filePath(name);
        if (isExecutable(fullPath)) {
            return fullPath;
        }
    }
    
    
    QStringList pathEnv = QString::fromLocal8Bit(qgetenv("PATH")).split(':');
    for (const QString& path : pathEnv) {
        QString fullPath = QDir(path).filePath(name);
        if (isExecutable(fullPath)) {
            return fullPath;
        }
    }
    
    return QString();
}

QStringList ProcessExecutor::formatParameters(const QVariantList& paramDefs,
                                              const QVariantMap& paramValues,
                                              const QString& style) const
{
    if (paramDefs.isEmpty() || paramValues.isEmpty()) {
        return QStringList();
    }
    
    QStringList args;
    
    if (style == "positional") {
        
        QList<QVariantMap> paramMaps;
        for (const QVariant& param : paramDefs) {
            paramMaps.append(param.toMap());
        }
        
        std::sort(paramMaps.begin(), paramMaps.end(), 
            [](const QVariantMap& a, const QVariantMap& b) {
                return a.value("position").toInt() < b.value("position").toInt();
            });
        
        for (const QVariantMap& param : paramMaps) {
            QString paramName = param.value("name").toString();
            if (paramValues.contains(paramName)) {
                args.append(paramValues[paramName].toString());
            }
        }
    }
    else if (style == "named") {
        
        for (const QVariant& paramVariant : paramDefs) {
            QVariantMap param = paramVariant.toMap();
            QString paramName = param.value("name").toString();
            QString paramType = param.value("type").toString();
            
            if (paramValues.contains(paramName)) {
                args.append(QString("--%1").arg(paramName));
                if (paramType == "bool") {
                    
                    args.append(paramValues[paramName].toBool() ? "true" : "false");
                } else {
                    
                    args.append(paramValues[paramName].toString());
                }
            }
        }
    }
    else if (style == "ansible") {
        
        for (const QVariant& paramVariant : paramDefs) {
            QVariantMap param = paramVariant.toMap();
            QString paramName = param.value("name").toString();
            
            if (paramValues.contains(paramName)) {
                args.append("-e");
                args.append(QString("%1=%2").arg(paramName, paramValues[paramName].toString()));
            }
        }
    }
    
    return args;
}

QString ProcessExecutor::injectParametersIntoCommand(const QString& command,
                                                     const QVariantMap& paramValues) const
{
    QString result = command;
    
    
    for (auto it = paramValues.constBegin(); it != paramValues.constEnd(); ++it) {
        QString placeholder = QString("${%1}").arg(it.key());
        QString value = it.value().toString();
        result.replace(placeholder, value);
    }
    
    return result;
}

void ProcessExecutor::prepareCommand(const ScriptModel* script)
{
    if (!validateScript(script)) {
        qWarning() << "Script validation failed";
        return;
    }
    
    m_scriptPath = getScriptPath(script);
    
    
    QString interpreter = detectInterpreter(script);
    if (interpreter.isEmpty()) {
        qWarning() << "No suitable interpreter found";
        return;
    }
    
    m_executablePath = interpreter;
    m_arguments = buildCommand(script);
    
    qLog("ProcessExecutor") << "Command prepared:" << m_executablePath << m_arguments;
}

QString ProcessExecutor::getFullCommandString() const
{
    if (m_executablePath.isEmpty()) {
        return QString();
    }
    
    QStringList fullCommand;
    fullCommand << m_executablePath;
    
    
    for (const QString& arg : m_arguments) {
        if (arg.contains(' ') || arg.contains('\t')) {
            QString escapedArg = arg;
            escapedArg.replace("\"", "\\\"");
            fullCommand << QString("\"%1\"").arg(escapedArg);
        } else {
            fullCommand << arg;
        }
    }
    
    return fullCommand.join(" ");
}

void ProcessExecutor::start(const ScriptModel* script)
{
    if (!validateScript(script)) {
        qWarning() << "Script validation failed";
        return;
    }
    
    if (m_isRunning) {
        qWarning() << "Script is already running, stopping previous script first";
        stop(false);
    }
    
    
    prepareCommand(script);
    
    if (m_executablePath.isEmpty()) {
        emit errorReceived("Failed to prepare command");
        return;
    }
    
    
    if (m_usePty) {
#ifdef Q_OS_WIN
        if (!setupConPty()) {
            
            qLog("ProcessExecutor") << "ConPTY setup failed, using standard pipes";
            m_usePty = false;
        } else {
            
            
            
            qLog("ProcessExecutor") << "Starting with ConPTY";
        }
#else  
        if (!setupPty()) {
            emit errorReceived("Failed to create PTY");
            return;
        }
        
        
        char* slaveName = ttyname(m_slaveFd);
        if (slaveName) {
            qLog("ProcessExecutor") << "Slave PTY device:" << slaveName;
            
            
            m_process->setStandardInputFile(QString(slaveName));
            m_process->setStandardOutputFile(QString(slaveName));
            m_process->setStandardErrorFile(QString(slaveName));
            
            
            QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
            env.insert("TERM", "xterm-256color");
            env.insert("COLORTERM", "truecolor");
            m_process->setProcessEnvironment(env);
        } else {
            qWarning() << "Failed to get slave PTY device name";
            emit errorReceived("Failed to get PTY device name");
            closePty();
            return;
        }
#endif
    }
    
    m_isRunning = true;
    
    qLog("ProcessExecutor") << "Starting:" << m_executablePath << m_arguments << (m_usePty ? "(PTY mode)" : "(Pipe mode)");
    
    
    m_process->start(m_executablePath, m_arguments);
}

void ProcessExecutor::stop(bool graceful)
{
    if (!m_isRunning || !m_process) {
        return;
    }
    
    if (graceful) {
        qLog("ProcessExecutor") << "Stopping gracefully (SIGTERM)";
        m_process->terminate();
        connect(m_killTimer, &QTimer::timeout, this, &ProcessExecutor::onKillTimeout);
        m_killTimer->start();
    } else {
        qLog("ProcessExecutor") << "Force killing (SIGKILL)";
        m_process->kill();
        m_isRunning = false;
    }
}

void ProcessExecutor::setupProcessConnections()
{
    connect(m_process, &QProcess::started, this, &ProcessExecutor::onProcessStarted);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &ProcessExecutor::onProcessFinished);
    connect(m_process, &QProcess::errorOccurred, this, &ProcessExecutor::onProcessErrorOccurred);
    connect(m_process, &QProcess::readyReadStandardOutput, this, &ProcessExecutor::onReadyReadStandardOutput);
    connect(m_process, &QProcess::readyReadStandardError, this, &ProcessExecutor::onReadyReadStandardError);
}

void ProcessExecutor::cleanupProcess()
{
    if (m_killTimer->isActive()) {
        m_killTimer->stop();
        disconnect(m_killTimer, &QTimer::timeout, this, &ProcessExecutor::onKillTimeout);
    }
    closePty();
    m_isRunning = false;
}

void ProcessExecutor::onProcessStarted()
{
    qLog("ProcessExecutor") << "Process started";
    emit started();
}

void ProcessExecutor::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    qLog("ProcessExecutor") << "Process finished with exit code:" << exitCode;
    cleanupProcess();
    bool success = (exitCode == 0 && exitStatus == QProcess::NormalExit);
    emit finished(exitCode, success);
}

void ProcessExecutor::onProcessErrorOccurred(QProcess::ProcessError error)
{
    QMap<QProcess::ProcessError, QString> errorMessages = {
        {QProcess::FailedToStart, "The process failed to start"},
        {QProcess::Crashed, "The process crashed"},
        {QProcess::Timedout, "The process timed out"},
        {QProcess::ReadError, "An error occurred when reading from the process"},
        {QProcess::WriteError, "An error occurred when writing to the process"},
        {QProcess::UnknownError, "An unknown error occurred"}
    };
    
    QString message = errorMessages.value(error, QString("Process error: %1").arg(error));
    qLog("ProcessExecutor") << message;
    emit errorReceived(message);
    
    if (error == QProcess::FailedToStart) {
        cleanupProcess();
        emit finished(-1, false);
    }
}

void ProcessExecutor::onReadyReadStandardOutput()
{
    QByteArray data = m_process->readAllStandardOutput();
    QString output = QString::fromUtf8(data);
    if (!output.isEmpty()) {
        emit outputReceived(output);
    }
}

void ProcessExecutor::onReadyReadStandardError()
{
    QByteArray data = m_process->readAllStandardError();
    QString error = QString::fromUtf8(data);
    if (!error.isEmpty()) {
        emit errorReceived(error);
    }
}

void ProcessExecutor::onKillTimeout()
{
    qLog("ProcessExecutor") << "Graceful stop timeout, force killing";
    if (m_process && m_isRunning) {
        m_process->kill();
        m_isRunning = false;
    }
}

bool ProcessExecutor::setupPty()
{
#ifdef Q_OS_UNIX
    struct winsize ws;
    ws.ws_row = 24;  
    ws.ws_col = 80;
    ws.ws_xpixel = 0;
    ws.ws_ypixel = 0;
    
    
    if (openpty(&m_masterFd, &m_slaveFd, nullptr, nullptr, &ws) == -1) {
        qWarning() << "Failed to create PTY:" << strerror(errno);
        return false;
    }
    
    qLog("ProcessExecutor") << "PTY created successfully. Master FD:" << m_masterFd << "Slave FD:" << m_slaveFd;
    
    
    int flags = fcntl(m_masterFd, F_GETFL, 0);
    fcntl(m_masterFd, F_SETFL, flags | O_NONBLOCK);
    
    
    m_readNotifier = new QSocketNotifier(m_masterFd, QSocketNotifier::Read, this);
    connect(m_readNotifier, &QSocketNotifier::activated, this, &ProcessExecutor::onPtyReadyRead);
    
    return true;
#else
    qWarning() << "PTY not supported on this platform";
    return false;
#endif
}

void ProcessExecutor::closePty()
{
#ifdef Q_OS_UNIX
    if (m_readNotifier) {
        delete m_readNotifier;
        m_readNotifier = nullptr;
    }
    
    if (m_masterFd >= 0) {
        close(m_masterFd);
        m_masterFd = -1;
    }
    
    if (m_slaveFd >= 0) {
        close(m_slaveFd);
        m_slaveFd = -1;
    }
#endif
}

void ProcessExecutor::onPtyReadyRead()
{
#ifdef Q_OS_UNIX
    if (m_masterFd < 0) return;
    
    char buffer[4096];
    ssize_t n = read(m_masterFd, buffer, sizeof(buffer) - 1);
    
    if (n > 0) {
        buffer[n] = '\0';
        QString output = QString::fromUtf8(buffer, n);
        emit outputReceived(output);
    } else if (n == 0) {
        
        qLog("ProcessExecutor") << "PTY EOF received";
    } else if (errno != EAGAIN && errno != EWOULDBLOCK) {
        qWarning() << "PTY read error:" << strerror(errno);
    }
#endif
}

#ifdef Q_OS_WIN
bool ProcessExecutor::isConPtyAvailable() {
    if (conPtyFunctionsLoaded) {
        return pCreatePseudoConsole != nullptr;
    }
    
    HMODULE hKernel32 = GetModuleHandleW(L"kernel32.dll");
    if (!hKernel32) return false;
    
    pCreatePseudoConsole = (CreatePseudoConsolePtr)GetProcAddress(hKernel32, "CreatePseudoConsole");
    pResizePseudoConsole = (ResizePseudoConsolePtr)GetProcAddress(hKernel32, "ResizePseudoConsole");
    pClosePseudoConsole = (ClosePseudoConsolePtr)GetProcAddress(hKernel32, "ClosePseudoConsole");
    
    conPtyFunctionsLoaded = true;
    return pCreatePseudoConsole != nullptr;
}

bool ProcessExecutor::setupConPty() {
    if (!isConPtyAvailable()) {
        qLog("ProcessExecutor") << "ConPTY not available on this Windows version";
        qLog("ProcessExecutor") << "Interactive scripts require Windows 10 build 1809 or later";
        qLog("ProcessExecutor") << "Falling back to standard pipes (no interactive input)";
        m_usePty = false;
        return false;
    }
    
    
    HANDLE hPipeInRead, hPipeOutWrite;
    SECURITY_ATTRIBUTES sa = {sizeof(SECURITY_ATTRIBUTES), NULL, TRUE};
    
    if (!CreatePipe(&hPipeInRead, (HANDLE*)&m_hPipeIn, &sa, 0)) {
        qWarning() << "Failed to create input pipe";
        return false;
    }
    
    if (!CreatePipe((HANDLE*)&m_hPipeOut, &hPipeOutWrite, &sa, 0)) {
        CloseHandle(hPipeInRead);
        CloseHandle((HANDLE)m_hPipeIn);
        qWarning() << "Failed to create output pipe";
        return false;
    }
    
    
    SetHandleInformation((HANDLE)m_hPipeIn, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation((HANDLE)m_hPipeOut, HANDLE_FLAG_INHERIT, 0);
    
    
    COORD consoleSize = {80, 24};
    HRESULT hr = pCreatePseudoConsole(consoleSize, hPipeInRead, hPipeOutWrite,
                                       0, (HPCON*)&m_hpc);
    
    CloseHandle(hPipeInRead);
    CloseHandle(hPipeOutWrite);
    
    if (FAILED(hr)) {
        qWarning() << "CreatePseudoConsole failed:" << hr;
        CloseHandle((HANDLE)m_hPipeIn);
        CloseHandle((HANDLE)m_hPipeOut);
        m_usePty = false;
        return false;
    }
    
    
    int fd = _open_osfhandle((intptr_t)m_hPipeOut, _O_RDONLY);
    if (fd != -1) {
        m_winReadNotifier = new QSocketNotifier(fd, QSocketNotifier::Read, this);
        connect(m_winReadNotifier, &QSocketNotifier::activated, 
                this, &ProcessExecutor::onConPtyReadyRead);
    }
    
    qLog("ProcessExecutor") << "ConPTY created successfully";
    return true;
}

void ProcessExecutor::closeConPty() {
    if (m_winReadNotifier) {
        delete m_winReadNotifier;
        m_winReadNotifier = nullptr;
    }
    
    if (m_hpc) {
        pClosePseudoConsole((HPCON)m_hpc);
        m_hpc = nullptr;
    }
    
    if (m_hPipeIn) {
        CloseHandle((HANDLE)m_hPipeIn);
        m_hPipeIn = nullptr;
    }
    
    if (m_hPipeOut) {
        CloseHandle((HANDLE)m_hPipeOut);
        m_hPipeOut = nullptr;
    }
}

void ProcessExecutor::onConPtyReadyRead() {
    char buffer[4096];
    DWORD bytesRead = 0;
    
    if (ReadFile((HANDLE)m_hPipeOut, buffer, sizeof(buffer) - 1, &bytesRead, NULL)) {
        if (bytesRead > 0) {
            buffer[bytesRead] = '\0';
            QString output = QString::fromUtf8(buffer, bytesRead);
            emit outputReceived(output);
        }
    }
}
#endif

int ProcessExecutor::getPtyMasterFd() const {
#ifdef Q_OS_WIN
    if (m_hPipeIn) {
        return _open_osfhandle((intptr_t)m_hPipeIn, _O_WRONLY);
    }
    return -1;
#else
    return m_masterFd;
#endif
}
