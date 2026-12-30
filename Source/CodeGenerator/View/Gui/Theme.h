#pragma once

#include <CodeGenerator/View/Gui/LogLevel.h>
#include <QApplication>
#include <QColor>
#include <QFont>
#include <QString>

namespace CodeGenerator::View::Gui
{

    /** Colors and style of the program in the colors of Estino, light or dark as set in the
     *  operating system when the program starts. */
    class Theme
    {
    public:
        QColor _accent;
        QColor _accentHover;
        QColor _accentSoft;
        QColor _accentText;
        QColor _background;
        QColor _border;
        QColor _error;
        QColor _quietText;
        QColor _success;
        QColor _surface;
        QColor _text;
        QColor _warning;

        /** Sets style, palette and font of the whole program. */
        void apply(QApplication & application) const;
        /** The theme of the program. */
        static const Theme & current();
        /** Font with fixed width for code and log. */
        static QFont codeFont();
        /** */
        QColor logColor(LogLevel level) const;
    private:
        static constexpr int CodeFontSize_pt = 10;
        static constexpr int FontSize_pt = 10;

        bool _isDark;

        explicit Theme(bool isDark);
        /** Style sheet with the colors of the theme. */
        QString styleSheet() const;
    };

}
