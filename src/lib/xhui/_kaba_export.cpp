#include "xhui.h"
#include "config.h"
#include "Menu.h"
#include "Panel.h"
#include "Resource.h"
#include "Window.h"
#include "Theme.h"
#include "TextLayout.h"
#include "dialogs/ColorSelectionDialog.h"
#include "dialogs/FileSelectionDialog.h"
#include "../kapi/KabaExporter.h"
#include "../base/callable.h"
#include "controls/ListView.h"
#include "controls/ListView.h"
#include "controls/MultilineEdit.h"
#include "controls/Toolbar.h"

#include <lib/os/msg.h>

#include "Application.h"


#define KABA_EXPORT_HUI


namespace hui{
#ifdef KABA_EXPORT_HUI
	xfer<xhui::Menu> create_menu_from_source(const string &source, xhui::Panel*);
#endif
}


#ifdef KABA_EXPORT_HUI

	// capturing all function pointers as pointers or references!!!

	/*void hui_set_idle_function_kaba(Callable<void()> &c) {
		xhui::set_idle_function([&c]{ c(); });
	}*/
	int hui_run_later_kaba(float dt, Callable<void()> &c) {
		return xhui::run_later(dt, [&c]{ c(); });
	}
	int hui_run_repeated_kaba(float dt, Callable<void()> &c) {
		return xhui::run_repeated(dt, [&c]{ c(); });
	}
	class KabaPanelWrapper : public xhui::Panel {
	public:
		void _kaba_event(const string &id, Callable<void()> &c) {
			event(id, [&c]{ c(); });
		}
		void _kaba_event_x(const string &id, const string &msg, void *f) {
			if (msg == xhui::event_id::Draw or msg == xhui::event_id::Initialize or msg == xhui::event_id::JustBeforeDraw){
				auto &ff = *(Callable<void(Painter*)>*)f;
				event_xp(id, msg, [&ff](Painter *p){ ff(p); });
			}else{
				auto &ff = *(Callable<void()>*)f;
				event_x(id, msg, [&ff]{ ff(); });
			}
		}
		void _kaba_event_xp(const string &id, const string &msg, void *f) {
			auto &ff = *(Callable<void(Painter*)>*)f;
			event_xp(id, msg, [&ff](Painter *p){ ff(p); });
		}
	};
	class KabaWindowWrapper : public xhui::Window {
	public:
		bool left_button() {
			return state.lbut;
		}
		bool middle_button() {
			return state.mbut;
		}
		bool right_button() {
			return state.rbut;
		}
	};
	class KabaListViewColumnFactoryWrapper: public xhui::ListView::ColumnFactory {
	public:
		void set_create(Callable<xhui::Control*(const string&)>& f) {
			f_create = [&f] (const string& id) { return f(id); };
		}
		void set_set(Callable<void(xhui::Control*, const string&)>& f) {
			f_set = [&f] (xhui::Control* c, const string& id) { f(c, id); };
		}
		void set_select(Callable<void(xhui::Control*, bool)>& f) {
			f_select = [&f] (xhui::Control* c, bool x) { f(c, x); };
		}
	};
	class KabaListViewWrapper: public xhui::ListView {
	public:
		ColumnFactory* column_factory(int i) {
			return &column_factories[i];
		}
	};
#endif

void _dummy() {}

template<class T>
class ParamCallback : public Callable<void(typename base::xparam<T>::t)> {};

template<class T>
class FutureWrapper : public base::future<color> {
public:
	void kaba_then(ParamCallback<T> &c) {
		if constexpr (std::is_same_v<T, void>)
			this->then([&c] { c(); });
		else
			this->then([&c] (typename base::xparam<T>::t p) { c(p); });
	}
	void kaba_then_or_fail(ParamCallback<T> &c, Callable<void()> &c_fail) {
		if constexpr (std::is_same_v<T, void>)
			this->then([&c] { c(); }).on_fail([&c_fail] { c_fail(); });
		else
			this->then([&c] (typename base::xparam<T>::t p) { c(p); }).on_fail([&c_fail] { c_fail(); });
	}
};


