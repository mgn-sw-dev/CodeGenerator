#pragma once

#include <CodeGenerator/Core/Generator/SystemGenerator.h>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>
#include <cstddef>
#include <filesystem>
#include <vector>

namespace CodeGenerator::View::Gui
{

    /** Generated files of one type with their target folder. */
    class FileCard : public QFrame
    {
        Q_OBJECT
    public:
        /** @param title heading of the card.
         *  @param type files of @ref setFiles that are shown. */
        FileCard(const QString & title, Core::Generator::GeneratedFileType type, QWidget * parent = nullptr);
        /** */
        void clearFiles();
        /** Folder the files are saved to, only valid if @ref hasFolder. */
        std::filesystem::path folder() const;
        /** */
        bool hasFiles() const;
        /** False if the folder is missing or not an absolute path. */
        bool hasFolder() const;
        /** @param isEditable true if the user chooses the folder. */
        void setFolder(const std::filesystem::path & folder, bool isEditable);
        /** Shows why there is no folder. */
        void setFolderError(const QString & message);
        /** @param files all generated files, the ones of other types are ignored.
         *  @param note shown below the files, may be empty. */
        void setFiles(const std::vector<Core::Generator::GeneratedFile> & files, const QString & note);
        /** */
        void setStatus(const QString & text, bool isError);
    signals:
        /** The user has chosen another folder. */
        void folderChanged();
        /** */
        void saveRequested();
        /** @param fileIndex position in the files given to @ref setFiles. */
        void viewRequested(std::size_t fileIndex);
    private:
        static constexpr int BytesPerKilobyte = 1024;

        QLineEdit * _folderEdit;
        QLabel * _emptyLabel;
        QVBoxLayout * _fileLayout;
        std::vector<QWidget *> _fileRows;
        QPushButton * _folderButton;
        QLabel * _noteLabel;
        QPushButton * _saveButton;
        QLabel * _statusLabel;
        Core::Generator::GeneratedFileType _type;

        /** */
        void addFileRow(const Core::Generator::GeneratedFile & file, std::size_t fileIndex);
        /** */
        void chooseFolder();
        /** */
        void updateSaveButton();
    };

}
