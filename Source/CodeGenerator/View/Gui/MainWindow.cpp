#include <CodeGenerator/Core/Common/VersionInfo.h>
#include <CodeGenerator/Core/Workflow/OutputFolders.h>
#include <CodeGenerator/View/Gui/MainWindow.h>
#include <CodeGenerator/View/Gui/PathConverter.h>
#include <QButtonGroup>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QSettings>
#include <QSplitter>
#include <QStyle>
#include <QTime>
#include <QVBoxLayout>
#include <exception>
#include <string>

using namespace CodeGenerator::Core::Generator;
using namespace CodeGenerator::Core::Workflow;
using namespace std;

namespace CodeGenerator::View::Gui
{
	/** Name of the last config in the settings of the user. */
	static const char * const LastConfigKey = "LastConfig";

	MainWindow::MainWindow(QWidget * parent)
		: QMainWindow(parent)
		, _acceptDbcDeviationsCheckBox(new QCheckBox("Accept DBC deviations"))
		, _checkMetaDataCheckBox(new QCheckBox("Check signal meta data"))
		, _configButton(new QPushButton("Browse..."))
		, _configEdit(new QLineEdit())
		, _customConfigFolder()
		, _customOutputButton(new QRadioButton("Custom folders"))
		, _currentFileWindows()
		, _elapsedTimer()
		, _fileWindows()
		, _firmwareCard(new FileCard("Firmware", GeneratedFileType::Firmware))
		, _generateButton(new QPushButton("Generate"))
		, _generatedOutputButton(new QRadioButton("Next to the config"))
		, _generationInfo()
		, _ignoreSignalErrorsCheckBox(new QCheckBox("Ignore signal errors"))
		, _isRunning(false)
		, _logHandler(make_unique<GuiLogHandler>())
		, _logView(new LogView())
		, _progressBar(new QProgressBar())
		, _projectOutputButton(new QRadioButton("Project folders"))
		, _result()
		, _saveAllButton(new QPushButton("Save all"))
		, _specificationCard(new FileCard("Specification (backend)", GeneratedFileType::Specification))
		, _statusLabel(new QLabel())
		, _task(make_unique<GenerationTask>(this->_logHandler.get()))
		, _writer()
	{
		const int width = 1320;
		const int height = 860;
		const int margin = 14;
		this->setWindowTitle("CodeGenerator " + QString::fromStdString(Core::Common::VersionInfo::version()));
		this->resize(width, height);
		this->_firmwareCard->setObjectName("firmwareCard");
		this->_specificationCard->setObjectName("specificationCard");

		QWidget * centralWidget = new QWidget();
		QHBoxLayout * layout = new QHBoxLayout(centralWidget);
		layout->setContentsMargins(margin, margin, margin, margin);
		layout->setSpacing(margin);
		layout->addWidget(this->createSettingsArea());
		layout->addWidget(this->createResultArea(), 1);
		this->setCentralWidget(centralWidget);

		this->connectSignals();
		this->setRunning(false);
		this->setConfigPath(QSettings().value(LastConfigKey).toString());
	}

	void MainWindow::chooseConfig()
	{
		const QString configPath = QFileDialog::getOpenFileName(this, "Choose config", this->_configEdit->text(), "Config (*.json)");
		if (!configPath.isEmpty())
		{
			this->setConfigPath(configPath);
		}
	}

	void MainWindow::clearResult()
	{
		if (this->_result != nullptr)
		{
			this->_result.reset();
			this->_writer.reset();
			this->_currentFileWindows.clear();
			this->_firmwareCard->clearFiles();
			this->_specificationCard->clearFiles();
			this->setStatus("Settings changed, generate again", "");
		}
		this->updateButtons();
	}

	void MainWindow::closeEvent(QCloseEvent * event)
	{
		for (const QPointer<FileWindow> & fileWindow : this->_fileWindows)
		{
			if (!fileWindow.isNull())
			{
				fileWindow->close();
			}
		}
		QMainWindow::closeEvent(event);
	}

