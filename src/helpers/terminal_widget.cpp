#include "terminal_widget.h"
#include "src/core/utils/logger.h"
#include "src/helpers/ansi_parser.h"
#include <QClipboard>
#include <QGuiApplication>
#include <QFontMetrics>
#include <QTextDocument>
#include <QAbstractTextDocumentLayout>
#include <QRegularExpression>
#include <QDebug>


#ifdef Q_OS_UNIX
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <sys/ioctl.h>
#ifdef Q_OS_MACOS
#include <util.h>  
#else
#include <pty.h>   
#endif
#endif

#ifdef Q_OS_WIN
#include <windows.h>
#include <io.h>
#endif

TerminalWidget::TerminalWidget(QQuickItem *parent)
    : QQuickPaintedItem(parent)
    , m_processMasterFd(-1)
    , m_scrollOffset(0)
    , m_cursorLine(0)
    , m_cursorColumn(0)
    , m_isSelecting(false)
    , m_selectionStartLine(-1)
    , m_selectionStartCol(-1)
    , m_selectionEndLine(-1)
    , m_selectionEndCol(-1)
    , m_colorScheme("dark")
    , m_fontSize(12)
    , m_autoScroll(true)
    , m_lineHeight(16)
    , m_charWidth(8)
    , m_maxVisibleLines(100)
    , m_cursorBlinkTimer(nullptr)
    , m_cursorVisible(true)
{
    setAcceptedMouseButtons(Qt::AllButtons);
    setFlag(ItemHasContents, true);
    setFlag(ItemAcceptsInputMethod, true);
    setAcceptTouchEvents(false);
    setFiltersChildMouseEvents(false);
    setAcceptHoverEvents(true);
    
    
    setFocus(true);
    setActiveFocusOnTab(true);
    
    
    setFlag(ItemAcceptsDrops, false);
    
    
    m_font = QFont("Monospace", m_fontSize);
    m_font.setStyleHint(QFont::TypeWriter);
    m_font.setFixedPitch(true);
    
    updateMetrics();
    
    
    m_cursorBlinkTimer = new QTimer(this);
    m_cursorBlinkTimer->setInterval(500);
    connect(m_cursorBlinkTimer, &QTimer::timeout, this, &TerminalWidget::onCursorBlink);
    m_cursorBlinkTimer->start();
    
    qLog("TerminalWidget") << "PTY-based terminal widget initialized";
}

TerminalWidget::~TerminalWidget() {
    
    m_processMasterFd = -1;
}



















































































































































void TerminalWidget::processOutput(const QByteArray& data) {
    QString text = QString::fromUtf8(data);
    appendOutput(text);
    update();  
}

