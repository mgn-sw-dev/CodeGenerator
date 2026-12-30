#pragma once

#include <CodeGenerator/View/Gui/LogLevel.h>
#include <QFrame>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QString>
#include <vector>

namespace CodeGenerator::View::Gui
{

    /** Shows the log in colors and counts warnings and errors. */
    class LogView : public QFrame
    {
        Q_OBJECT
    public:
        explicit LogView(QWidget * parent = nullptr);
        /** */
        void addMessage(LogLevel level, const QString & message);
        /** */
        void clear();
        /** */
        int warningCount() const;
    private:
        /** */
        struct Message
        {
            LogLevel _level;
            QString _text;
        };

        QLabel * _errorLabel;
        QPushButton * _filterButton;
        std::vector<Message> _messages;
        QPlainTextEdit * _textEdit;
        QLabel * _warningLabel;

        /** */
        int count(LogLevel level) const;
        /** */
        void copyToClipboard() const;
        /** Appends the message to the text, if the filter lets it through. */
        void showMessage(const Message & message);
        /** Shows all messages again, needed if the filter changes. */
        void showMessages();
        /** */
        void updateCounters();
    };

}