	void MainWindow::connectSignals()
	{
		this->connect(this->_logHandler.get(), &GuiLogHandler::messageLogged, this->_logView, &LogView::addMessage);
		this->connect(this->_task.get(), &GenerationTask::failed, this, &MainWindow::onGenerationFailed);
		this->connect(this->_task.get(), &GenerationTask::succeeded, this, &MainWindow::onGenerationSucceeded);
		this->connect(this->_configButton, &QPushButton::clicked, this, &MainWindow::chooseConfig);
		this->connect(this->_configEdit, &QLineEdit::textChanged, this, &MainWindow::onConfigChanged);
		this->connect(this->_generateButton, &QPushButton::clicked, this, &MainWindow::generate);
		this->connect(this->_saveAllButton, &QPushButton::clicked, this, &MainWindow::saveAll);
		for (QCheckBox * checkBox : { this->_acceptDbcDeviationsCheckBox, this->_checkMetaDataCheckBox, this->_ignoreSignalErrorsCheckBox })
		{
			this->connect(checkBox, &QCheckBox::toggled, this, &MainWindow::clearResult);
		}
		for (QRadioButton * radioButton : { this->_customOutputButton, this->_generatedOutputButton, this->_projectOutputButton })
		{
			this->connect(radioButton, &QRadioButton::toggled, this, [this](bool isChecked)
			{
				// Two buttons change at once, only the new one counts.
				if (isChecked)
				{
					this->updateFolders();
				}
			});
		}
		for (FileCard * card : { this->_firmwareCard, this->_specificationCard })
		{
			this->connect(card, &FileCard::folderChanged, this, &MainWindow::updateButtons);
			this->connect(card, &FileCard::saveRequested, this, [this, card]()
			{
				this->save(card);
			});
			this->connect(card, &FileCard::viewRequested, this, &MainWindow::showFile);
		}
	}

	QPixmap MainWindow::createLogo(int size)
	{
		const double middle = size / 2.0;
		QPainterPath diamond;
		diamond.moveTo(middle, 0);
		diamond.lineTo(size, middle);
		diamond.lineTo(middle, size);
		diamond.lineTo(0, middle);
		diamond.closeSubpath();
		QPixmap result(size, size);
		result.fill(Qt::transparent);
		QPainter painter(&result);
		painter.setRenderHint(QPainter::Antialiasing);
		painter.fillPath(diamond, Qt::black);
		// Only the pixels of the diamond stay, the icon has white corners.
		painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
		painter.drawPixmap(0, 0, QIcon(":/CodeGenerator/EstinoLogo.ico").pixmap(size, size));
		return result;
	}

	QWidget * MainWindow::createOption(QWidget * control, const QString & description)
	{
		const int indent = 27;
		const int spacing = 2;
		QLabel * descriptionLabel = new QLabel(description);
		descriptionLabel->setProperty("role", "quiet");
		descriptionLabel->setWordWrap(true);
		descriptionLabel->setContentsMargins(indent, 0, 0, 0);
		QWidget * result = new QWidget();
		QVBoxLayout * layout = new QVBoxLayout(result);
		layout->setContentsMargins(0, 0, 0, 0);
		layout->setSpacing(spacing);
		layout->addWidget(control);
		layout->addWidget(descriptionLabel);
		return result;
	}

	QWidget * MainWindow::createResultArea()
	{
		const int spacing = 14;
		const int logStretch = 3;
		const int fileStretch = 2;
		QWidget * fileArea = new QWidget();
		QHBoxLayout * fileLayout = new QHBoxLayout(fileArea);
		fileLayout->setContentsMargins(0, 0, 0, 0);
		fileLayout->setSpacing(spacing);
		fileLayout->addWidget(this->_firmwareCard, 1);
		fileLayout->addWidget(this->_specificationCard, 1);

		QSplitter * result = new QSplitter(Qt::Vertical);
		result->setHandleWidth(spacing);
		// The log is always visible.
		result->setChildrenCollapsible(false);
		result->addWidget(fileArea);
		result->addWidget(this->_logView);
		result->setStretchFactor(0, fileStretch);
		result->setStretchFactor(1, logStretch);
		return result;
	}

	GenerationSettings MainWindow::createSettings() const
	{
		GenerationSettings result;
		result._acceptDbcDeviations = this->_acceptDbcDeviationsCheckBox->isChecked();
		result._checkSignalMetaData = this->_checkMetaDataCheckBox->isChecked();
		result._configPath = PathConverter::toPath(this->_configEdit->text());
		result._ignoreSignalErrors = this->_ignoreSignalErrorsCheckBox->isChecked();
		// The output mode stays at its default, the folders only matter for saving.
		return result;
	}

