#include "File.h"
#include "highlight/Theme.h"
#include <lib/kapi/KabaExporter.h>

void _export_package_coding_internal(kaba::IExporter* e) {
	using namespace coding;

	e->declare_class_size("Markup", sizeof(Markup));
	e->declare_class_element("Markup.start", &Markup::start);
	e->declare_class_element("Markup.end", &Markup::end);
	e->declare_class_element("Markup.type", &Markup::type);

	e->declare_class_size("Label", sizeof(Label));
	e->declare_class_element("Label.category", &Label::category);
	e->declare_class_element("Label.name", &Label::name);
	e->declare_class_element("Label.line", &Label::line);
	e->declare_class_element("Label.level", &Label::level);

	e->declare_class_size("Location", sizeof(coding::Location));
	e->declare_class_element("Location.filename", &coding::Location::filename);
	e->declare_class_element("Location.offset", &coding::Location::offset);
	e->declare_class_element("Location.line", &coding::Location::line);
	e->declare_class_element("Location.column", &coding::Location::column);

	e->declare_class_size("File.Error", sizeof(coding::Error));
	e->declare_class_element("File.Error.message", &coding::Error::message);
	e->declare_class_element("File.Error.locations", &coding::Error::locations);

	e->declare_class_size("SymbolInfo", sizeof(SymbolInfo));
	e->declare_class_element("SymbolInfo.description", &SymbolInfo::description);
	e->declare_class_element("SymbolInfo.location", &SymbolInfo::location);

	e->declare_class_size("AutoCompleteData", sizeof(AutoCompleteData));
	e->declare_class_element("AutoCompleteData.offset", &AutoCompleteData::offset);
	e->declare_class_element("AutoCompleteData.suggestions", &AutoCompleteData::suggestions);

	e->declare_class_size("AutoCompleteData.Item", sizeof(AutoCompleteData::Item));
	e->declare_class_element("AutoCompleteData.Item.name", &AutoCompleteData::Item::name);
	e->declare_class_element("AutoCompleteData.Item.context", &AutoCompleteData::Item::context);

	e->declare_class_size("Session", sizeof(coding::Session));
	e->link_class_func("Session.__init__", &kaba::generic_init<coding::Session>);
	e->link_class_func("Session.__delete__", &kaba::generic_delete<coding::Session>);
	e->link_class_func("Session.create_file", &coding::Session::create_file);
	e->link_class_func("Session.get_theme", &coding::Session::get_theme);


	e->declare_class_size("File", sizeof(File));
	e->link_class_func("File.__delete__", &kaba::generic_delete<File>);
	e->link_class_func("File.set_filename", &File::set_filename);
	e->link_class_func("File.update", &File::update);
	e->link_class_func("File.find_labels", &File::find_labels);
	e->link_class_func("File.find_errors", &File::find_errors);
	e->link_class_func("File.word_type", &File::word_type);
	e->link_class_func("File.create_markup", &File::create_markup);
	e->link_class_func("File.symbol_info", &File::symbol_info);
	e->link_class_func("File.run_autocomplete", &File::run_autocomplete);

	e->declare_class_size("ThemeContext", sizeof(ThemeContext));
	e->declare_class_element("ThemeContext.fg", &ThemeContext::fg);
	e->declare_class_element("ThemeContext.bg", &ThemeContext::bg);
	e->declare_class_element("ThemeContext.bold", &ThemeContext::bold);
	e->declare_class_element("ThemeContext.italic", &ThemeContext::italic);
	e->declare_class_element("ThemeContext.set_bg", &ThemeContext::set_bg);

	e->declare_class_size("Theme", sizeof(Theme));
	e->declare_class_element("Theme.name", &Theme::name);
	e->declare_class_element("Theme.context", &Theme::context);
	e->declare_class_element("Theme.bg", &Theme::bg);

}

void export_package_coding(kaba::IExporter* e) {
	e->package_info("coding", "0.5");
	_export_package_coding_internal(e);
}