void export_package_xhui(kaba::IExporter* e) {
	e->package_info("hui", "0.28");


//	e->link_class_func("future[Color].__init__", &kaba::generic_init<kaba::KabaFuture<color>>);
	e->link_class_func("future[Color].__delete__", &kaba::generic_delete<FutureWrapper<color>>);
	e->link_class_func("future[Color].__assign__", &kaba::generic_assign<FutureWrapper<color>>);
	e->link_class_func("future[Color].then", &FutureWrapper<color>::kaba_then);
	e->link_class_func("future[Color].then_or_fail", &FutureWrapper<color>::kaba_then_or_fail);

	e->declare_class_size("TextLayout", sizeof(xhui::TextLayout));
	e->declare_class_element("TextLayout.box", &xhui::TextLayout::box);
	e->link_class_func("TextLayout.__init__", &kaba::generic_init<xhui::TextLayout>);
	e->link_class_func("TextLayout.__delete__", &kaba::generic_delete<xhui::TextLayout>);
	e->link_class_func("TextLayout.__assign__", &kaba::generic_assign<xhui::TextLayout>);
	e->link_func("TextLayout.from_format_string", &xhui::TextLayout::from_format_string);


	e->link_func("draw_text_layout", &xhui::draw_text_layout);
	e->link_func("draw_text_layout_with_box", &xhui::draw_text_layout_with_box);


	e->declare_class_size("Menu", sizeof(xhui::Menu));
	e->link_class_func("Menu.__init__:Menu", &kaba::generic_init<xhui::Menu>);
	e->link_class_func("Menu.popup", &xhui::Menu::open_popup);
	e->link_class_func("Menu.add", &xhui::Menu::add_item);
/*	e->link_class_func("Menu.add_with_image", &xhui::Menu::add_with_image);
	e->link_class_func("Menu.add_checkable", &xhui::Menu::add_checkable);
	e->link_class_func("Menu.add_separator", &xhui::Menu::add_separator);
	e->link_class_func("Menu.add_sub_menu", &xhui::Menu::add_sub_menu);*/
	e->link_class_func("Menu.enable", &xhui::Menu::enable);
//	e->link_class_func("Menu.check", &xhui::Menu::check);


	e->declare_class_size("Toolbar", sizeof(xhui::Toolbar));
	e->link_class_func("Toolbar.set_by_id", &xhui::Toolbar::set_by_id);
	//e->link_class_func("Toolbar.from_source", &xhui::Toolbar::from_source);


	{
		xhui::Control ctrl("");
		e->declare_class_size("Control", sizeof(xhui::Control));
		e->declare_class_element("Control.id", &xhui::Control::id);
		e->declare_class_element("Control.area", &xhui::Control::area);
		e->link_class_func("Control.request_redraw", &xhui::Control::request_redraw);
		e->link_class_func("Control.get_window", &xhui::Control::get_window);

		e->link_virtual("Control.add_child", &xhui::Control::add_child, &ctrl);
		e->link_virtual("Control.remove_child", &xhui::Control::remove_child, &ctrl);

		e->link_virtual("Control.reset", &xhui::Control::reset, &ctrl);
		e->link_virtual("Control.enable", &xhui::Control::enable, &ctrl);
		e->link_virtual("Control.expand", &xhui::Control::expand, &ctrl);

		e->link_virtual("Control.is_checked", &xhui::Control::is_checked, &ctrl);
		e->link_virtual("Control.check", &xhui::Control::check, &ctrl);

		e->link_virtual("Control.get_string", &xhui::Control::get_string, &ctrl);
		e->link_virtual("Control.set_string", &xhui::Control::set_string, &ctrl);
		e->link_virtual("Control.add_string", &xhui::Control::add_string, &ctrl);

		e->link_virtual("Control.get_cell", &xhui::Control::get_cell, &ctrl);
		e->link_virtual("Control.set_cell", &xhui::Control::set_cell, &ctrl);

		e->link_virtual("Control.get_int", &xhui::Control::get_int, &ctrl);
		e->link_virtual("Control.set_int", &xhui::Control::set_int, &ctrl);

		e->link_virtual("Control.get_float", &xhui::Control::get_float, &ctrl);
		e->link_virtual("Control.set_float", &xhui::Control::set_float, &ctrl);

		e->link_virtual("Control.get_color", &xhui::Control::get_color, &ctrl);
		e->link_virtual("Control.set_color", &xhui::Control::set_color, &ctrl);

		e->link_virtual("Control.get_selection", &xhui::Control::get_selection, &ctrl);
		e->link_virtual("Control.set_selection", &xhui::Control::set_selection, &ctrl);

		e->link_virtual("Control._on_mouse_move", &xhui::Control::on_mouse_move, &ctrl);
		e->link_virtual("Control._on_mouse_wheel", &xhui::Control::on_mouse_wheel, &ctrl);
		e->link_virtual("Control._on_mouse_enter", &xhui::Control::on_mouse_enter, &ctrl);
		e->link_virtual("Control._on_mouse_leave", &xhui::Control::on_mouse_leave, &ctrl);
		e->link_virtual("Control._on_left_button_down", &xhui::Control::on_left_button_down, &ctrl);
		e->link_virtual("Control._on_middle_button_down", &xhui::Control::on_middle_button_down, &ctrl);
		e->link_virtual("Control._on_right_button_down", &xhui::Control::on_right_button_down, &ctrl);
		e->link_virtual("Control._on_left_button_up", &xhui::Control::on_left_button_up, &ctrl);
		e->link_virtual("Control._on_middle_button_up", &xhui::Control::on_middle_button_up, &ctrl);
		e->link_virtual("Control._on_right_button_up", &xhui::Control::on_right_button_up, &ctrl);
		e->link_virtual("Control._on_left_double_click", &xhui::Control::on_left_double_click, &ctrl);
		e->link_virtual("Control._on_key_down", &xhui::Control::on_key_down, &ctrl);
		e->link_virtual("Control._on_key_up", &xhui::Control::on_key_up, &ctrl);
		e->link_virtual("Control._on_key_char", &xhui::Control::on_key_char, &ctrl);

		e->link_virtual("Control.set_option", &xhui::Control::set_option, &ctrl);
		e->link_virtual("Control.get_children", &layout::Node::_get_children, &ctrl);

		e->link_virtual("Control._draw", &xhui::Control::_draw, &ctrl);
		e->link_virtual("Control.get_content_min_size", &xhui::Control::get_content_min_size, &ctrl);
		e->link_virtual("Control.negotiate_area", &xhui::Control::negotiate_content_area, &ctrl);
	}

	{
		e->declare_class_size("MultilineEdit.Cache", sizeof(xhui::MultilineEdit::Cache));
		e->declare_class_size("MultilineEdit.Cache.lines", sizeof(xhui::MultilineEdit::Cache::lines));
		e->declare_class_size("MultilineEdit.Cache.line_first_index", sizeof(xhui::MultilineEdit::Cache::line_first_index));
		e->declare_class_size("MultilineEdit.Cache.line_num_characters", sizeof(xhui::MultilineEdit::Cache::line_num_characters));

		e->declare_class_size("MultilineEdit.LinePos", sizeof(xhui::MultilineEdit::LinePos));
		e->declare_class_element("MultilineEdit.LinePos.line", &xhui::MultilineEdit::LinePos::line);
		e->declare_class_element("MultilineEdit.LinePos.offset", &xhui::MultilineEdit::LinePos::offset);

		e->declare_class_size("MultilineEdit.Markup", sizeof(xhui::MultilineEdit::Markup));
		e->declare_class_element("MultilineEdit.Markup.i0", &xhui::MultilineEdit::Markup::i0);
		e->declare_class_element("MultilineEdit.Markup.i1", &xhui::MultilineEdit::Markup::i1);
		e->declare_class_element("MultilineEdit.Markup.flags", &xhui::MultilineEdit::Markup::flags);
		e->declare_class_element("MultilineEdit.Markup.color", &xhui::MultilineEdit::Markup::col);

		e->declare_class_element("MultilineEdit.cache", &xhui::MultilineEdit::cache);
		e->declare_class_element("MultilineEdit.text", &xhui::MultilineEdit::text);
		e->declare_class_element("MultilineEdit.cursor_pos", &xhui::MultilineEdit::cursor_pos);
		e->declare_class_element("MultilineEdit.selection_start", &xhui::MultilineEdit::selection_start);
		e->link_class_func("MultilineEdit.clear_history", &xhui::MultilineEdit::clear_history);
		e->link_class_func("MultilineEdit.set_save_state", &xhui::MultilineEdit::set_save_state);
		e->link_class_func("MultilineEdit.is_save_state", &xhui::MultilineEdit::is_save_state);
		e->link_class_func("MultilineEdit.is_undoable", &xhui::MultilineEdit::is_undoable);
		e->link_class_func("MultilineEdit.is_redoable", &xhui::MultilineEdit::is_redoable);
		e->link_class_func("MultilineEdit.undo", &xhui::MultilineEdit::undo);
		e->link_class_func("MultilineEdit.redo", &xhui::MultilineEdit::redo);
		e->link_class_func("MultilineEdit.set_cursor_pos", &xhui::MultilineEdit::set_cursor_pos);
		e->link_class_func("MultilineEdit.replace_range", &xhui::MultilineEdit::replace_range);
		e->link_class_func("MultilineEdit.index_to_line_pos", &xhui::MultilineEdit::index_to_line_pos);
		e->link_class_func("MultilineEdit.line_pos_to_index", &xhui::MultilineEdit::line_pos_to_index);
		e->link_class_func("MultilineEdit.find_word_start", &xhui::MultilineEdit::find_word_start);
		e->link_class_func("MultilineEdit.find_word_end", &xhui::MultilineEdit::find_word_end);
		e->link_class_func("MultilineEdit.clean_markup", &xhui::MultilineEdit::clean_markup);
		e->link_class_func("MultilineEdit.add_markup", &xhui::MultilineEdit::add_markup);
	}

	{
		e->link_class_func("ListView.ColumnFactory.set_create", &KabaListViewColumnFactoryWrapper::set_create);
		e->link_class_func("ListView.ColumnFactory.set_set", &KabaListViewColumnFactoryWrapper::set_set);
		e->link_class_func("ListView.ColumnFactory.set_select", &KabaListViewColumnFactoryWrapper::set_select);

		e->declare_class_size("ListView", sizeof(xhui::ListView));
		e->link_class_func("ListView.column_factory", &KabaListViewWrapper::column_factory);
	}


	{
		xhui::Panel panel("");
		e->declare_class_size("Panel", sizeof(xhui::Panel));
		e->declare_class_element("Panel.propagate_events", &xhui::Panel::propagate_events);
		//	e->declare_class_element("Panel.win", &xhui::Panel::win);
		e->link_class_func("Panel.__init__:Panel", &kaba::generic_init<xhui::Panel>);
		e->link_class_func("Panel.__init__:Panel:string", &kaba::generic_init_ext<xhui::Panel, const string&>);
		e->link_virtual("Panel.__delete__", &kaba::generic_virtual<KabaPanelWrapper>::__delete__, &panel);
		//e->link_class_func("Panel.set_border_width", &xhui::Panel::set_border_width);
		//e->link_class_func("Panel.set_decimals", &xhui::Panel::set_decimals);
		e->link_class_func("Panel.activate", &xhui::Panel::activate);
		//e->link_class_func("Panel.is_active", &xhui::Panel::is_active);
		e->link_class_func("Panel.from_source", &xhui::Panel::from_source);
		e->link_class_func("Panel.from_resource", (void(xhui::Panel::*)(const string&))&xhui::Panel::from_resource);
		e->link_class_func("Panel.add_control", &xhui::Panel::add_control);
		e->link_class_func("Panel.embed", &xhui::Panel::embed);
		e->link_class_func("Panel.unembed", &xhui::Panel::unembed);
		e->link_class_func("Panel.set_target", &xhui::Panel::set_target);
		e->link_class_func("Panel.set_string", &xhui::Panel::set_string);
		e->link_class_func("Panel.add_string", &xhui::Panel::add_string);
		e->link_class_func("Panel.get_string", &xhui::Panel::get_string);
		e->link_class_func("Panel.set_float", &xhui::Panel::set_float);
		e->link_class_func("Panel.get_float", &xhui::Panel::get_float);
		e->link_class_func("Panel.enable", &xhui::Panel::enable);
		//	e->link_class_func("Panel.is_enabled", &xhui::Panel::is_enabled);
		e->link_class_func("Panel.check", &xhui::Panel::check);
		e->link_class_func("Panel.is_checked", &xhui::Panel::is_checked);
		//	e->link_class_func("Panel.hide_control", &xhui::Panel::hide_control);
		//	e->link_class_func("Panel.delete_control", &xhui::Panel::remove_control);
		e->link_class_func("Panel.set_int", &xhui::Panel::set_int);
		e->link_class_func("Panel.get_int", &xhui::Panel::get_int);
		e->link_class_func("Panel.set_color", &xhui::Panel::set_color);
		e->link_class_func("Panel.get_color", &xhui::Panel::get_color);
		e->link_class_func("Panel.set_selection", &xhui::Panel::set_selection);
		e->link_class_func("Panel.get_selection", &xhui::Panel::get_selection);
		//	e->link_class_func("Panel.set_image", &xhui::Panel::set_image);
		e->link_class_func("Panel.set_cell", &xhui::Panel::set_cell);
		e->link_class_func("Panel.get_cell", &xhui::Panel::get_cell);
		e->link_class_func("Panel.set_options", &xhui::Panel::set_options);
		e->link_class_func("Panel.reset", &xhui::Panel::reset);
		e->link_class_func("Panel.redraw", &xhui::Panel::redraw);
		//	e->link_class_func("Panel.expand", &xhui::Panel::expand_row);
		e->link_class_func("Panel.expand", &xhui::Panel::expand);
		//	e->link_class_func("Panel.is_expanded", &xhui::Panel::is_expanded);
		e->link_class_func("Panel.get_control", &xhui::Panel::get_control);
		e->link_class_func("Panel.open_dialog", &xhui::Panel::open_dialog);

		e->link_class_func("Panel.set_visible", &xhui::Panel::set_visible);

		e->link_class_func("Panel.event", &KabaPanelWrapper::_kaba_event);
		e->link_class_func("Panel.event_x", &KabaPanelWrapper::_kaba_event_x);
	//	e->link_class_func("Panel.event_xp", &KabaPanelWrapper::_kaba_event_xp);
		e->link_class_func("Panel.remove_event_handler", &xhui::Panel::remove_event_handler);
		e->link_class_func("Panel.get_event", &xhui::Panel::get_event);

		e->link_virtual("Panel._draw", &xhui::Panel::_draw, &panel);
		e->link_virtual("Panel.negotiate_area", &xhui::Panel::negotiate_content_area, &panel);
		e->link_virtual("Panel.get_content_min_size", &xhui::Panel::get_content_min_size, &panel);
		e->link_virtual("Panel.get_children", &xhui::Panel::_get_children, &panel);
		e->link_virtual("Panel.add_child", &xhui::Panel::add_child, &panel);
		e->link_virtual("Panel.set_option", &xhui::Panel::set_option, &panel);
	}

	{
		e->declare_class_size("Window.Drag", sizeof(xhui::Window::Drag));
		e->declare_class_element("Window.Drag.title", &xhui::Window::Drag::title);
		e->declare_class_element("Window.Drag.payload", &xhui::Window::Drag::payload);

		xhui::Window win("", 0, 0, xhui::Flags::FAKE);
		e->declare_class_size("Window", sizeof(xhui::Window));
		e->declare_class_element("Window.drag", &xhui::Window::drag);
		e->link_class_func("Window.__init__", &kaba::generic_init_ext<xhui::Window, const string&, int, int>);
		e->link_virtual("Window.__delete__", &xhui::Window::__delete__, &win);
		e->link_class_func("Window.destroy", &xhui::Window::request_destroy);
		/*	e->link_class_func("Window.show", &xhui::Window::show);
			e->link_class_func("Window.hide", &xhui::Window::hide);
			e->link_class_func("Window.set_menu", &xhui::Window::set_menu);
			e->link_class_func("Window.toolbar", &xhui::Window::get_toolbar);*/
		e->link_class_func("Window.set_maximized", &xhui::Window::maximize);
		e->link_class_func("Window.is_maximized", &xhui::Window::is_maximized);
		//	e->link_class_func("Window.is_minimized", &xhui::Window::is_minimized);
		//	e->link_class_func("Window.set_id", &xhui::Window::set_id);
		//	e->link_class_func("Window.set_fullscreen", &xhui::Window::set_fullscreen);
		e->link_class_func("Window.set_title", &xhui::Window::set_title);
		e->link_class_func("Window.set_position", &xhui::Window::set_position);
		/*	e->link_class_func("Window.set_size", &xhui::Window::set_size);
			e->link_class_func("Window.get_size", &xhui::Window::get_size);
			e->link_class_func("Window.set_cursor_pos", &xhui::Window::set_cursor_pos);
			e->link_class_func("Window.get_mouse", &xhui::Window::get_mouse);
			e->link_class_func("Window.get_key", &xhui::Window::get_key);*/
		//	e->link_virtual("Window.on_close_request", &xhui::Window::on_close_request, &win);
		e->link_class_func("Window.redraw", &xhui::Window::redraw);
		e->link_class_func("Window.set_key_code", &xhui::Window::set_key_code);
		e->link_class_func("Window.request_destroy", &xhui::Window::request_destroy);
		e->link_class_func("Window.set_mouse_mode", &xhui::Window::set_mouse_mode);
		e->link_class_func("Window.get_mouse_position", &xhui::Window::mouse_position);
		e->link_class_func("Window.get_mouse_delta", &xhui::Window::mouse_delta);
		e->link_class_func("Window.get_scroll", &xhui::Window::get_scroll);
		e->link_class_func("Window.get_key_code", &xhui::Window::get_key_code);
		e->link_class_func("Window.is_key_pressed", &xhui::Window::is_key_pressed);
		e->link_class_func("Window.left_button", &KabaWindowWrapper::left_button);
		e->link_class_func("Window.middle_button", &KabaWindowWrapper::middle_button);
		e->link_class_func("Window.right_button", &KabaWindowWrapper::right_button);
		e->link_class_func("Window.start_drag", &xhui::Window::start_drag);
	}

	{
		xhui::Dialog dlg("", 0, 0, nullptr);
		e->declare_class_size("Dialog", sizeof(xhui::Dialog));
		e->link_class_func("Dialog.__init__", &kaba::generic_init_ext<xhui::Dialog, const string&, int, int, xhui::Panel*, xhui::DialogFlags>);
		e->link_virtual("Dialog.__delete__", &xhui::Dialog::__delete__, &dlg);
		e->link_class_func("Dialog.request_destroy", &xhui::Dialog::request_destroy);
		e->link_class_func("Dialog.set_title", &xhui::Dialog::set_title);
	}


	xhui::Painter painter(nullptr, nullptr, rect::ID, rect::ID);
	e->declare_class_element("Painter._area", &xhui::Painter::_area);
	e->declare_class_element("Painter.native_area", &xhui::Painter::native_area);
	e->declare_class_element("Painter.ui_scale", &xhui::Painter::ui_scale);
	e->link_func("Painter.__init__", &_dummy); // dummy
	e->link_virtual("Painter.__delete__", &kaba::generic_virtual<xhui::Painter>::__delete__, &painter);


	// user interface
//	e->link_func("set_idle_function", &hui_set_idle_function_kaba);
	e->link_func("run_later", &hui_run_later_kaba);
	e->link_func("run_repeated", &hui_run_repeated_kaba);
	e->link_func("cancel_runner", &xhui::cancel_runner);
	e->link_func("run", &xhui::run);
	e->link_func("fly", &xhui::fly);
	e->link_func("fly_and_wait", &xhui::fly_and_wait);

	/*e->link_func("HuiAddKeyCode", &xhui::AddKeyCode);
	e->link_func("HuiAddCommand", &xhui::AddCommand);*/
//	e->link_func("do_single_main_loop", &xhui::Application::do_single_main_loop);
//	e->link_func("file_dialog_dir", &xhui::file_dialog_dir);
#if 0
	e->link_func("question_box", &xhui::question_box);
	e->link_func("info_box", &xhui::info_box);
	e->link_func("error_box", &xhui::error_box);
	e->link_func("create_menu_from_source", &xhui::create_menu_from_source);
	e->link_func("get_key_name", &xhui::get_key_code_name);
//	e->link_func("get_key_char", &xhui::GetKeyChar);

	e->link_func("open_document", &xhui::open_document);
	e->link_func("make_gui_image", &xhui::set_image);
#endif
	e->link_func("set_property", &xhui::Application::set_property);

	e->link_func("texture_to_image", &xhui::texture_to_image);

	e->link_func("create_resource_menu", &xhui::create_resource_menu);

	e->link_func("file_dialog", &xhui::FileSelectionDialog::ask);
	e->link_func("file_dialog_open", &xhui::FileSelectionDialog::ask_open);
	e->link_func("file_dialog_save", &xhui::FileSelectionDialog::ask_save);
	e->link_func("color_dialog", &xhui::ColorSelectionDialog::ask);


	e->link_func("clipboard.paste", &xhui::clipboard::paste);
	e->link_func("clipboard.copy", &xhui::clipboard::copy);


	e->declare_class_size("Event", sizeof(xhui::InputState));
//	e->declare_class_element("Event.id", &xhui::Event::id);
//	e->declare_class_element("Event.message", &xhui::Event::message);
	e->declare_class_element("Event.mouse_position", &xhui::InputState::m);
	e->declare_class_element("Event.mouse_delta", &xhui::InputState::d);
	e->declare_class_element("Event.pressure", &xhui::InputState::pressure);
	e->declare_class_element("Event.scroll", &xhui::InputState::scroll);
	e->declare_class_element("Event.key_code", &xhui::InputState::key_code);
	e->declare_class_element("Event.key_char", &xhui::InputState::key_char);
//	e->declare_class_element("Event.width", &xhui::InputState::width);
//	e->declare_class_element("Event.height", &xhui::InputState::height);
	e->declare_class_element("Event.left_button", &xhui::InputState::lbut);
	e->declare_class_element("Event.middle_button", &xhui::InputState::mbut);
	e->declare_class_element("Event.right_button", &xhui::InputState::rbut);
	e->declare_class_element("Event.row", &xhui::InputState::row);
	e->declare_class_element("Event.column", &xhui::InputState::column);


	e->declare_class_size("Resource", sizeof(xhui::Resource));
	e->link_class_func("Resource.show", &xhui::Resource::show);
	e->link_class_func("Resource.str", &xhui::Resource::to_string);
	e->link_class_func("Resource._options_str", &xhui::Resource::_options_str);
	e->link_class_func("Resource.value", &xhui::Resource::value);

	e->link_func("parse_resource", &xhui::parse_resource);

#if 0
	// key ids (int)
	add_enum("KEY_CONTROL", TypeInt32, hui::KEY_CONTROL);
	add_enum("KEY_LEFT_CONTROL", TypeInt32, hui::KEY_LCONTROL);
	add_enum("KEY_RIGHT_CONTROL", TypeInt32, hui::KEY_RCONTROL);
	add_enum("KEY_SHIFT", TypeInt32, hui::KEY_SHIFT);
	add_enum("KEY_LEFT_SHIFT", TypeInt32, hui::KEY_LSHIFT);
	add_enum("KEY_RIGHT_SHIFT", TypeInt32, hui::KEY_RSHIFT);
	add_enum("KEY_ALT", TypeInt32, hui::KEY_ALT);
	add_enum("KEY_LEFT_ALT", TypeInt32, hui::KEY_LALT);
	add_enum("KEY_RIGHT_ALT", TypeInt32, hui::KEY_RALT);
	add_enum("KEY_PLUS", TypeInt32, hui::KEY_PLUS);
	add_enum("KEY_MINUS", TypeInt32, hui::KEY_MINUS);
	add_enum("KEY_FENCE", TypeInt32, hui::KEY_FENCE);
	add_enum("KEY_END", TypeInt32, hui::KEY_END);
	add_enum("KEY_PAGE_UP", TypeInt32, hui::KEY_PAGE_UP);
	add_enum("KEY_PAGE_DOWN", TypeInt32, hui::KEY_PAGE_DOWN);
	add_enum("KEY_UP", TypeInt32, hui::KEY_UP);
	add_enum("KEY_DOWN", TypeInt32, hui::KEY_DOWN);
	add_enum("KEY_LEFT", TypeInt32, hui::KEY_LEFT);
	add_enum("KEY_RIGHT", TypeInt32, hui::KEY_RIGHT);
	add_enum("KEY_RETURN", TypeInt32, hui::KEY_RETURN);
	add_enum("KEY_ESCAPE", TypeInt32, hui::KEY_ESCAPE);
	add_enum("KEY_INSERT", TypeInt32, hui::KEY_INSERT);
	add_enum("KEY_DELETE", TypeInt32, hui::KEY_DELETE);
	add_enum("KEY_SPACE", TypeInt32, hui::KEY_SPACE);
	add_enum("KEY_F1", TypeInt32, hui::KEY_F1);
	add_enum("KEY_F2", TypeInt32, hui::KEY_F2);
	add_enum("KEY_F3", TypeInt32, hui::KEY_F3);
	add_enum("KEY_F4", TypeInt32, hui::KEY_F4);
	add_enum("KEY_F5", TypeInt32, hui::KEY_F5);
	add_enum("KEY_F6", TypeInt32, hui::KEY_F6);
	add_enum("KEY_F7", TypeInt32, hui::KEY_F7);
	add_enum("KEY_F8", TypeInt32, hui::KEY_F8);
	add_enum("KEY_F9", TypeInt32, hui::KEY_F9);
	add_enum("KEY_F10", TypeInt32, hui::KEY_F10);
	add_enum("KEY_F11", TypeInt32, hui::KEY_F11);
	add_enum("KEY_F12", TypeInt32, hui::KEY_F12);
	add_enum("KEY_0", TypeInt32, hui::KEY_0);
	add_enum("KEY_1", TypeInt32, hui::KEY_1);
	add_enum("KEY_2", TypeInt32, hui::KEY_2);
	add_enum("KEY_3", TypeInt32, hui::KEY_3);
	add_enum("KEY_4", TypeInt32, hui::KEY_4);
	add_enum("KEY_5", TypeInt32, hui::KEY_5);
	add_enum("KEY_6", TypeInt32, hui::KEY_6);
	add_enum("KEY_7", TypeInt32, hui::KEY_7);
	add_enum("KEY_8", TypeInt32, hui::KEY_8);
	add_enum("KEY_9", TypeInt32, hui::KEY_9);
	add_enum("KEY_A", TypeInt32, hui::KEY_A);
	add_enum("KEY_B", TypeInt32, hui::KEY_B);
	add_enum("KEY_C", TypeInt32, hui::KEY_C);
	add_enum("KEY_D", TypeInt32, hui::KEY_D);
	add_enum("KEY_E", TypeInt32, hui::KEY_E);
	add_enum("KEY_F", TypeInt32, hui::KEY_F);
	add_enum("KEY_G", TypeInt32, hui::KEY_G);
	add_enum("KEY_H", TypeInt32, hui::KEY_H);
	add_enum("KEY_I", TypeInt32, hui::KEY_I);
	add_enum("KEY_J", TypeInt32, hui::KEY_J);
	add_enum("KEY_K", TypeInt32, hui::KEY_K);
	add_enum("KEY_L", TypeInt32, hui::KEY_L);
	add_enum("KEY_M", TypeInt32, hui::KEY_M);
	add_enum("KEY_N", TypeInt32, hui::KEY_N);
	add_enum("KEY_O", TypeInt32, hui::KEY_O);
	add_enum("KEY_P", TypeInt32, hui::KEY_P);
	add_enum("KEY_Q", TypeInt32, hui::KEY_Q);
	add_enum("KEY_R", TypeInt32, hui::KEY_R);
	add_enum("KEY_S", TypeInt32, hui::KEY_S);
	add_enum("KEY_T", TypeInt32, hui::KEY_T);
	add_enum("KEY_U", TypeInt32, hui::KEY_U);
	add_enum("KEY_V", TypeInt32, hui::KEY_V);
	add_enum("KEY_W", TypeInt32, hui::KEY_W);
	add_enum("KEY_X", TypeInt32, hui::KEY_X);
	add_enum("KEY_Y", TypeInt32, hui::KEY_Y);
	add_enum("KEY_Z", TypeInt32, hui::KEY_Z);
	add_enum("KEY_BACKSPACE", TypeInt32, hui::KEY_BACKSPACE);
	add_enum("KEY_TAB", TypeInt32, hui::KEY_TAB);
	add_enum("KEY_HOME", TypeInt32, hui::KEY_HOME);
	add_enum("KEY_NUM_0", TypeInt32, hui::KEY_NUM_0);
	add_enum("KEY_NUM_1", TypeInt32, hui::KEY_NUM_1);
	add_enum("KEY_NUM_2", TypeInt32, hui::KEY_NUM_2);
	add_enum("KEY_NUM_3", TypeInt32, hui::KEY_NUM_3);
	add_enum("KEY_NUM_4", TypeInt32, hui::KEY_NUM_4);
	add_enum("KEY_NUM_5", TypeInt32, hui::KEY_NUM_5);
	add_enum("KEY_NUM_6", TypeInt32, hui::KEY_NUM_6);
	add_enum("KEY_NUM_7", TypeInt32, hui::KEY_NUM_7);
	add_enum("KEY_NUM_8", TypeInt32, hui::KEY_NUM_8);
	add_enum("KEY_NUM_9", TypeInt32, hui::KEY_NUM_9);
	add_enum("KEY_NUM_PLUS", TypeInt32, hui::KEY_NUM_ADD);
	add_enum("KEY_NUM_MINUS", TypeInt32, hui::KEY_NUM_SUBTRACT);
	add_enum("KEY_NUM_MULTIPLY", TypeInt32, hui::KEY_NUM_MULTIPLY);
	add_enum("KEY_NUM_DIVIDE", TypeInt32, hui::KEY_NUM_DIVIDE);
	add_enum("KEY_NUM_COMMA", TypeInt32, hui::KEY_NUM_COMMA);
	add_enum("KEY_NUM_ENTER", TypeInt32, hui::KEY_NUM_ENTER);
	add_enum("KEY_COMMA", TypeInt32, hui::KEY_COMMA);
	add_enum("KEY_DOT", TypeInt32, hui::KEY_DOT);
	add_enum("KEY_LESS", TypeInt32, hui::KEY_LESS);
	add_enum("KEY_SZ", TypeInt32, hui::KEY_SZ);
	add_enum("KEY_AE", TypeInt32, hui::KEY_AE);
	add_enum("KEY_OE", TypeInt32, hui::KEY_OE);
	add_enum("KEY_UE", TypeInt32, hui::KEY_UE);
	add_enum("NUM_KEYS", TypeInt32,hui::NUM_KEYS);
	add_enum("KEY_ANY", TypeInt32, hui::KEY_ANY);
#endif

	e->declare_enum("FontFlags.NONE", xhui::FontFlags::None);
	e->declare_enum("FontFlags.BOLD", xhui::FontFlags::Bold);
	e->declare_enum("FontFlags.ITALIC", xhui::FontFlags::Italic);
	e->declare_enum("FontFlags.UNDERLINE", xhui::FontFlags::Underline);
	e->declare_enum("FontFlags.ERROR", xhui::FontFlags::Error);


	e->declare_class_size("Theme", sizeof(xhui::Theme));
	e->declare_class_element("Theme.font_size", &xhui::Theme::font_size);
	e->declare_class_element("Theme.font_size_small", &xhui::Theme::font_size_small);
	e->declare_class_element("Theme.font_size_big", &xhui::Theme::font_size_big);
	e->declare_class_element("Theme.background", &xhui::Theme::background);
	e->declare_class_element("Theme.background_button", &xhui::Theme::background_button);
	e->declare_class_element("Theme.background_button_primary", &xhui::Theme::background_button_primary);
	e->declare_class_element("Theme.background_button_primary_hover", &xhui::Theme::background_button_primary_hover);
	e->declare_class_element("Theme.background_button_primary_active", &xhui::Theme::background_button_primary_active);
	e->declare_class_element("Theme.background_button_danger", &xhui::Theme::background_button_danger);
	e->declare_class_element("Theme.background_button_danger_hover", &xhui::Theme::background_button_danger_hover);
	e->declare_class_element("Theme.background_button_danger_active", &xhui::Theme::background_button_danger_active);
	e->declare_class_element("Theme.background_header", &xhui::Theme::background_header);
	e->declare_class_element("Theme.background_header_button", &xhui::Theme::background_header_button);
	e->declare_class_element("Theme.background_hover", &xhui::Theme::background_active);
	e->declare_class_element("Theme.background_low", &xhui::Theme::background_low);
	e->declare_class_element("Theme.background_low_hover", &xhui::Theme::background_low_hover);
	e->declare_class_element("Theme.background_low_selected", &xhui::Theme::background_low_selected);
	e->declare_class_element("Theme.text", &xhui::Theme::text);
	e->declare_class_element("Theme.text_label", &xhui::Theme::text_label);
	e->declare_class_element("Theme.text_disabled", &xhui::Theme::text_disabled);
	e->declare_class_element("Theme.text_link", &xhui::Theme::text_link);
	e->declare_class_element("Theme.border", &xhui::Theme::border);
	e->declare_class_element("Theme.background", &xhui::Theme::background);
	e->link_class_func("Theme.background_raised", &xhui::Theme::background_raised);

	e->link("app_config", &xhui::config);
	e->link("theme", &xhui::Theme::_default);

	e->link_func("create_control", &xhui::create_control);
}


