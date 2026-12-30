#include <CodeGenerator/View/Gui/CodeHighlighter.h>
#include <CodeGenerator/View/Gui/FileWindow.h>
#include <CodeGenerator/View/Gui/Theme.h>
#include <QFontMetricsF>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QPushButton>
#include <QShortcut>
#include <QVBoxLayout>

using namespace CodeGenerator::Core::Generator;
using namespace std;

namespace CodeGenerator::View::Gui
{
	FileWindow::FileWindow(const GeneratedFile & file, const QString & info)
		: QWidget(nullptr, Qt::Window)
		, _searchResultLabel(new QLabel())
		, _searchEdit(new QLineEdit())
		, _textEdit(new QPlainTextEdit())
	{
		const int width = 1000;
		const int height = 750;
		const int searchWidth = 260;
		const int tabSize = 4;
		const QString name = QString::fromStdString(file._name);
		this->setAttribute(Qt::WA_DeleteOnClose);
		this->setWindowTitle(name + " - " + info);
		this->resize(width, height);

		QLabel * nameLabel = new QLabel(name);
		nameLabel->setProperty("role", "heading");
		QLabel * infoLabel = new QLabel(info);
		infoLabel->setProperty("role", "quiet");
		this->_searchResultLabel->setProperty("role", "quiet");
		this->_searchEdit->setObjectName("searchEdit");
		this->_searchEdit->setPlaceholderText("Search (Ctrl+F)");
		this->_searchEdit->setClearButtonEnabled(true);
		this->_searchEdit->setFixedWidth(searchWidth);
		QPushButton * previousButton = new QPushButton("Previous");
		QPushButton * nextButton = new QPushButton("Next");
		QHBoxLayout * headerLayout = new QHBoxLayout();
		headerLayout->addWidget(nameLabel);
		headerLayout->addWidget(infoLabel);
		headerLayout->addStretch();
		headerLayout->addWidget(this->_searchResultLabel);
		headerLayout->addWidget(this->_searchEdit);
		headerLayout->addWidget(previousButton);
		headerLayout->addWidget(nextButton);

		this->_textEdit->setReadOnly(true);
		this->_textEdit->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
		this->_textEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
		this->_textEdit->setFont(Theme::codeFont());
		this->_textEdit->setTabStopDistance(tabSize * QFontMetricsF(Theme::codeFont()).horizontalAdvance(' '));
		CodeLanguage language = CodeLanguage::Cpp;
		if (name.endsWith(".json"))
		{
			language = CodeLanguage::Json;
		}
		new CodeHighlighter(language, this->_textEdit->document());
		this->_textEdit->setPlainText(QString::fromStdString(file._content));
		QFrame * card = new QFrame();
		card->setProperty("card", true);
		QVBoxLayout * cardLayout = new QVBoxLayout(card);
		cardLayout->addWidget(this->_textEdit);

		QVBoxLayout * layout = new QVBoxLayout(this);
		layout->addLayout(headerLayout);
		layout->addWidget(card);
		this->_textEdit->setFocus();

		this->connect(this->_searchEdit, &QLineEdit::textChanged, this, &FileWindow::searchFromSelection);
		this->connect(this->_searchEdit, &QLineEdit::returnPressed, this, [this]()
		{
			this->search(QTextDocument::FindFlags());
		});
		this->connect(nextButton, &QPushButton::clicked, this, [this]()
		{
			this->search(QTextDocument::FindFlags());
		});
		this->connect(previousButton, &QPushButton::clicked, this, [this]()
		{
			this->search(QTextDocument::FindBackward);
		});
		this->setUpShortcuts();
	}

	void FileWindow::search(QTextDocument::FindFlags flags)
	{
		const QString text = this->_searchEdit->text();
		QString resultText;
		if (!text.isEmpty())
		{
			bool isFound = this->_textEdit->find(text, flags);
			if (!isFound)
			{
				const QTextCursor previousCursor = this->_textEdit->textCursor();
				QTextCursor::MoveOperation otherEnd = QTextCursor::Start;
				if (flags.testFlag(QTextDocument::FindBackward))
				{
					otherEnd = QTextCursor::End;
				}
				this->_textEdit->moveCursor(otherEnd);
				isFound = this->_textEdit->find(text, flags);
				if (!isFound)
				{
					this->_textEdit->setTextCursor(previousCursor);
				}
			}
			if (!isFound)
			{
				resultText = "Not found";
			}
		}
		this->_searchResultLabel->setText(resultText);
	}

	void FileWindow::searchFromSelection()
	{
		QTextCursor cursor = this->_textEdit->textCursor();
		cursor.setPosition(cursor.selectionStart());
		this->_textEdit->setTextCursor(cursor);
		this->search(QTextDocument::FindFlags());
	}

	void FileWindow::setUpShortcuts()
	{
		QShortcut * searchShortcut = new QShortcut(QKeySequence::Find, this);
		this->connect(searchShortcut, &QShortcut::activated, this, [this]()
		{
			this->_searchEdit->setFocus();
			this->_searchEdit->selectAll();
		});
		QShortcut * nextShortcut = new QShortcut(QKeySequence(Qt::Key_F3), this);
		this->connect(nextShortcut, &QShortcut::activated, this, [this]()
		{
			this->search(QTextDocument::FindFlags());
		});
		QShortcut * previousShortcut = new QShortcut(QKeySequence(Qt::SHIFT | Qt::Key_F3), this);
		this->connect(previousShortcut, &QShortcut::activated, this, [this]()
		{
			this->search(QTextDocument::FindBackward);
		});
		QShortcut * closeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
		this->connect(closeShortcut, &QShortcut::activated, this, &QWidget::close);
	}

}
