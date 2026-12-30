#include <CodeGenerator/View/Gui/Theme.h>
#include <QFile>
#include <QGuiApplication>
#include <QPalette>
#include <QStyleFactory>
#include <QStyleHints>
#include <QStringList>
#include <utility>
#include <vector>

using namespace std;

namespace CodeGenerator::View::Gui
{
	Theme::Theme(bool isDark)
		: _accent("#0071ec")
		, _accentHover("#005cc2")
		, _accentSoft("#e3f1ff")
		, _accentText("#ffffff")
		, _background("#f3f5f9")
		, _border("#d9dfe9")
		, _error("#c4232f")
		, _quietText("#5b677c")
		, _success("#1d7a45")
		, _surface("#ffffff")
		, _text("#1a2232")
		, _warning("#965800")
		, _isDark(isDark)
	{
		if (isDark)
		{
			this->_accent = QColor("#3ca9ff");
			this->_accentHover = QColor("#72c2ff");
			this->_accentSoft = QColor("#1c3550");
			this->_accentText = QColor("#06203a");
			this->_background = QColor("#12161f");
			this->_border = QColor("#303a4d");
			this->_error = QColor("#ff8080");
			this->_quietText = QColor("#9aa6ba");
			this->_success = QColor("#5fd08c");
			this->_surface = QColor("#1b212d");
			this->_text = QColor("#e6eaf2");
			this->_warning = QColor("#f0b04a");
		}
	}

	void Theme::apply(QApplication & application) const
	{
		application.setStyle(QStyleFactory::create("Fusion"));
		QPalette palette;
		palette.setColor(QPalette::Base, this->_surface);
		palette.setColor(QPalette::AlternateBase, this->_background);
		palette.setColor(QPalette::Button, this->_surface);
		palette.setColor(QPalette::ButtonText, this->_text);
		palette.setColor(QPalette::Highlight, this->_accent);
		palette.setColor(QPalette::HighlightedText, this->_accentText);
		palette.setColor(QPalette::PlaceholderText, this->_quietText);
		palette.setColor(QPalette::Text, this->_text);
		palette.setColor(QPalette::ToolTipBase, this->_surface);
		palette.setColor(QPalette::ToolTipText, this->_text);
		palette.setColor(QPalette::Window, this->_background);
		palette.setColor(QPalette::WindowText, this->_text);
		application.setPalette(palette);
		application.setFont(QFont("Segoe UI", Theme::FontSize_pt));
		application.setStyleSheet(this->styleSheet());
	}

	QFont Theme::codeFont()
	{
		QFont result(QStringList({ "Cascadia Mono", "Consolas", "monospace" }), Theme::CodeFontSize_pt);
		result.setStyleHint(QFont::Monospace);
		return result;
	}

	const Theme & Theme::current()
	{
		static const Theme theme(QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark);
		return theme;
	}

	QColor Theme::logColor(LogLevel level) const
	{
		QColor result = this->_text;
		switch (level)
		{
		case LogLevel::Plain:
			break;
		case LogLevel::Info:
			result = this->_accent;
			break;
		case LogLevel::Warning:
			result = this->_warning;
			break;
		case LogLevel::Error:
			result = this->_error;
			break;
		}
		return result;
	}

	QString Theme::styleSheet() const
	{
		QFile file(":/CodeGenerator/Style.qss");
		QString result;
		if (file.open(QIODevice::ReadOnly))
		{
			result = QString::fromUtf8(file.readAll());
		}
		QString imageSuffix = "Light";
		if (this->_isDark)
		{
			imageSuffix = "Dark";
		}
		const vector<pair<QString, QString>> values = {
			{ "@accent@", this->_accent.name() },
			{ "@accentHover@", this->_accentHover.name() },
			{ "@accentSoft@", this->_accentSoft.name() },
			{ "@accentText@", this->_accentText.name() },
			{ "@background@", this->_background.name() },
			{ "@border@", this->_border.name() },
			{ "@error@", this->_error.name() },
			{ "@imageSuffix@", imageSuffix },
			{ "@quietText@", this->_quietText.name() },
			{ "@success@", this->_success.name() },
			{ "@surface@", this->_surface.name() },
			{ "@text@", this->_text.name() },
			{ "@warning@", this->_warning.name() },
		};
		for (const pair<QString, QString> & value : values)
		{
			result.replace(value.first, value.second);
		}
		return result;
	}

}
