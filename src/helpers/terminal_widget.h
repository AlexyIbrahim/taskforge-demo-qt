#ifndef TERMINALWIDGET_H
#define TERMINALWIDGET_H

#include <QQuickPaintedItem>
#include <QProcess>
#include <QPainter>
#include <QFont>
#include <QTimer>
#include <QSocketNotifier>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>

class TerminalWidget : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QString colorScheme READ colorScheme WRITE setColorScheme NOTIFY colorSchemeChanged)
    Q_PROPERTY(int fontSize READ fontSize WRITE setFontSize NOTIFY fontSizeChanged)
    Q_PROPERTY(bool autoScroll READ autoScroll WRITE setAutoScroll NOTIFY autoScrollChanged)
    Q_PROPERTY(QString scriptPath READ scriptPath WRITE setScriptPath NOTIFY scriptPathChanged)
    Q_PROPERTY(int scrollOffset READ scrollOffset WRITE setScrollOffset NOTIFY scrollOffsetChanged)
    Q_PROPERTY(int lineCount READ lineCount NOTIFY lineCountChanged)
    Q_PROPERTY(int visibleLineCount READ visibleLineCount NOTIFY visibleLineCountChanged)
    
public:
    explicit TerminalWidget(QQuickItem *parent = nullptr);
    ~TerminalWidget() override;
    
    
    QString colorScheme() const { return m_colorScheme; }
    void setColorScheme(const QString& scheme);
    
    int fontSize() const { return m_fontSize; }
    void setFontSize(int size);
    
    bool autoScroll() const { return m_autoScroll; }
    void setAutoScroll(bool enabled);
    
    QString scriptPath() const { return m_scriptPath; }
    void setScriptPath(const QString& path);
    
    int scrollOffset() const { return m_scrollOffset; }
    void setScrollOffset(int offset);
    
    int lineCount() const { return m_lines.size(); }
    int visibleLineCount() const;
    
    
    Q_INVOKABLE void clear();
    Q_INVOKABLE void copyToClipboard();
    Q_INVOKABLE void sendText(const QString& text);
    Q_INVOKABLE void scrollToBottom();
    Q_INVOKABLE void displayOutput(const QString& text);
    Q_INVOKABLE void setProcessMasterFd(int masterFd);
    Q_INVOKABLE void loadLogsFromHistory(const QStringList& logs);
    
    void paint(QPainter *painter) override;
    
signals:
    void colorSchemeChanged();
    void fontSizeChanged();
    void autoScrollChanged();
    void scriptPathChanged();
    void scrollOffsetChanged();
    void lineCountChanged();
    void visibleLineCountChanged();
    
protected:
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    
private slots:
    void onCursorBlink();
    
private:
    
    int m_processMasterFd;
    
    
    QString m_outputBuffer;
    QStringList m_lines;
    int m_scrollOffset;
    int m_cursorLine;
    int m_cursorColumn;
    
    
    bool m_isSelecting;
    QPoint m_selectionStart;
    QPoint m_selectionEnd;
    int m_selectionStartLine;
    int m_selectionStartCol;
    int m_selectionEndLine;
    int m_selectionEndCol;
    
    
    QString m_colorScheme;
    int m_fontSize;
    bool m_autoScroll;
    QString m_scriptPath;
    QFont m_font;
    int m_lineHeight;
    int m_charWidth;
    int m_maxVisibleLines;
    
    
    QTimer* m_cursorBlinkTimer;
    bool m_cursorVisible;
    
    
    void processOutput(const QByteArray& data);
    void appendOutput(const QString& text);
    void updateMetrics();
    void ensureCursorVisible();
    QColor getColorForScheme(const QString& colorName) const;
    
    
    void posToLineCol(const QPointF& pos, int& line, int& col) const;
    QString getSelectedText() const;
};

#endif 