	QWidget * MainWindow::createSettingsArea()
	{
		const int width = 350;
		const int iconSize = 32;
		const int spacing = 12;
		QLabel * iconLabel = new QLabel();
		iconLabel->setPixmap(MainWindow::createLogo(iconSize));
		QLabel * titleLabel = new QLabel("CodeGenerator");
		titleLabel->setProperty("role", "title");
		QLabel * versionLabel = new QLabel(QString::fromStdString(Core::Common::VersionInfo::version()));
		versionLabel->setProperty("role", "quiet");
		QHBoxLayout * titleLayout = new QHBoxLayout();
		titleLayout->addWidget(iconLabel);
		titleLayout->addWidget(titleLabel);
		titleLayout->addWidget(versionLabel, 1, Qt::AlignBottom);

		this->_configEdit->setObjectName("configEdit");
		this->_configEdit->setPlaceholderText("Path of the config (*.json)");
		this->_acceptDbcDeviationsCheckBox->setObjectName("acceptDbcDeviationsCheckBox");
		this->_checkMetaDataCheckBox->setChecked(true);
		this->_generatedOutputButton->setChecked(true);
		this->_projectOutputButton->setObjectName("projectOutputButton");
		this->_customOutputButton->setObjectName("customOutputButton");
		// Needed because the buttons have different parents.
		QButtonGroup * outputGroup = new QButtonGroup(this);
		outputGroup->addButton(this->_generatedOutputButton);
		outputGroup->addButton(this->_projectOutputButton);
		outputGroup->addButton(this->_customOutputButton);
		QWidget * cardWidget = new QWidget();
		QVBoxLayout * cardLayout = new QVBoxLayout(cardWidget);
		cardLayout->setContentsMargins(0, 0, 0, 0);
		cardLayout->setSpacing(spacing);
		cardLayout->addWidget(MainWindow::createSettingsCard("Config", { this->_configEdit, this->_configButton }));
		cardLayout->addWidget(MainWindow::createSettingsCard("Signals", {
			MainWindow::createOption(this->_acceptDbcDeviationsCheckBox,
				"Keep CAN signals that another DBC of the bus defines differently, only log a warning"),
			MainWindow::createOption(this->_ignoreSignalErrorsCheckBox, "Drop signals with errors, only log a warning"),
			MainWindow::createOption(this->_checkMetaDataCheckBox, "Check ranges and lookup values (SNA, ERR, ...)") }));
		cardLayout->addWidget(MainWindow::createSettingsCard("Save to", {
			MainWindow::createOption(this->_generatedOutputButton, "All files into the folder Generated"),
			MainWindow::createOption(this->_projectOutputButton,
				"Firmware into ../Firmware*/OptiScan/Generated, specification next to the config"),
			MainWindow::createOption(this->_customOutputButton, "Choose both folders yourself") }));
		cardLayout->addStretch();
		QScrollArea * scrollArea = new QScrollArea();
		scrollArea->setWidgetResizable(true);
		scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		scrollArea->setWidget(cardWidget);

		this->_generateButton->setObjectName("generateButton");
		this->_generateButton->setProperty("primary", true);
		this->_saveAllButton->setObjectName("saveAllButton");
		this->_progressBar->setRange(0, 0);
		this->_progressBar->setTextVisible(false);
		this->_statusLabel->setObjectName("statusLabel");
		this->_statusLabel->setWordWrap(true);

		QWidget * result = new QWidget();
		result->setFixedWidth(width);
		QVBoxLayout * layout = new QVBoxLayout(result);
		layout->setContentsMargins(0, 0, 0, 0);
		layout->setSpacing(spacing);
		layout->addLayout(titleLayout);
		layout->addWidget(scrollArea, 1);
		layout->addWidget(this->_statusLabel);
		layout->addWidget(this->_progressBar);
		layout->addWidget(this->_generateButton);
		layout->addWidget(this->_saveAllButton);
		return result;
	}

	QFrame * MainWindow::createSettingsCard(const QString & title, const vector<QWidget *> & widgets)
	{
		QLabel * titleLabel = new QLabel(title);
		titleLabel->setProperty("role", "heading");
		QFrame * result = new QFrame();
		result->setProperty("card", true);
		QVBoxLayout * layout = new QVBoxLayout(result);
		layout->addWidget(titleLabel);
		for (QWidget * widget : widgets)
		{
			layout->addWidget(widget);
		}
		return result;
	}

	void MainWindow::generate()
	{
		this->clearResult();
		this->_logView->clear();
		this->setRunning(true);
		this->setStatus("Generating...", "");
		QSettings().setValue(LastConfigKey, this->_configEdit->text());
		this->_elapsedTimer.start();
		this->_task->start(this->createSettings());
	}

	bool MainWindow::isConfigValid() const
	{
		return QFileInfo(this->_configEdit->text().trimmed()).isFile();
	}

	void MainWindow::onConfigChanged()
	{
		this->clearResult();
		this->updateFolders();
	}

	void MainWindow::onGenerationFailed()
	{
		this->setRunning(false);
		this->setStatus("Failed, see the log", "error");
	}

	void MainWindow::onGenerationSucceeded(const shared_ptr<const GenerationResult> & result)
	{
		this->_result = result;
		this->_writer = make_unique<GeneratedFileWriter>(result, this->_logHandler.get());
		this->_generationInfo = "generated " + QTime::currentTime().toString("HH:mm:ss");
		this->_firmwareCard->setFiles(result->_files, QString());
		this->_specificationCard->setFiles(result->_files, "The log is saved with it");
		this->setRunning(false);
		this->updateFolders();
		const double duration_s = static_cast<double>(this->_elapsedTimer.elapsed()) / MainWindow::MillisecondsPerSecond;
		QString text = "Generated in " + QString::number(duration_s, 'f', 1) + " s, not saved yet";
		if (this->_logView->warningCount() > 0)
		{
			text += ". Please check the warnings.";
		}
		this->setStatus(text, "success");
	}