void TerminalWidget::appendOutput(const QString& text) {
    int oldLineCount = m_lines.size();
    
    
    static int bufferDebugCount = 0;
    if (bufferDebugCount < 3 && text.contains('\x1b') && text.contains('\n')) {
        qLog("TerminalWidget") << "BEFORE processing - m_outputBuffer:" << m_outputBuffer.left(50);
        bufferDebugCount++;
    }
    
    
    for (int i = 0; i < text.length(); ++i) {
        QChar ch = text[i];
        
        
        if (ch == '\r') {
            
            m_cursorColumn = 0;
            continue;
        } else if (ch == '\n') {
            
            if (!m_outputBuffer.isEmpty()) {
                
                static int lineDebugCount = 0;
                if (lineDebugCount < 3 && m_outputBuffer.contains('\x1b')) {
                    qLog("TerminalWidget") << "NEWLINE - Adding line with ANSI. Buffer length:" << m_outputBuffer.length() << "Content:" << m_outputBuffer;
                    lineDebugCount++;
                }
                m_lines.append(m_outputBuffer);
                m_outputBuffer.clear();
            } else {
                m_lines.append("");
            }
            m_cursorLine = m_lines.size();
            m_cursorColumn = 0;
            continue;
        } else if (ch == '\x08') {
            
            if (m_cursorColumn > 0) {
                m_cursorColumn--;
                
                if (m_cursorColumn < m_outputBuffer.length()) {
                    m_outputBuffer.remove(m_cursorColumn, 1);
                }
            }
            continue;
        } else if (ch == '\x1b') {
            
            if (i + 1 < text.length() && text[i + 1] == '[') {
                
                int j = i + 2;
                QString params;
                while (j < text.length() && (text[j].isDigit() || text[j] == ';')) {
                    params += text[j];
                    j++;
                }
                if (j < text.length()) {
                    QChar command = text[j];
                    
                    
                    if (command == 'H' || command == 'f') {
                        
                        QStringList parts = params.split(';');
                        int row = parts.isEmpty() || parts[0].isEmpty() ? 1 : parts[0].toInt();
                        int col = parts.size() < 2 || parts[1].isEmpty() ? 1 : parts[1].toInt();
                        m_cursorLine = qMax(0, row - 1);
                        m_cursorColumn = qMax(0, col - 1);
                        
                        i = j;
                        continue;
                    } else if (command == 'A') {
                        
                        int n = params.isEmpty() ? 1 : params.toInt();
                        m_cursorLine = qMax(0, m_cursorLine - n);
                        i = j;
                        continue;
                    } else if (command == 'B') {
                        
                        int n = params.isEmpty() ? 1 : params.toInt();
                        m_cursorLine += n;
                        i = j;
                        continue;
                    } else if (command == 'C') {
                        
                        int n = params.isEmpty() ? 1 : params.toInt();
                        m_cursorColumn += n;
                        i = j;
                        continue;
                    } else if (command == 'D') {
                        
                        int n = params.isEmpty() ? 1 : params.toInt();
                        m_cursorColumn = qMax(0, m_cursorColumn - n);
                        i = j;
                        continue;
                    } else if (command == 'K') {
                        
                        if (m_cursorColumn < m_outputBuffer.length()) {
                            m_outputBuffer = m_outputBuffer.left(m_cursorColumn);
                        }
                        i = j;
                        continue;
                    } else if (command == 'm') {
                        
                        
                        
                        QString ansiCode = text.mid(i, j - i + 1);
                        m_outputBuffer += ansiCode;
                        i = j;
                        continue;
                    }
                }
            }
            continue;
        }
        
        
        
        
        m_outputBuffer += ch;
        m_cursorColumn++;
    }
    
    
    while (m_lines.size() > m_maxVisibleLines * 2) {
        m_lines.removeFirst();
    }
    
    
    if (oldLineCount != m_lines.size()) {
        emit lineCountChanged();
    }
    
    if (m_autoScroll) {
        scrollToBottom();
    }
    
    
    qLog("TerminalWidget") << "After processing output - Cursor at line:" << m_cursorLine << "col:" << m_cursorColumn;
    if (!m_outputBuffer.isEmpty()) {
        qLog("TerminalWidget") << "  Output buffer:" << m_outputBuffer;
        qLog("TerminalWidget") << "  Stripped buffer:" << AnsiParser::stripAnsiCodes(m_outputBuffer);
    }
    
    
    update();
}




























void TerminalWidget::clear() {
    m_lines.clear();
    m_outputBuffer.clear();
    m_scrollOffset = 0;
    m_cursorLine = 0;
    m_cursorColumn = 0;
    emit lineCountChanged();
    emit scrollOffsetChanged();
    update();
}

void TerminalWidget::copyToClipboard() {
    QString allText = m_lines.join("\n");
    if (!m_outputBuffer.isEmpty()) {
        allText += "\n" + m_outputBuffer;
    }
    
    QClipboard* clipboard = QGuiApplication::clipboard();
    clipboard->setText(allText);
}

void TerminalWidget::sendText(const QString& text) {
#ifdef Q_OS_UNIX
    if (m_processMasterFd >= 0) {
        QByteArray data = text.toUtf8();
        ssize_t written = write(m_processMasterFd, data.constData(), data.size());
        if (written < 0) {
            qWarning() << "Failed to write to PTY:" << strerror(errno);
        }
    } else {
        qLog("TerminalWidget") << "No process master FD set, cannot send input";
    }
#elif defined(Q_OS_WIN)
    if (m_processMasterFd >= 0) {
        
        HANDLE hPipe = (HANDLE)_get_osfhandle(m_processMasterFd);
        if (hPipe != INVALID_HANDLE_VALUE) {
            QByteArray data = text.toUtf8();
            DWORD bytesWritten = 0;
            if (!WriteFile(hPipe, data.constData(), data.size(), &bytesWritten, NULL)) {
                qWarning() << "Failed to write to ConPTY:" << GetLastError();
            }
        }
    } else {
        qLog("TerminalWidget") << "No process pipe set, cannot send input";
    }
#endif
}

