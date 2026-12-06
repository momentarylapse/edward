//
// Created by michi on 19.01.25.
//

#include "EdwardWindow.h"
#include "Mode.h"
#include "MaterialPreviewManager.h"
#include "multiview/ActionController.h"
#include "DrawingHelper.h"
#include "multiview/MultiView.h"
#include "DocumentSession.h"
#include "dialogs/DocumentSwitcher.h"
#include "dialogs/ProjectPanel.h"
#include "dialogs/SettingsDialog.h"
#include <lib/base/iter.h>
#include <lib/xhui/xhui.h>
#include <lib/xhui/Painter.h>
//#include <lib/xhui/Context.h>
#include <lib/xhui/Dialog.h>
#include <lib/xhui/Theme.h>
#include <lib/xhui/controls/DrawingArea.h>
#include <lib/xhui/controls/Toolbar.h>
#include <lib/xhui/controls/MenuBar.h>
#include <lib/xhui/dialogs/FileSelectionDialog.h>
#include <lib/xhui/dialogs/QuestionDialog.h>
#include <lib/xhui/dialogs/AboutDialog.h>
#include <lib/os/msg.h>
#include <lib/os/app.h>
#include <lib/yrenderer/Renderer.h>
#include <lib/yrenderer/Context.h>
#include <lib/yrenderer/helper/LineHelper.h>
#include <lib/ygraphics/ShaderManager.h>
#include <y/EngineData.h>
#include <y/helper/ResourceManager.h>
#include <y/plugins/PluginManager.h>
#include <storage/Storage.h>
#include <stuff/PluginManager.h>
#include <lib/history/Data.h>
#include <Session.h>
#include <cmath>

#include "lib/coding/highlight/BaseParser.h"
#include "lib/xhui/controls/ListView.h"


namespace xhui {
	string create_rounded_icon(int N, const color& c);
}

extern string AppName;

Session* session;

void ExternalModelCleanup(Model *m) {}

string nice_path(const Path& p) {
	string home = str(os::app::home_directory);
	if (str(p).head(home.num) == home)
		return "~" + str(p).sub_ref(home.num);
	return str(p);
}

class LogPanel: public obs::Node<xhui::Panel> {
public:
	Session* session;
	Array<coding::Error> errors;
	string icon_error;

	LogPanel(EdwardWindow* window) : obs::Node<Panel>("log-panel") {
		//editor_window = window;
		session = window->session.get();
		from_source(R"foodelim(
Panel log-panel 'Log'
	ListView list 'icon\\message\\file' nobar height=120 margintop=8
)foodelim");

		icon_error = xhui::create_rounded_icon(12, color::from_hsb(0, 1, 0.6f));

		auto list = (xhui::ListView*)get_control("list");
		list->column_factories[0].f_create = [] (const string& _id) {
			return xhui::create_control("Image", "!padding=4", _id);
		};
		list->column_factories[0].f_set = [] (Control* c, const string& t) {
			c->set_option("image", t);
		};
		list->column_factories[1].f_create = [] (const string& _id) {
			return xhui::create_control("Label", "!padding=2,bold,monospace", _id);
		};
		list->column_factories[2].f_create = [] (const string& _id) {
			return xhui::create_control("Label", "!padding=2,markup", _id);
		};

		session->out_errors_clear >> create_sink([this] {
			errors.clear();
			reset("list");
			set_visible(id, false);
		});
		session->out_error_found >> create_data_sink<coding::Error>([this] (const coding::Error& e) {
			errors.add(e);
			set_visible(id, true);
			const auto& l = e.locations.back();
			add_string("list", format("%s\\%s\\<span alpha='20%%'>%s: line %d</span>", icon_error, e.message, nice_path(l.filename), l.line + 1));
		});
		event("list", [this] {
			int n = get_int("list");
			if (n >= 0 and n < errors.num) {
				const auto& e = errors[n];
				const auto& l = e.locations.back();
				session->universal_edit(FD_SCRIPT, l.filename, false, l.offset);
			}
		});
		set_visible(id, false);
	}
};

