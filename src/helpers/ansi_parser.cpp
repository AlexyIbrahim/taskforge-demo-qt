#include "ansi_parser.h"
#include "src/core/utils/logger.h"
#include <QStringList>


const QRegularExpression AnsiParser::ANSI_PATTERN(R"(\x1b\[([0-9;]+)m)");


const QMap<int, QString> AnsiParser::FG_COLORS = AnsiParser::initFgColors();
const QMap<int, QString> AnsiParser::BG_COLORS = AnsiParser::initBgColors();

QMap<int, QString> AnsiParser::initFgColors()
{
    QMap<int, QString> colors;
    
    colors[30] = "#000000";  
    colors[31] = "#cd3131";  
    colors[32] = "#0dbc79";  
    colors[33] = "#e5e510";  
    colors[34] = "#2472c8";  
    colors[35] = "#bc3fbc";  
    colors[36] = "#11a8cd";  
    colors[37] = "#e5e5e5";  
    
    
    colors[90] = "#666666";  
    colors[91] = "#f14c4c";  
    colors[92] = "#23d18b";  
    colors[93] = "#f5f543";  
    colors[94] = "#3b8eea";  
    colors[95] = "#d670d6";  
    colors[96] = "#29b8db";  
    colors[97] = "#ffffff";  
    
    return colors;
}

QMap<int, QString> AnsiParser::initBgColors()
{
    QMap<int, QString> colors;
    
    colors[40] = "#000000";  
    colors[41] = "#cd3131";  
    colors[42] = "#0dbc79";  
    colors[43] = "#e5e510";  
    colors[44] = "#2472c8";  
    colors[45] = "#bc3fbc";  
    colors[46] = "#11a8cd";  
    colors[47] = "#e5e5e5";  
    
    
    colors[100] = "#666666"; 
    colors[101] = "#f14c4c"; 
    colors[102] = "#23d18b"; 
    colors[103] = "#f5f543"; 
    colors[104] = "#3b8eea"; 
    colors[105] = "#d670d6"; 
    colors[106] = "#29b8db"; 
    colors[107] = "#ffffff"; 
    
    return colors;
}

AnsiParser::AnsiParser()
    : m_isReversed(false)
{
}

QString AnsiParser::parseToHtml(const QString& text)
{
    if (text.isEmpty()) {
        return QString();
    }
    
    try {
        
        QString normalizedText = text;
        normalizedText.replace("\\033", "\x1b");
        normalizedText.replace("\033", "\x1b");
        
        
        if (!normalizedText.contains("\x1b[")) {
            return escapeHtml(text);
        }
        
        
        QStringList result;
        int lastPos = 0;
        m_currentStyles.clear();
        m_isReversed = false;
        
        QRegularExpressionMatchIterator it = ANSI_PATTERN.globalMatch(normalizedText);
        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            
            
            if (match.capturedStart() > lastPos) {
                QString textChunk = normalizedText.mid(lastPos, match.capturedStart() - lastPos);
                result.append(wrapWithStyles(textChunk));
            }
            
            
            QString codesStr = match.captured(1);
            applyAnsiCodes(codesStr);
            
            lastPos = match.capturedEnd();
        }
        
        
        if (lastPos < normalizedText.length()) {
            QString textChunk = normalizedText.mid(lastPos);
            result.append(wrapWithStyles(textChunk));
        }
        
        return result.join(QString());
        
    } catch (...) {
        
        qLog("AnsiParser") << "Parsing failed, falling back to plain text";
        return stripAnsiCodes(text);
    }
}

QString AnsiParser::stripAnsiCodes(const QString& text)
{
    if (text.isEmpty()) {
        return QString();
    }
    
    try {
        
        QString normalized = text;
        normalized.replace("\\033", "\x1b");
        normalized.replace("\033", "\x1b");
        
        
        QString stripped = normalized;
        stripped.remove(ANSI_PATTERN);
        
        return escapeHtml(stripped);
    } catch (...) {
        
        return text;
    }
}

void AnsiParser::applyAnsiCodes(const QString& codesStr)
{
    QStringList codeStrings = codesStr.split(';', Qt::SkipEmptyParts);
    
    for (const QString& codeStr : codeStrings) {
        bool ok;
        int code = codeStr.toInt(&ok);
        
        if (!ok) {
            
            continue;
        }
        
        if (code == 0) {
            
            m_currentStyles.clear();
            m_isReversed = false;
        } else if (code == 1) {
            
            m_currentStyles["font-weight"] = "bold";
        } else if (code == 2) {
            
            m_currentStyles["opacity"] = "0.6";
        } else if (code == 3) {
            
            m_currentStyles["font-style"] = "italic";
        } else if (code == 4) {
            
            m_currentStyles["text-decoration"] = "underline";
        } else if (code == 7) {
            
            m_isReversed = true;
        } else if (code == 22) {
            
            m_currentStyles.remove("font-weight");
            m_currentStyles.remove("opacity");
        } else if (code == 23) {
            
            m_currentStyles.remove("font-style");
        } else if (code == 24) {
            
            m_currentStyles.remove("text-decoration");
        } else if (code == 27) {
            
            m_isReversed = false;
        } else if (FG_COLORS.contains(code)) {
            
            m_currentStyles["color"] = FG_COLORS[code];
        } else if (BG_COLORS.contains(code)) {
            
            m_currentStyles["background-color"] = BG_COLORS[code];
        }
        
    }
}

QString AnsiParser::wrapWithStyles(const QString& text)
{
    if (text.isEmpty()) {
        return QString();
    }
    
    
    QString escapedText = escapeHtml(text);
    
    
    QMap<QString, QString> styles = m_currentStyles;
    if (m_isReversed) {
        QString fg = styles.value("color");
        QString bg = styles.value("background-color");
        
        if (!fg.isEmpty() || !bg.isEmpty()) {
            styles["color"] = !bg.isEmpty() ? bg : "#000000";
            styles["background-color"] = !fg.isEmpty() ? fg : "#ffffff";
        } else {
            
            styles["color"] = "#000000";
            styles["background-color"] = "#ffffff";
        }
    }
    
    
    if (styles.isEmpty()) {
        return escapedText;
    }
    
    
    QStringList styleList;
    for (auto it = styles.constBegin(); it != styles.constEnd(); ++it) {
        styleList.append(QString("%1: %2").arg(it.key(), it.value()));
    }
    QString styleStr = styleList.join("; ");
    
    return QString("<span style=\"%1\">%2</span>").arg(styleStr, escapedText);
}

QString AnsiParser::escapeHtml(const QString& text)
{
    QString result = text;
    result.replace("&", "&amp;");
    result.replace("<", "&lt;");
    result.replace(">", "&gt;");
    result.replace("\"", "&quot;");
    result.replace("'", "&#39;");
    return result;
}

