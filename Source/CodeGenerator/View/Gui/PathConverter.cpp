#include <CodeGenerator/View/Gui/PathConverter.h>
#include <QDir>

using namespace std;

namespace CodeGenerator::View::Gui
{
	filesystem::path PathConverter::toPath(const QString & path)
	{
		return filesystem::path(path.trimmed().toStdWString());
	}

	QString PathConverter::toString(const filesystem::path & path)
	{
		return QDir::toNativeSeparators(QString::fromStdWString(path.wstring()));
	}

}
