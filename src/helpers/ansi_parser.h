#ifndef ANSIPARSER_H
#define ANSIPARSER_H

#include <QString>
#include <QMap>
#include <QRegularExpression>


class AnsiParser
{
public:
    AnsiParser();
    
    
    QString parseToHtml(const QString& text);
    
    
    static QString stripAnsiCodes(const QString& text);
    
    
    static QString escapeHtml(const QString& text);

private:
    
    static const QRegularExpression ANSI_PATTERN;
    
    
    static const QMap<int, QString> FG_COLORS;
    
    
    static const QMap<int, QString> BG_COLORS;
    
    
    QMap<QString, QString> m_currentStyles;
    bool m_isReversed;
    
    
    void applyAnsiCodes(const QString& codesStr);
    
    
    QString wrapWithStyles(const QString& text);
    
    
    static QMap<int, QString> initFgColors();
    static QMap<int, QString> initBgColors();
};

#endif 