void TerminalWidget::scrollToBottom() {
    int totalLines = m_lines.size() + (m_outputBuffer.isEmpty() ? 0 : 1);
    int visibleLines = visibleLineCount();
    m_scrollOffset = qMax(0, totalLines - visibleLines);
    update();
}

void TerminalWidget::displayOutput(const QString& text) {
    processOutput(text.toUtf8());
    update();
}

void TerminalWidget::setProcessMasterFd(int masterFd) {
    m_processMasterFd = masterFd;
    qLog("TerminalWidget") << "Process master FD set to:" << masterFd;
}

void TerminalWidget::loadLogsFromHistory(const QStringList& logs) {
    
    
    qLog("TerminalWidget") << "Loading" << logs.size() << "lines from history";
    
    
    m_lines.clear();
    m_outputBuffer.clear();
    
    
    for (const QString& line : logs) {
        m_lines.append(line);
    }
    
    
    m_scrollOffset = qMax(0, m_lines.size() - visibleLineCount());
    m_cursorLine = m_lines.size();
    m_cursorColumn = 0;
    
    emit lineCountChanged();
    emit scrollOffsetChanged();
    update();
    
    qLog("TerminalWidget") << "Loaded" << m_lines.size() << "lines, scrollOffset:" << m_scrollOffset;
}

void TerminalWidget::setColorScheme(const QString& scheme) {
    if (m_colorScheme != scheme) {
        m_colorScheme = scheme;
        emit colorSchemeChanged();
        update();
    }
}

void TerminalWidget::setFontSize(int size) {
    if (m_fontSize != size) {
        m_fontSize = size;
        m_font.setPointSize(size);
        updateMetrics();
        emit fontSizeChanged();
        update();
    }
}

void TerminalWidget::setAutoScroll(bool enabled) {
    if (m_autoScroll != enabled) {
        m_autoScroll = enabled;
        emit autoScrollChanged();
    }
}

void TerminalWidget::setScriptPath(const QString& path) {
    if (m_scriptPath != path) {
        m_scriptPath = path;
        emit scriptPathChanged();
    }
}

void TerminalWidget::setScrollOffset(int offset) {
    int maxScroll = qMax(0, m_lines.size() - visibleLineCount());
    int newOffset = qBound(0, offset, maxScroll);
    
    if (m_scrollOffset != newOffset) {
        m_scrollOffset = newOffset;
        
        
        if (newOffset < maxScroll) {
            m_autoScroll = false;
            emit autoScrollChanged();
        }
        
        emit scrollOffsetChanged();
        update();
    }
}

