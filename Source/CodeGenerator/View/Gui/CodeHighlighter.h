#pragma once

#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <vector>

namespace CodeGenerator::View::Gui
{

    /** Language of a generated file. */
    enum class CodeLanguage
    {
        Cpp,
        Json
    };

    /** Colors source code and json. */
    class CodeHighlighter : public QSyntaxHighlighter
    {
        Q_OBJECT
    public:
        CodeHighlighter(CodeLanguage language, QTextDocument * document);
    protected:
        void highlightBlock(const QString & text) override;
    private:
        static constexpr int BlockStateComment = 1;
        static constexpr int BlockStateNormal = 0;

        QTextCharFormat _commentFormat;
        /** One pattern for everything, group n has the format n - 1. So nothing is colored
         *  inside of comments and strings. */
        QRegularExpression _expression;
        std::vector<QTextCharFormat> _formats;

        /** */
        static QTextCharFormat createFormat(const QColor & color);
        /** Colors the end of a comment that started in a line before.
         *  @return position after the comment. */
        qsizetype highlightOpenComment(const QString & text);
    };

}