	bool MainWindow::save(FileCard * card)
	{
		bool result = true;
		try
		{
			if (card == this->_firmwareCard)
			{
				this->_writer->writeFirmware(card->folder());
			}
			else
			{
				this->_writer->writeSpecification(card->folder());
			}
			card->setStatus("Saved at " + QTime::currentTime().toString("HH:mm:ss"), false);
			this->setStatus("Saved", "success");
		}
		catch (const exception & error)
		{
			this->_logHandler->logError("CodeGenerator: " + string(error.what()));
			card->setStatus("Not saved, see the log", true);
			this->setStatus("Saving failed, see the log", "error");
			result = false;
		}
		return result;
	}

	void MainWindow::saveAll()
	{
		// The specification comes last, its log then also contains the files of the firmware.
		if (this->save(this->_firmwareCard))
		{
			this->save(this->_specificationCard);
		}
	}

	void MainWindow::setConfigPath(const QString & configPath)
	{
		this->_configEdit->setText(QDir::toNativeSeparators(configPath));
		this->_configEdit->setToolTip(this->_configEdit->text());
	}

	void MainWindow::setRunning(bool isRunning)
	{
		this->_isRunning = isRunning;
		const vector<QWidget *> inputs = { this->_acceptDbcDeviationsCheckBox, this->_checkMetaDataCheckBox, this->_configButton,
			this->_configEdit, this->_ignoreSignalErrorsCheckBox };
		for (QWidget * input : inputs)
		{
			input->setEnabled(!isRunning);
		}
		// Hidden it still takes its space, so nothing moves.
		QSizePolicy sizePolicy = this->_progressBar->sizePolicy();
		sizePolicy.setRetainSizeWhenHidden(true);
		this->_progressBar->setSizePolicy(sizePolicy);
		this->_progressBar->setVisible(isRunning);
		this->updateButtons();
	}

	void MainWindow::setStatus(const QString & text, const QString & state)
	{
		this->_statusLabel->setProperty("state", state);
		// The style sheet is only evaluated again on request.
		this->_statusLabel->style()->unpolish(this->_statusLabel);
		this->_statusLabel->style()->polish(this->_statusLabel);
		this->_statusLabel->setText(text);
	}

	void MainWindow::showFile(size_t fileIndex)
	{
		QPointer<FileWindow> & fileWindow = this->_currentFileWindows[fileIndex];
		if (fileWindow.isNull())
		{
			fileWindow = new FileWindow(this->_result->_files.at(fileIndex), this->_generationInfo);
			this->_fileWindows.push_back(fileWindow);
		}
		fileWindow->show();
		fileWindow->raise();
		fileWindow->activateWindow();
	}

	void MainWindow::updateButtons()
	{
		this->_generateButton->setEnabled(!this->_isRunning && this->isConfigValid());
		this->_saveAllButton->setEnabled(this->_result != nullptr && this->_firmwareCard->hasFolder() && this->_specificationCard->hasFolder());
	}

	void MainWindow::updateFolders()
	{
		const filesystem::path configFolder = PathConverter::toPath(this->_configEdit->text()).parent_path();
		if (!this->isConfigValid())
		{
			this->_firmwareCard->setFolder(filesystem::path(), false);
			this->_specificationCard->setFolder(filesystem::path(), false);
		}
		else if (this->_customOutputButton->isChecked())
		{
			// Folders of another project are dropped, so its files are not overwritten by mistake.
			const bool isSameProject = configFolder == this->_customConfigFolder;
			for (FileCard * card : { this->_firmwareCard, this->_specificationCard })
			{
				filesystem::path folder;
				if (isSameProject)
				{
					folder = card->folder();
				}
				card->setFolder(folder, true);
			}
		}
		else
		{
			GenerationSettings settings = this->createSettings();
			if (this->_projectOutputButton->isChecked())
			{
				settings._outputMode = OutputMode::Project;
			}
			try
			{
				const OutputFolders folders(settings);
				this->_firmwareCard->setFolder(folders._firmware, false);
				this->_specificationCard->setFolder(folders._specification, false);
			}
			catch (const exception & error)
			{
				this->_firmwareCard->setFolderError(QString::fromStdString(error.what()));
				this->_specificationCard->setFolderError("No folder, see firmware");
			}
		}
		this->_customConfigFolder = configFolder;
		this->updateButtons();
	}

}