void TerminalWidget::paint(QPainter *painter) {
    QColor bgColor = m_colorScheme == "dark" ? QColor(30, 30, 30) : QColor(255, 255, 255);
    QColor fgColor = m_colorScheme == "dark" ? QColor(200, 200, 200) : QColor(0, 0, 0);
    QColor selectionBg = m_colorScheme == "dark" ? QColor(70, 130, 180, 100) : QColor(173, 216, 230, 150);
    
    painter->fillRect(boundingRect(), bgColor);
    painter->setFont(m_font);
    
    
    if (m_selectionStartLine >= 0 && m_selectionEndLine >= 0) {
        int startLine = qMin(m_selectionStartLine, m_selectionEndLine);
        int endLine = qMax(m_selectionStartLine, m_selectionEndLine);
        int startCol = (m_selectionStartLine <= m_selectionEndLine) ? m_selectionStartCol : m_selectionEndCol;
        int endCol = (m_selectionStartLine <= m_selectionEndLine) ? m_selectionEndCol : m_selectionStartCol;
        
        if (startLine == endLine && startCol > endCol) {
            qSwap(startCol, endCol);
        }
        
        painter->save();
        painter->setPen(Qt::NoPen);
        painter->setBrush(selectionBg);
        
        for (int line = startLine; line <= endLine; ++line) {
            if (line < m_scrollOffset || line >= m_scrollOffset + visibleLineCount()) {
                continue; 
            }
            
            int visualLine = line - m_scrollOffset;
            qreal y = visualLine * m_lineHeight + 5;
            
            if (line == startLine && line == endLine) {
                
                qreal x1 = startCol * m_charWidth + 5;
                qreal x2 = endCol * m_charWidth + 5;
                painter->drawRect(QRectF(x1, y, x2 - x1, m_lineHeight));
            } else if (line == startLine) {
                
                qreal x = startCol * m_charWidth + 5;
                painter->drawRect(QRectF(x, y, width() - x - 10, m_lineHeight));
            } else if (line == endLine) {
                
                qreal x = endCol * m_charWidth + 5;
                painter->drawRect(QRectF(5, y, x - 5, m_lineHeight));
            } else {
                
                painter->drawRect(QRectF(5, y, width() - 10, m_lineHeight));
            }
        }
        
        painter->restore();
    }
    
    
    painter->save();
    painter->setFont(m_font);
    
    
    auto drawColoredLine = [&](const QString& line, qreal y) {
        
        static int debugCount = 0;
        if (debugCount < 3 && line.contains('\x1b')) {
            qLog("TerminalWidget") << "drawColoredLine called with ANSI codes, line length:" << line.length() << "First 100 chars:" << line.left(100);
            debugCount++;
        }
        
        qreal x = 5;
        QColor currentColor = fgColor;
        bool bold = false;
        
        int i = 0;
        QString segment;
        
        while (i < line.length()) {
            if (line[i] == '\x1b' && i + 1 < line.length() && line[i + 1] == '[') {
                
                if (!segment.isEmpty()) {
                    painter->setPen(currentColor);
                    QFont font = m_font;
                    if (bold) font.setBold(true);
                    painter->setFont(font);
                    painter->drawText(QPointF(x, y + m_lineHeight - 4), segment);
                    x += painter->fontMetrics().horizontalAdvance(segment);
                    segment.clear();
                }
                
                
                int j = i + 2;
                QString params;
                while (j < line.length() && (line[j].isDigit() || line[j] == ';')) {
                    params += line[j];
                    j++;
                }
                
                if (j < line.length() && line[j] == 'm') {
                    
                    QStringList codes = params.split(';', Qt::SkipEmptyParts);
                    for (const QString& code : codes) {
                        int colorCode = code.toInt();
                        if (colorCode == 0) {
                            
                            currentColor = fgColor;
                            bold = false;
                        } else if (colorCode == 1) {
                            bold = true;
                        } else if (colorCode >= 30 && colorCode <= 37) {
                            
                            static const QColor colors[] = {
                                QColor(0, 0, 0),       
                                QColor(205, 49, 49),   
                                QColor(13, 188, 121),  
                                QColor(229, 229, 16),  
                                QColor(36, 114, 200),  
                                QColor(188, 63, 188),  
                                QColor(17, 168, 205),  
                                QColor(229, 229, 229)  
                            };
                            currentColor = colors[colorCode - 30];
                        } else if (colorCode >= 90 && colorCode <= 97) {
                            
                            static const QColor brightColors[] = {
                                QColor(102, 102, 102), 
                                QColor(241, 76, 76),   
                                QColor(35, 209, 139),  
                                QColor(245, 245, 67),  
                                QColor(59, 142, 234),  
                                QColor(214, 112, 214), 
                                QColor(41, 184, 219),  
                                QColor(255, 255, 255)  
                            };
                            currentColor = brightColors[colorCode - 90];
                        }
                    }
                }
                
                i = j + 1;
            } else {
                segment += line[i];
                i++;
            }
        }
        
        
        if (!segment.isEmpty()) {
            painter->setPen(currentColor);
            QFont font = m_font;
            if (bold) font.setBold(true);
            painter->setFont(font);
            painter->drawText(QPointF(x, y + m_lineHeight - 4), segment);
        }
    };
    
    int visibleLines = visibleLineCount();
    int startLine = m_scrollOffset;
    int endLine = qMin(startLine + visibleLines, m_lines.size());
    
    qreal y = 5;
    
    
    for (int i = startLine; i < endLine; ++i) {
        drawColoredLine(m_lines[i], y);
        y += m_lineHeight;
    }
    
    
    if (!m_outputBuffer.isEmpty()) {
        drawColoredLine(m_outputBuffer, y);
    }
    
    painter->restore();
    
    
    if (m_processMasterFd >= 0 && hasFocus() && m_cursorVisible) {
        int cursorVisualLine = m_cursorLine - m_scrollOffset;
        
        
        if (cursorVisualLine >= 0 && cursorVisualLine < visibleLines) {
            
            qreal cursorX = 5;  
            
            
            QString lineText;
            if (m_cursorLine < m_lines.size()) {
                lineText = m_lines[m_cursorLine];
            } else {
                lineText = m_outputBuffer;
            }
            
            
            
            int charCount = 0;
            QFontMetrics fm(painter->font());
            for (int i = 0; i < lineText.length() && charCount < m_cursorColumn; ++i) {
                if (lineText[i] == '\x1b' && i + 1 < lineText.length() && lineText[i + 1] == '[') {
                    
                    int j = i + 2;
                    while (j < lineText.length() && (lineText[j].isDigit() || lineText[j] == ';')) {
                        j++;
                    }
                    if (j < lineText.length() && lineText[j] == 'm') {
                        i = j;  
                        continue;  
                    }
                }
                
                
                QString charStr = QString(lineText[i]);
                cursorX += fm.horizontalAdvance(charStr);
                charCount++;  
            }
            
            qreal cursorY = cursorVisualLine * m_lineHeight + 5;
            
            
            painter->save();
            painter->setPen(Qt::NoPen);
            
            
            QColor cursorColor = m_colorScheme == "dark" ? QColor(200, 200, 200, 180) : QColor(0, 0, 0, 180);
            painter->setBrush(cursorColor);
            
            
            painter->drawRect(QRectF(cursorX, cursorY, m_charWidth, m_lineHeight));
            
            painter->restore();
        }
    }
}