EdwardWindow::EdwardWindow(xfer<Session> _session) : obs::Node<xhui::Window>(AppName, 1024, 768),
	in_redraw(this, [this] {
		request_redraw();
	}),
	in_data_selection_changed(this, [this] {
		//msg_write("SEL CHANGED");
		request_redraw();
		update_menu();
	}),
	in_data_changed(this, [this] {
		//msg_write("DATA CHANGED");
		//session->cur_mode->on_set_multi_view();
		//session->cur_mode->multi_view->force_redraw();
		request_redraw();
		update_menu();
	}),
	in_action_failed(this, [this] (const string& message) {
		auto am = cur_mode()->get_data()->action_manager;
		session->error(format("Action failed: %s\nReason: %s", "???", message));
	}),
	in_saved(this, [this] {
		session->info("Saved!");
		update_menu();
	})
{
	maximize(true);
	session = _session;

	from_source(R"foodelim(
Window x '' padding=0
	Grid grid '' spacing=0
		Grid ? '' spacing=0
			MenuBar menu '' main expandx
			MenuBar project-menu '' main
		---|
		Toolbar toolbar '' main expandx
		---|
		Overlay ? ''
			Grid main-grid '' spacing=0
				.
				Grid document-grid '' spacing=0
					TabControl tab 'a' nobar
					---|
					.
			DrawingArea overlay-area '' ignorehover
)foodelim");

#ifdef OS_MAC
	int mod = xhui::KEY_SUPER;
	int key_next_doc = xhui::KEY_TAB + xhui::KEY_ALT;//xhui::KEY_CONTROL;
#else
	int mod = xhui::KEY_CONTROL;
	int key_next_doc = xhui::KEY_TAB + xhui::KEY_CONTROL;
#endif

	set_key_code("new", mod + xhui::KEY_N);
	set_key_code("open", mod + xhui::KEY_O);
	set_key_code("save", mod + xhui::KEY_S);
	set_key_code("save-as", mod + xhui::KEY_SHIFT + xhui::KEY_S);
	set_key_code("close-document", mod + xhui::KEY_W);
	set_key_code("exit", mod + xhui::KEY_Q);
	set_key_code("undo", mod + xhui::KEY_Z);
	set_key_code("redo", mod + xhui::KEY_Y);
	set_key_code("copy", mod + xhui::KEY_C);
	set_key_code("paste", mod + xhui::KEY_V);
#ifdef OS_MAC
	set_key_code("delete", xhui::KEY_BACKSPACE);
#else
	set_key_code("delete", xhui::KEY_DELETE);
#endif
	set_key_code("select_all", mod + xhui::KEY_A);
	set_key_code("execute-plugin", mod + xhui::KEY_RETURN);
	set_key_code("next-document", key_next_doc);
	set_key_code("previous-document", key_next_doc + xhui::KEY_SHIFT);

	set_key_code("view_push", xhui::KEY_PAGE_UP);
	set_key_code("view_pop", xhui::KEY_PAGE_DOWN);

	menu_bar = (xhui::MenuBar*)get_control("menu");
	tool_bar = (xhui::Toolbar*)get_control("toolbar");
	project_menu_bar = (xhui::MenuBar*)get_control("project-menu");

	Array<string> ids = {"new", "open", "save", "save-as", "exit", "undo", "redo", "copy", "paste", "delete", "view_push", "view_pop"};
	for (const string& id: ids)
		event(id, [this, id=id] {
			if (auto m = cur_mode())
				m->on_command(id);
		});

	event_xp(id, xhui::event_id::Initialize, [this] (Painter* p) {
		auto pp = (xhui::Painter*)p;
		session->ctx = yrenderer::api_init_xhui(pp);
		session->resource_manager = new ResourceManager(session->ctx, session->project_dir | "Objects", session->project_dir | "Maps",
			{session->project_dir | "Textures"}, {session->project_dir | "Materials"},
			{session->project_dir | "Materials", os::app::directory_static | "shader"});
		session->ctx->texture_manager = session->resource_manager->texture_manager;
		session->ctx->shader_manager = session->resource_manager->shader_manager;
		session->ctx->material_manager = session->resource_manager->material_manager;
		session->ctx->shader_manager->default_shader = "default.shader";
		session->drawing_helper = new DrawingHelper(session->ctx, pp->context);
		session->line_helper = new yrenderer::LineHelper;
		session->material_preview_manager = new MaterialPreviewManager(session.get());
		try {
			REQUIRED(session->ctx->load_shader_module("module-basic-data.shader"));
			REQUIRED(session->ctx->load_shader_module("module-basic-interface.shader"));
			REQUIRED(session->ctx->load_shader_module("module-vertex-default.shader"));
			REQUIRED(session->ctx->load_shader_module("module-vertex-animated.shader"));
			REQUIRED(session->ctx->load_shader_module("module-light-sources-default.shader"));
			REQUIRED(session->ctx->load_shader_module("module-shadows-pcf.shader"));
			REQUIRED(session->ctx->load_shader_module("module-lighting-pbr.shader"));
			REQUIRED(session->ctx->load_shader_module("module-fog-simple.shader"));
			REQUIRED(session->ctx->load_shader_module("forward/module-surface.shader"));
		} catch(Exception& e) {
			msg_error(e.message());
		}
		PluginManager::init_basic();
		PluginManager::default_resource_manager = session->resource_manager;

		engine.file_errors_are_critical = false;
		engine.ignore_missing_files = true;
		engine.resource_manager = session->resource_manager;

		xhui::run_later(0.01f, [this] {
			session->promise_started(session.get());
		});
	});
	event_xp(id, xhui::event_id::JustBeforeDraw, [this] (Painter* p) {
		session->material_preview_manager->update();
		session->line_helper->start_frame(p->ui_scale.y);
	});
	event_xp("overlay-area", xhui::event_id::Draw, [this] (Painter* p) {
		p->set_color(White);
		p->set_font_size(xhui::Theme::_default.font_size * 1.5f);
		for (const auto& [i, m]: enumerate(session->messages)) {
			vec2 pos = area.center() + vec2(0, 40*(float)i);
			if (m.type == Session::Message::Type::ERROR)
				drawing2d::draw_boxed_str(p, pos, m.message, 0, drawing2d::Style::ERROR);
			else if (m.type == Session::Message::Type::WARNING)
				drawing2d::draw_boxed_str(p, pos, m.message, 0, drawing2d::Style::WARNING);
			else //if (m.type == Session::Message::Type::INFO)
				drawing2d::draw_boxed_str(p, pos, m.message, 0);
		}
	});
	event("model_new", [this] {
		session->universal_new(FD_MODEL);
	});
	event("material_new", [this] {
		session->universal_new(FD_MATERIAL);
	});
	event("world_new", [this] {
		session->universal_new(FD_WORLD);
	});
	event("select_all", [this] {
		if (auto m = cur_mode())
			if (auto mv = m->multi_view)
				mv->select_all();
	});
	event("select_none", [this] {
		if (auto m = cur_mode())
			if (auto mv = m->multi_view)
				mv->clear_selection();
	});
	event("invert_selection", [this] {
		if (auto m = cur_mode())
			if (auto mv = m->multi_view)
				mv->invert_selection();
	});
	event("execute-plugin", [this] {
		xhui::FileSelectionDialog::ask(this, "Execute plugin", session->plugin_manager->directory, {}).then( [this] (const Path& path) {
			session->plugin_manager->execute(path);
		});
	});
	event("next-document", [this] {
		if (switcher) {
			switcher->next();
		} else {
			switcher = new DocumentSwitcher(this);
			open_dialog(switcher);
		}
	});
	event("previous-document", [this] {
		if (switcher) {
			switcher->previous();
		} else {
			switcher = new DocumentSwitcher(this);
			open_dialog(switcher);
		}
	});
	event("what_the_fuck", [this] {
		xhui::AboutDialog::show(this);
	});
	event("close-document", [this] {
		auto m = cur_mode();
		if (!m)
			return;
		if (m->is_save_state()) {
			session->close_doc(session->cur_doc);
		} else xhui::QuestionDialog::ask(this, "Question", "You have unsaved changes. Do you want to save?").then([this, m] (xhui::Answer a) {
			if (a == xhui::Answer::Yes)
				session->storage->auto_save(m->get_data()).then([this] {
					session->close_doc(session->cur_doc);
				});
			else if (a == xhui::Answer::No)
				session->close_doc(session->cur_doc);
		});
	});
	event("settings", [this] {
		open_dialog(new SettingsDialog(this));
	});
	auto quit = [this] {
		auto m = cur_mode();
		if (!m)
			return;
		if (m->is_save_state())
			request_destroy();
		else xhui::QuestionDialog::ask(this, "Question", "You have unsaved changes. Do you want to save?").then([this, m] (xhui::Answer a) {
			if (a == xhui::Answer::Yes)
				session->storage->auto_save(m->get_data()).then([this] {
					request_destroy();
				});
			else if (a == xhui::Answer::No)
				request_destroy();
		});
	};
	event_x(id, xhui::event_id::Close, quit);
	event("exit", quit);

	auto update_project_menu = [this] {
		auto sub = new xhui::Menu;
		if (session->project_dir)
			sub->add_item("project-dir", nice_path(session->project_dir));
		sub->enable("project-dir", false);
		sub->add_item("project-settings", "Project settings..");
		sub->add_item("import-project", "Import project..");
		sub->add_item("create-project", "New project..");
		auto mm = new xhui::Menu;
		if (session->project_dir)
			mm->add_item_menu("project", "[" + session->project_dir.basename() + "]", sub);
		else
			mm->add_item_menu("project", "Project", sub);
		project_menu_bar->set_menu(mm);
	};
	update_project_menu();
	session->out_project_loaded >> create_sink(update_project_menu);
	session->out_document_switched >> create_sink([this] {
		update_menu();
	});
	session->out_mode_switched >> create_sink([this] {
		update_menu();
		request_redraw();
	});

	project_panel = new ProjectPanel(this);
	embed("main-grid", 0, 0, project_panel.get());

	log_panel = new LogPanel(this);
	embed("document-grid", 0, 1, log_panel.get());


	/*xhui::run_repeated(0.5f, [this] {
		request_redraw();
	});*/
}

EdwardWindow::~EdwardWindow() = default;

void EdwardWindow::on_key_down(int key) {
}

void EdwardWindow::on_key_up(int key_code) {
	int key = key_code & 0xff;
	if ((key == xhui::KEY_LCONTROL or key == xhui::KEY_LALT) and switcher) {
		switcher->request_destroy();
		switcher = nullptr;
	}
}

void EdwardWindow::update_menu() {
	auto m = cur_mode();
	if (!m)
		return;
	enable("undo", m->is_undoable());
	enable("redo", m->is_redoable());


	string prefix = m->is_save_state() ? "" : "*";
	set_title(format("%s%s  - [%s]", prefix, session->cur_doc->filename().relative_to(session->storage->root_dir), nice_path(session->storage->root_dir)));
}

Mode *EdwardWindow::cur_mode() const {
	if (!session->cur_doc)
		return nullptr;
	return session->cur_doc->cur_mode;
}


