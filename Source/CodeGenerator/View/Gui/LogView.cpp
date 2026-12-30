#include <CodeGenerator/View/Gui/LogView.h>
#include <CodeGenerator/View/Gui/Theme.h>
#include <QClipboard>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QScrollBar>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QVBoxLayout>
#include <algorithm>

using namespace std;

namespace CodeGenerator::View::Gui
{
	LogView::LogView(QWidget * parent)
		: QFrame(parent)
		, _errorLabel(new QLabel())
		, _filterButton(new QPushButton("Only warnings and errors"))
		, _messages()
		, _textEdit(new QPlainTextEdit())
		, _warningLabel(new QLabel())
	{
		const int tabSize = 4;
		this->setProperty("card", true);
		QLabel * titleLabel = new QLabel("Log");
		titleLabel->setProperty("role", "heading");
		this->_warningLabel->setProperty("badge", "warning");
		this->_errorLabel->setProperty("badge", "error");
		this->_filterButton->setObjectName("filterButton");
		this->_filterButton->setCheckable(true);
		QPushButton * copyButton = new QPushButton("Copy");
		QHBoxLayout * headerLayout = new QHBoxLayout();
		headerLayout->addWidget(titleLabel);
		headerLayout->addWidget(this->_errorLabel, 0, Qt::AlignVCenter);
		headerLayout->addWidget(this->_warningLabel, 0, Qt::AlignVCenter);
		headerLayout->addStretch();
		headerLayout->addWidget(this->_filterButton);
		headerLayout->addWidget(copyButton);

		this->_textEdit->setObjectName("logTextEdit");
		this->_textEdit->setReadOnly(true);
		this->_textEdit->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
		this->_textEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
		this->_textEdit->setFont(Theme::codeFont());
		this->_textEdit->setTabStopDistance(tabSize * QFontMetricsF(Theme::codeFont()).horizontalAdvance(' '));
		QVBoxLayout * layout = new QVBoxLayout(this);
		layout->addLayout(headerLayout);
		layout->addWidget(this->_textEdit);

		this->connect(this->_filterButton, &QPushButton::toggled, this, &LogView::showMessages);
		this->connect(copyButton, &QPushButton::clicked, this, &LogView::copyToClipboard);
		this->updateCounters();
	}

	void LogView::addMessage(LogLevel level, const QString & message)
	{
		this->_messages.push_back({ level, message });
		this->showMessage(this->_messages.back());
		this->updateCounters();
	}

	void LogView::clear()
	{
		this->_messages.clear();
		this->_textEdit->clear();
		this->updateCounters();
	}

	void LogView::copyToClipboard() const
	{
		QString text;
		for (const Message & message : this->_messages)
		{
			text += message._text + "\n";
		}
		QGuiApplication::clipboard()->setText(text);
	}

	int LogView::count(LogLevel level) const
	{
		return static_cast<int>(count_if(this->_messages.cbegin(), this->_messages.cend(), [level](const Message & message)
		{
			return message._level == level;
		}));
	}

	void LogView::showMessage(const Message & message)
	{
		const bool isImportant = message._level == LogLevel::Warning || message._level == LogLevel::Error;
		if (isImportant || !this->_filterButton->isChecked())
		{
			// Only follow the log if the user has not scrolled up to read something.
			QScrollBar * scrollBar = this->_textEdit->verticalScrollBar();
			const bool followsLog = scrollBar->value() == scrollBar->maximum();
			QTextCharFormat prefixFormat;
			prefixFormat.setForeground(Theme::current().logColor(message._level));
			QTextCharFormat textFormat = prefixFormat;
			if (!isImportant)
			{
				textFormat.setForeground(Theme::current()._text);
			}
			qsizetype prefixSize = 0;
			if (message._level != LogLevel::Plain)
			{
				prefixSize = message._text.indexOf(']') + 1;
			}
			QTextCursor cursor(this->_textEdit->document());
			cursor.movePosition(QTextCursor::End);
			if (!this->_textEdit->document()->isEmpty())
			{
				cursor.insertBlock();
			}
			cursor.insertText(message._text.left(prefixSize), prefixFormat);
			cursor.insertText(message._text.mid(prefixSize), textFormat);
			if (followsLog)
			{
				scrollBar->setValue(scrollBar->maximum());
			}
		}
	}

	void LogView::showMessages()
	{
		this->_textEdit->clear();
		for (const Message & message : this->_messages)
		{
			this->showMessage(message);
		}
	}

	void LogView::updateCounters()
	{
		const int errorCount = this->count(LogLevel::Error);
		const int warningCount = this->warningCount();
		this->_errorLabel->setText("Errors: " + QString::number(errorCount));
		this->_errorLabel->setVisible(errorCount > 0);
		this->_warningLabel->setText("Warnings: " + QString::number(warningCount));
		this->_warningLabel->setVisible(warningCount > 0);
		// Only visible if no message is shown.
		QString placeholderText = "No warnings or errors";
		if (this->_messages.empty())
		{
			placeholderText = "The log appears here as soon as you generate.";
		}
		this->_textEdit->setPlaceholderText(placeholderText);
	}

	int LogView::warningCount() const
	{
		return this->count(LogLevel::Warning);
	}

}
