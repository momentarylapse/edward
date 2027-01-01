#include "_kaba_export.h"
#include "../base/base.h"
#include "../kapi/KabaExporter.h"
#include "Data.h"
#include "Action.h"


void _export_package_history_internal(kaba::IExporter* ext) {
	{
		class XX: public history::Data {
		public:
			XX() : Data(0) {}
			void reset() override {}
		};
		XX data;
		ext->declare_class_size("Data", sizeof(history::Data));
		ext->declare_class_element("Data.filename", &history::Data::filename);
		ext->declare_class_element("Data.file_time", &history::Data::file_time);
		ext->declare_class_element("Data.type", &history::Data::type);
		ext->declare_class_element("Data.out_changed", &history::Data::out_changed);
		ext->declare_class_element("Data.out_start_loading", &history::Data::out_start_loading);
		ext->declare_class_element("Data.out_finished_loading", &history::Data::out_finished_loading);
		ext->declare_class_element("Data.out_after_changed", &history::Data::out_after_change);
		ext->declare_class_element("Data.out_before_change", &history::Data::out_before_change);
		ext->link_class_func("Data.__init__", &kaba::generic_init<XX>);
		ext->link_class_func("Data.begin_action", &history::Data::begin_action_group);
		ext->link_class_func("Data.end_action", &history::Data::end_action_group);
		ext->link_class_func("Data.execute", &history::Data::execute);
		ext->link_class_func("Data.undo", &history::Data::undo);
		ext->link_class_func("Data.redo", &history::Data::redo);
		ext->link_class_func("Data.undoable", &history::Data::undoable);
		ext->link_class_func("Data.redoable", &history::Data::redoable);
		ext->link_class_func("Data.reset_history", &history::Data::reset_history);
		ext->link_virtual("Data.__delete__", &kaba::generic_virtual<XX>::__delete__, &data);
		ext->link_virtual("Data.reset", &XX::reset, &data);
	}
	{
		class XX: public history::Action {
		public:
			void* execute(history::Data* d) override { return nullptr; }
			void undo(history::Data* d) override {}
		};
		XX a;
		ext->declare_class_size("Action", sizeof(history::Action));
		ext->link_class_func("Action.__init__", &kaba::generic_init<XX>);
		ext->link_virtual("Action.__delete__", &kaba::generic_virtual<XX>::__delete__, &a);
		ext->link_virtual("Action.execute", &history::Action::execute, &a);
		ext->link_virtual("Action.undo", &history::Action::undo, &a);
		ext->link_virtual("Action.redo", &history::Action::redo, &a);
		ext->link_virtual("Action.name", &history::Action::name, &a);
		ext->link_virtual("Action.allowed", &history::Action::allowed, &a);
		ext->link_virtual("Action.abort", &history::Action::abort, &a);
		ext->link_virtual("Action.is_trivial", &history::Action::is_trivial, &a);
		ext->link_virtual("Action.absorb", &history::Action::absorb, &a);
		ext->link_class_func("Action.execute_logged", &history::Action::execute_logged);
		ext->link_class_func("Action.undo_logged", &history::Action::undo_logged);
		ext->link_class_func("Action.redo_logged", &history::Action::redo_logged);
	}
}


void export_package_history(kaba::IExporter* ext) {
	ext->package_info("history", "0.1");
	_export_package_history_internal(ext);
}