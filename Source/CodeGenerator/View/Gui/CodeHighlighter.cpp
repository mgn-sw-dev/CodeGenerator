#include <CodeGenerator/View/Gui/CodeHighlighter.h>
#include <CodeGenerator/View/Gui/Theme.h>

using namespace std;

namespace CodeGenerator::View::Gui
{
	CodeHighlighter::CodeHighlighter(CodeLanguage language, QTextDocument * document)
		: QSyntaxHighlighter(document)
		, _commentFormat()
		, _expression()
		, _formats()
	{
		const Theme & theme = Theme::current();
		this->_commentFormat = CodeHighlighter::createFormat(theme._quietText);
		const QTextCharFormat keywordFormat = CodeHighlighter::createFormat(theme._accent);
		const QTextCharFormat numberFormat = CodeHighlighter::createFormat(theme._warning);
		const QTextCharFormat stringFormat = CodeHighlighter::createFormat(theme._success);
		const QString number = "(\\b0x[0-9A-Fa-f]+\\b|-?\\b\\d+(?:\\.\\d+)?(?:[eE][+-]?\\d+)?[fFuUlL]*\\b)";
		const QString text = "\"(?:[^\"\\\\]|\\\\.)*\"";
		switch (language)
		{
		case CodeLanguage::Cpp:
			this->_expression.setPattern("(//.*|/\\*(?:.*?\\*/|.*))"
				"|(" + text + "|(?<=include )<[^>]+>)"
				"|(^\\s*#\\s*\\w+|\\b(?:bool|char|class|const|constexpr|double|enum|false|float|inline|int|namespace|nullptr"
				"|private|protected|public|static|struct|true|u?int(?:8|16|32|64)_t|size_t|void)\\b)"
				"|" + number);
			this->_formats = { this->_commentFormat, stringFormat, keywordFormat, numberFormat };
			break;
		case CodeLanguage::Json:
			this->_expression.setPattern("(" + text + "(?=\\s*:)|\\b(?:true|false|null)\\b)"
				"|(" + text + ")"
				"|" + number);
			this->_formats = { keywordFormat, stringFormat, numberFormat };
			break;
		}
		this->_expression.optimize();
	}

	QTextCharFormat CodeHighlighter::createFormat(const QColor & color)
	{
		QTextCharFormat result;
		result.setForeground(color);
		return result;
	}

	void CodeHighlighter::highlightBlock(const QString & text)
	{
		this->setCurrentBlockState(CodeHighlighter::BlockStateNormal);
		const qsizetype start = this->highlightOpenComment(text);
		QRegularExpressionMatchIterator matches = this->_expression.globalMatch(text, start);
		while (matches.hasNext())
		{
			const QRegularExpressionMatch match = matches.next();
			// Only one group is captured, it is the last one.
			const QTextCharFormat & format = this->_formats.at(static_cast<size_t>(match.lastCapturedIndex() - 1));
			this->setFormat(static_cast<int>(match.capturedStart()), static_cast<int>(match.capturedLength()), format);
			const QString token = match.captured();
			if (token.startsWith("/*") && !token.endsWith("*/"))
			{
				this->setCurrentBlockState(CodeHighlighter::BlockStateComment);
			}
		}
	}

	qsizetype CodeHighlighter::highlightOpenComment(const QString & text)
	{
		const QString commentEnd = "*/";
		qsizetype result = 0;
		if (this->previousBlockState() == CodeHighlighter::BlockStateComment)
		{
			const qsizetype end = text.indexOf(commentEnd);
			if (end >= 0)
			{
				result = end + commentEnd.size();
			}
			else
			{
				result = text.size();
				this->setCurrentBlockState(CodeHighlighter::BlockStateComment);
			}
			this->setFormat(0, static_cast<int>(result), this->_commentFormat);
		}
		return result;
	}

}
