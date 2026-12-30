#include <CodeGenerator/View/Gui/FileCard.h>
#include <CodeGenerator/View/Gui/PathConverter.h>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLocale>
#include <QScrollArea>
#include <QStyle>

using namespace CodeGenerator::Core::Generator;
using namespace std;

namespace CodeGenerator::View::Gui
{
	FileCard::FileCard(const QString & title, GeneratedFileType type, QWidget * parent)
		: QFrame(parent)
		, _folderEdit(new QLineEdit())
		, _emptyLabel(new QLabel("No files generated yet"))
		, _fileLayout(nullptr)
		, _fileRows()
		, _folderButton(new QPushButton("Browse..."))
		, _noteLabel(new QLabel())
		, _saveButton(new QPushButton("Save"))
		, _statusLabel(new QLabel())
		, _type(type)
	{
		const int minimumWidth = 260;
		this->setProperty("card", true);
		// All cards get the same width, independent of their texts.
		this->setMinimumWidth(minimumWidth);
		this->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
		QLabel * titleLabel = new QLabel(title);
		titleLabel->setProperty("role", "heading");
		this->_saveButton->setObjectName("saveButton");
		QHBoxLayout * headerLayout = new QHBoxLayout();
		headerLayout->addWidget(titleLabel);
		headerLayout->addStretch();
		headerLayout->addWidget(this->_saveButton);

		this->_folderEdit->setObjectName("folderEdit");
		this->_folderEdit->setPlaceholderText("Folder");
		QHBoxLayout * folderLayout = new QHBoxLayout();
		folderLayout->addWidget(this->_folderEdit);
		folderLayout->addWidget(this->_folderButton);

		QWidget * fileWidget = new QWidget();
		this->_fileLayout = new QVBoxLayout(fileWidget);
		this->_fileLayout->setContentsMargins(0, 0, 0, 0);
		this->_emptyLabel->setProperty("role", "quiet");
		this->_noteLabel->setProperty("role", "quiet");
		this->_noteLabel->hide();
		this->_fileLayout->addWidget(this->_emptyLabel);
		this->_fileLayout->addWidget(this->_noteLabel);
		this->_fileLayout->addStretch();
		QScrollArea * scrollArea = new QScrollArea();
		scrollArea->setWidgetResizable(true);
		scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		scrollArea->setWidget(fileWidget);

		this->_statusLabel->setWordWrap(true);
		this->_statusLabel->setProperty("role", "quiet");
		this->_statusLabel->hide();
		QVBoxLayout * layout = new QVBoxLayout(this);
		layout->addLayout(headerLayout);
		layout->addLayout(folderLayout);
		layout->addWidget(this->_statusLabel);
		layout->addWidget(scrollArea, 1);

		this->connect(this->_folderButton, &QPushButton::clicked, this, &FileCard::chooseFolder);
		this->connect(this->_folderEdit, &QLineEdit::textEdited, this, [this]()
		{
			this->updateSaveButton();
			emit this->folderChanged();
		});
		this->connect(this->_saveButton, &QPushButton::clicked, this, &FileCard::saveRequested);
		this->updateSaveButton();
	}

	void FileCard::addFileRow(const GeneratedFile & file, size_t fileIndex)
	{
		QFrame * row = new QFrame();
		row->setProperty("row", true);
		const QString name = QString::fromStdString(file._name);
		QLabel * nameLabel = new QLabel(name);
		nameLabel->setToolTip(name);
		// A long name is cut off instead of moving the button out of the card.
		nameLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
		const double size_kB = static_cast<double>(file._content.size()) / FileCard::BytesPerKilobyte;
		QLabel * sizeLabel = new QLabel(QLocale::c().toString(size_kB, 'f', 1) + " kB");
		sizeLabel->setProperty("role", "quiet");
		QPushButton * viewButton = new QPushButton("View");
		viewButton->setObjectName("viewButton");
		viewButton->setAccessibleName("View " + name);
		QHBoxLayout * layout = new QHBoxLayout(row);
		layout->addWidget(nameLabel, 1);
		layout->addWidget(sizeLabel);
		layout->addWidget(viewButton);
		this->connect(viewButton, &QPushButton::clicked, this, [this, fileIndex]()
		{
			emit this->viewRequested(fileIndex);
		});
		this->_fileLayout->insertWidget(static_cast<int>(this->_fileRows.size()), row);
		this->_fileRows.push_back(row);
	}

	void FileCard::chooseFolder()
	{
		const QString folder = QFileDialog::getExistingDirectory(this, "Choose folder", this->_folderEdit->text());
		if (!folder.isEmpty())
		{
			this->_folderEdit->setText(QDir::toNativeSeparators(folder));
			this->updateSaveButton();
			emit this->folderChanged();
		}
	}

	void FileCard::clearFiles()
	{
		for (QWidget * row : this->_fileRows)
		{
			row->deleteLater();
			row->hide();
		}
		this->_fileRows.clear();
		this->_emptyLabel->show();
		this->_noteLabel->hide();
		this->_statusLabel->hide();
		this->updateSaveButton();
	}

	filesystem::path FileCard::folder() const
	{
		return PathConverter::toPath(this->_folderEdit->text());
	}

	bool FileCard::hasFiles() const
	{
		return !this->_fileRows.empty();
	}

	bool FileCard::hasFolder() const
	{
		return this->folder().is_absolute();
	}

	void FileCard::setFiles(const vector<GeneratedFile> & files, const QString & note)
	{
		this->clearFiles();
		for (size_t fileIndex = 0; fileIndex < files.size(); fileIndex++)
		{
			if (files[fileIndex]._type == this->_type)
			{
				this->addFileRow(files[fileIndex], fileIndex);
			}
		}
		this->_emptyLabel->setVisible(!this->hasFiles());
		this->_noteLabel->setText(note);
		this->_noteLabel->setVisible(!note.isEmpty());
		this->updateSaveButton();
	}

	void FileCard::setFolder(const filesystem::path & folder, bool isEditable)
	{
		this->_folderEdit->setText(PathConverter::toString(folder));
		this->_folderEdit->setCursorPosition(0);
		this->_folderEdit->setToolTip(this->_folderEdit->text());
		this->_folderEdit->setReadOnly(!isEditable);
		this->_folderButton->setVisible(isEditable);
		this->_statusLabel->hide();
		this->updateSaveButton();
	}

	void FileCard::setFolderError(const QString & message)
	{
		this->setFolder(filesystem::path(), false);
		this->setStatus(message, true);
	}

	void FileCard::setStatus(const QString & text, bool isError)
	{
		QString state = "success";
		if (isError)
		{
			state = "error";
		}
		this->_statusLabel->setProperty("state", state);
		// The style sheet is only evaluated again on request.
		this->_statusLabel->style()->unpolish(this->_statusLabel);
		this->_statusLabel->style()->polish(this->_statusLabel);
		// Long paths may be wrapped after each folder.
		const QChar zeroWidthSpace(0x200B);
		QString wrappableText = text;
		wrappableText.replace("\\", QString("\\") + zeroWidthSpace);
		this->_statusLabel->setText(wrappableText);
		this->_statusLabel->show();
	}

	void FileCard::updateSaveButton()
	{
		this->_saveButton->setEnabled(this->hasFiles() && this->hasFolder());
	}

}
