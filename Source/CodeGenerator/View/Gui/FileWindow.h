#pragma once

#include <CodeGenerator/Core/Generator/SystemGenerator.h>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTextDocument>
#include <QWidget>

namespace CodeGenerator::View::Gui
{

    /** Own window that shows one generated file, with search. */
    class FileWindow : public QWidget
    {
        Q_OBJECT
    public:
        /** @param info when and from what the file was generated. */
        FileWindow(const Core::Generator::GeneratedFile & file, const QString & info);
    private:
        QLabel * _searchResultLabel;
        QLineEdit * _searchEdit;
        QPlainTextEdit * _textEdit;

        /** Selects the next hit, starts again at the other end of the file if there is none. */
        void search(QTextDocument::FindFlags flags);
        /** Searches from the beginning of the current hit, so typing does not skip it. */
        void searchFromSelection();
        /** */
        void setUpShortcuts();
    };

}