void TerminalWidget::onCursorBlink() {
    
    m_cursorVisible = !m_cursorVisible;
    update();  
}

void TerminalWidget::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) {
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    
    
    int oldVisibleLines = qMax(1, static_cast<int>(oldGeometry.height() / m_lineHeight));
    
    updateMetrics();
    
    
    int newVisibleLines = visibleLineCount();
    if (oldVisibleLines != newVisibleLines) {
        emit visibleLineCountChanged();
    }
    
#ifdef Q_OS_UNIX
    
    if (m_processMasterFd >= 0) {
        struct winsize ws;
        ws.ws_row = visibleLineCount();
        ws.ws_col = qMax(1, static_cast<int>((newGeometry.width() - 10) / m_charWidth));  
        ws.ws_xpixel = newGeometry.width();
        ws.ws_ypixel = newGeometry.height();
        
        if (ioctl(m_processMasterFd, TIOCSWINSZ, &ws) == 0) {
            qLog("TerminalWidget") << "Updated terminal size: rows=" << ws.ws_row << "cols=" << ws.ws_col;
        }
    }
#endif
}

void TerminalWidget::keyPressEvent(QKeyEvent *event) {
    qLog("TerminalWidget") << "Key press event received:" << event->key() << "text:" << event->text();
    
    if (m_processMasterFd < 0) {
        qLog("TerminalWidget") << "No process FD set, ignoring key event";
        return;
    }
    
    QString text = event->text();
    
    
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        qLog("TerminalWidget") << "Sending Enter/Return";
        sendText("\n");
        event->accept();
    } else if (event->key() == Qt::Key_Backspace) {
        qLog("TerminalWidget") << "Sending Backspace";
        sendText("\x7f");  
        event->accept();
    } else if (event->key() == Qt::Key_Tab) {
        qLog("TerminalWidget") << "Sending Tab";
        sendText("\t");
        event->accept();
    } else if (event->key() == Qt::Key_Escape) {
        qLog("TerminalWidget") << "Sending Escape";
        sendText("\x1b");
        event->accept();
    }
    
    else if (event->key() == Qt::Key_Up) {
        qLog("TerminalWidget") << "Sending Up Arrow";
        sendText("\x1b[A");
        event->accept();
    } else if (event->key() == Qt::Key_Down) {
        qLog("TerminalWidget") << "Sending Down Arrow";
        sendText("\x1b[B");
        event->accept();
    } else if (event->key() == Qt::Key_Right) {
        qLog("TerminalWidget") << "Sending Right Arrow";
        sendText("\x1b[C");
        event->accept();
    } else if (event->key() == Qt::Key_Left) {
        qLog("TerminalWidget") << "Sending Left Arrow";
        sendText("\x1b[D");
        event->accept();
    } else if (event->key() == Qt::Key_Home) {
        qLog("TerminalWidget") << "Sending Home";
        sendText("\x1b[H");
        event->accept();
    } else if (event->key() == Qt::Key_End) {
        qLog("TerminalWidget") << "Sending End";
        sendText("\x1b[F");
        event->accept();
    } else if (event->key() == Qt::Key_PageUp) {
        qLog("TerminalWidget") << "Sending Page Up";
        sendText("\x1b[5~");
        event->accept();
    } else if (event->key() == Qt::Key_PageDown) {
        qLog("TerminalWidget") << "Sending Page Down";
        sendText("\x1b[6~");
        event->accept();
    } else if (event->key() == Qt::Key_Delete) {
        qLog("TerminalWidget") << "Sending Delete";
        sendText("\x1b[3~");
        event->accept();
    } else if (event->modifiers() & Qt::ControlModifier) {
        
        if (event->key() == Qt::Key_A) {
            qLog("TerminalWidget") << "Sending Ctrl+A (beginning of line)";
            sendText("\x01");
            event->accept();
        } else if (event->key() == Qt::Key_C) {
            qLog("TerminalWidget") << "Sending Ctrl+C (interrupt)";
            sendText("\x03");
            event->accept();
        } else if (event->key() == Qt::Key_D) {
            qLog("TerminalWidget") << "Sending Ctrl+D (EOF)";
            sendText("\x04");
            event->accept();
        } else if (event->key() == Qt::Key_E) {
            qLog("TerminalWidget") << "Sending Ctrl+E (end of line)";
            sendText("\x05");
            event->accept();
        } else if (event->key() == Qt::Key_K) {
            qLog("TerminalWidget") << "Sending Ctrl+K (kill line)";
            sendText("\x0b");
            event->accept();
        } else if (event->key() == Qt::Key_L) {
            qLog("TerminalWidget") << "Sending Ctrl+L (clear screen)";
            sendText("\x0c");
            event->accept();
        } else if (event->key() == Qt::Key_R) {
            qLog("TerminalWidget") << "Sending Ctrl+R (reverse search)";
            sendText("\x12");
            event->accept();
        } else if (event->key() == Qt::Key_U) {
            qLog("TerminalWidget") << "Sending Ctrl+U (kill line backwards)";
            sendText("\x15");
            event->accept();
        } else if (event->key() == Qt::Key_W) {
            qLog("TerminalWidget") << "Sending Ctrl+W (kill word)";
            sendText("\x17");
            event->accept();
        } else if (event->key() == Qt::Key_Z) {
            qLog("TerminalWidget") << "Sending Ctrl+Z (suspend)";
            sendText("\x1a");
            event->accept();
        }
    } else if (!text.isEmpty()) {
        qLog("TerminalWidget") << "Sending text:" << text;
        sendText(text);
        event->accept();
    }
}

