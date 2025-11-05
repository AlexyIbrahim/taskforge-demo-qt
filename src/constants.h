#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <QObject>

class Constants : public QObject
{
    Q_OBJECT

    
    Q_PROPERTY(int defaultFontSize MEMBER defaultFontSize CONSTANT)
    Q_PROPERTY(int smallFontSize MEMBER smallFontSize CONSTANT)
    Q_PROPERTY(int largeFontSize MEMBER largeFontSize CONSTANT)
    Q_PROPERTY(int defaultFontWeight MEMBER defaultFontWeight CONSTANT)

    Q_PROPERTY(int padding MEMBER padding CONSTANT)
    Q_PROPERTY(int spacing MEMBER spacing CONSTANT)
    Q_PROPERTY(int interItemSpacing MEMBER interItemSpacing CONSTANT)
    Q_PROPERTY(QString emptyScriptText MEMBER emptyScriptText CONSTANT)
    Q_PROPERTY(QString placeholderColor MEMBER placeholderColor CONSTANT)
    Q_PROPERTY(QString defaultTextColor MEMBER defaultTextColor CONSTANT)
    Q_PROPERTY(int radius MEMBER radius CONSTANT)
    Q_PROPERTY(int defaultMargin MEMBER defaultMargin CONSTANT)
    Q_PROPERTY(QString selectedTextColor MEMBER selectedTextColor CONSTANT)
    Q_PROPERTY(QString selectionColor MEMBER selectionColor CONSTANT)
    Q_PROPERTY(QString faintTextColor MEMBER faintTextColor CONSTANT)
public:
    explicit Constants(QObject *parent = nullptr);
private:
    
    const int defaultFontSize = 13;
    const int smallFontSize = defaultFontSize - 2;
    const int largeFontSize = defaultFontSize + 2;
    const int defaultFontWeight = 400;

    const int padding = 8;
    const int spacing = 8;
    const int interItemSpacing = 8;
    const QString emptyScriptText = "# Your script here";
    const QString placeholderColor = "darkgrey";
    const QString defaultTextColor = "black";
    const int radius = 8;
    const int defaultMargin = 8;
    const QString selectedTextColor = "black";
    const QString selectionColor ="lightsteelblue";
    const QString faintTextColor ="#2C2C2C";
};

#endif 
