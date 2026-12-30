#pragma once

#include <CodeGenerator/Core/Workflow/GeneratedFileWriter.h>
#include <CodeGenerator/Core/Workflow/GenerationResult.h>
#include <CodeGenerator/Core/Workflow/GenerationSettings.h>
#include <CodeGenerator/View/Gui/FileCard.h>
#include <CodeGenerator/View/Gui/FileWindow.h>
#include <CodeGenerator/View/Gui/GenerationTask.h>
#include <CodeGenerator/View/Gui/GuiLogHandler.h>
#include <CodeGenerator/View/Gui/LogView.h>
#include <QCheckBox>
#include <QCloseEvent>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPixmap>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QString>
#include <cstddef>
#include <filesystem>
#include <map>
#include <memory>
#include <vector>

namespace CodeGenerator::View::Gui
{

    /** Main window of the viewer: choose config and options, generate, view and save the files. */
    class MainWindow : public QMainWindow
    {
        Q_OBJECT
    public:
        explicit MainWindow(QWidget * parent = nullptr);
        /** Path of the config, e.g. from the command line. */
        void setConfigPath(const QString & configPath);
    protected:
        /** Also closes the windows of the files. */
        void closeEvent(QCloseEvent * event) override;
    private:
        static constexpr double MillisecondsPerSecond = 1000.0;

        QCheckBox * _acceptDbcDeviationsCheckBox;
        QCheckBox * _checkMetaDataCheckBox;
        QPushButton * _configButton;
        QLineEdit * _configEdit;
        /** Folder of the config the custom folders were chosen for. */
        std::filesystem::path _customConfigFolder;
        QRadioButton * _customOutputButton;
        /** Windows of the current result by the index of their file. */
        std::map<std::size_t, QPointer<FileWindow>> _currentFileWindows;
        QElapsedTimer _elapsedTimer;
        /** Windows of all results, they stay open until the user closes them. */
        std::vector<QPointer<FileWindow>> _fileWindows;
        FileCard * _firmwareCard;
        QPushButton * _generateButton;
        QRadioButton * _generatedOutputButton;
        QString _generationInfo;
        QCheckBox * _ignoreSignalErrorsCheckBox;
        bool _isRunning;
        /** Before the task, which uses it until its end. */
        std::unique_ptr<GuiLogHandler> _logHandler;
        LogView * _logView;
        QProgressBar * _progressBar;
        QRadioButton * _projectOutputButton;
        std::shared_ptr<const Core::Workflow::GenerationResult> _result;
        QPushButton * _saveAllButton;
        FileCard * _specificationCard;
        QLabel * _statusLabel;
        std::unique_ptr<GenerationTask> _task;
        /** Collects the written files for the log file, one per result. */
        std::unique_ptr<Core::Workflow::GeneratedFileWriter> _writer;

        /** */
        void chooseConfig();
        /** The result does not fit the inputs any longer, so it is removed. */
        void clearResult();
        /** */
        void connectSignals();
        /** The icon of the program without its white corners. */
        static QPixmap createLogo(int size);
        /** @param description explains the control in small text below it. */
        static QWidget * createOption(QWidget * control, const QString & description);
        /** */
        QWidget * createResultArea();
        /** Card with config, options and output. */
        QWidget * createSettingsArea();
        /** */
        Core::Workflow::GenerationSettings createSettings() const;
        /** */
        static QFrame * createSettingsCard(const QString & title, const std::vector<QWidget *> & widgets);
        /** */
        void generate();
        /** */
        bool isConfigValid() const;
        /** */
        void onConfigChanged();
        /** */
        void onGenerationFailed();
        /** */
        void onGenerationSucceeded(const std::shared_ptr<const Core::Workflow::GenerationResult> & result);
        /** @return false if a file cannot be written, the error is shown. */
        bool save(FileCard * card);
        /** */
        void saveAll();
        /** Locks the inputs while the generator is running. */
        void setRunning(bool isRunning);
        /** */
        void setStatus(const QString & text, const QString & state);
        /** */
        void showFile(std::size_t fileIndex);
        /** */
        void updateButtons();
        /** Shows the folders of the chosen output. */
        void updateFolders();
    };

}