void TerminalWidget::mousePressEvent(QMouseEvent *event) {
    qLog("TerminalWidget") << "Mouse press at:" << event->pos();
    
    
    setFocus(true);
    forceActiveFocus();
    qLog("TerminalWidget") << "Terminal active focus requested. Has focus:" << hasFocus() << "Has active focus:" << hasActiveFocus();
    
    if (event->button() == Qt::LeftButton) {
        m_isSelecting = true;
        m_selectionStart = event->pos();
        posToLineCol(event->pos(), m_selectionStartLine, m_selectionStartCol);
        m_selectionEndLine = m_selectionStartLine;
        m_selectionEndCol = m_selectionStartCol;
        qLog("TerminalWidget") << "Selection started at line:" << m_selectionStartLine << "col:" << m_selectionStartCol;
        update();
        event->accept();  
        return;
    }
    
    QQuickPaintedItem::mousePressEvent(event);
}

void TerminalWidget::mouseMoveEvent(QMouseEvent *event) {
    if (m_isSelecting && (event->buttons() & Qt::LeftButton)) {
        m_selectionEnd = event->pos();
        posToLineCol(event->pos(), m_selectionEndLine, m_selectionEndCol);
        qLog("TerminalWidget") << "Selection updated to line:" << m_selectionEndLine << "col:" << m_selectionEndCol;
        update();
        event->accept();
        return;
    }
    
    QQuickPaintedItem::mouseMoveEvent(event);
}

void TerminalWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && m_isSelecting) {
        m_isSelecting = false;
        
        
        QString selectedText = getSelectedText();
        qLog("TerminalWidget") << "Selection finished. Text length:" << selectedText.length();
        if (!selectedText.isEmpty()) {
            QClipboard* clipboard = QGuiApplication::clipboard();
            clipboard->setText(selectedText);
            qLog("TerminalWidget") << "Copied to clipboard:" << selectedText.left(50);
        }
        event->accept();
        return;
    }
    
    QQuickPaintedItem::mouseReleaseEvent(event);
}

void TerminalWidget::wheelEvent(QWheelEvent *event) {
    
    if (event->angleDelta().y() != 0) {
        m_autoScroll = false;
        emit autoScrollChanged();
    }
    
    
    int delta = event->angleDelta().y() / 120; 
    m_scrollOffset = qMax(0, qMin(m_scrollOffset - (delta * 3), 
                                  qMax(0, m_lines.size() - visibleLineCount())));
    
    update();
    event->accept();
}

void TerminalWidget::updateMetrics() {
    QFontMetrics metrics(m_font);
    m_lineHeight = metrics.height();
    m_charWidth = metrics.horizontalAdvance('X');
}

int TerminalWidget::visibleLineCount() const {
    return qMax(1, static_cast<int>(height() / m_lineHeight));
}

void TerminalWidget::ensureCursorVisible() {
    
}

QColor TerminalWidget::getColorForScheme(const QString& colorName) const {
    
    return QColor(200, 200, 200);
}

void TerminalWidget::posToLineCol(const QPointF& pos, int& line, int& col) const {
    
    line = m_scrollOffset + static_cast<int>(pos.y() / m_lineHeight);
    col = static_cast<int>(pos.x() / m_charWidth);
    
    
    line = qBound(0, line, m_lines.size() - 1);
    if (line >= 0 && line < m_lines.size()) {
        col = qBound(0, col, m_lines[line].length());
    } else {
        col = 0;
    }
}

QString TerminalWidget::getSelectedText() const {
    if (m_selectionStartLine < 0 || m_selectionEndLine < 0) {
        return QString();
    }
    
    
    int startLine = qMin(m_selectionStartLine, m_selectionEndLine);
    int endLine = qMax(m_selectionStartLine, m_selectionEndLine);
    int startCol = (m_selectionStartLine <= m_selectionEndLine) ? m_selectionStartCol : m_selectionEndCol;
    int endCol = (m_selectionStartLine <= m_selectionEndLine) ? m_selectionEndCol : m_selectionStartCol;
    
    
    if (startLine == endLine && startCol > endCol) {
        qSwap(startCol, endCol);
    }
    
    QString result;
    
    for (int line = startLine; line <= endLine && line < m_lines.size(); ++line) {
        const QString& lineText = m_lines[line];
        
        if (line == startLine && line == endLine) {
            
            int start = qBound(0, startCol, lineText.length());
            int len = qBound(0, endCol - startCol, lineText.length() - start);
            result = lineText.mid(start, len);
        } else if (line == startLine) {
            
            int start = qBound(0, startCol, lineText.length());
            result = lineText.mid(start);
        } else if (line == endLine) {
            
            if (!result.isEmpty()) result += "\n";
            int len = qBound(0, endCol, lineText.length());
            result += lineText.left(len);
        } else {
            
            if (!result.isEmpty()) result += "\n";
            result += lineText;
        }
    }
    
    return result;
}
