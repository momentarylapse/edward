//
// Created by michi on 12/23/26.
//

#include "WelcomeDialog.h"
#include <SessionManager.h>
#include <Session.h>
#include <lib/base/algo.h>
#include <lib/base/iter.h>
#include <lib/base/sort.h>
#include <lib/os/app.h>
#include <lib/os/filesystem.h>
#include <lib/xhui/controls/ListView.h>
#include <lib/xhui/dialogs/FileSelectionDialog.h>
#include <lib/xhui/dialogs/QuestionDialog.h>
#include <storage/format/Format.h>
#include <mode_project/ModeProject.h>
#include <y/EngineData.h>

#include "lib/xhui/Menu.h"
#include "lib/xhui/xhui.h"


extern string AppName;

string nice_path(const Path& p);

class ProjectListItemPanel: public xhui::Panel {
public:
	WelcomeDialog* dlg;
	int index = -1;
	ProjectInfo p;

	ProjectListItemPanel(WelcomeDialog* _dlg, const string& id) : Panel(id) {
		dlg = _dlg;
		from_source(R"foo(
Panel project ''
	Grid ? ''
		Button name '' url big tooltip='Click to open project'
		Label info '' markup
		Label ? '' expandx
		Button menu '...' flat tooltip='Open context menu'
)foo");
		event("name", [this] { on_name(); });
		event("menu", [this] { on_menu(); });
		event("forget", [this] { on_forget(); });
		event("delete", [this] { on_delete(); });
		event("upgrade", [this] { on_upgrade(); });
		event("pull", [this] { on_pull(); });
	}
	void set(int _index) {
		index = _index;
		auto all_projects = SessionManager::list_projects();
		if (index >= 0 and index < all_projects.num)
			p = all_projects[index];
		set_string("name", p.name());

		enable("name", !p.missing());

		string info = "";
		string tooltip = "";
		if (p.missing()) {
			info += "<span color='#cc2222'>MISSING</span>";
			tooltip += "Project directory not found";
		} else if (p.api_version == EngineData::CURRENT_API_VERSION) {
			info += format("<span alpha='50%%' size='small'>v%s</span>", p.api_version);
			tooltip += format("Engine API version: <b>%s</b> (latest)", p.api_version);
		} else {
			info += format("<span color='#cc8022' alpha='50%%' size='small'>v%s</span>", p.api_version);
			tooltip += format("Engine API version: <b>%s</b> (editor uses %s)", p.api_version, EngineData::CURRENT_API_VERSION);
		}
		if (p.git_status == GitStatus::CLEAN) {
			info += "  <span color='#22aa22' size='small'>clean</span>";
			tooltip += "\nGit status: clean";
		} else if (p.git_status == GitStatus::UNCOMMITTED_CHANGES) {
			info += "  <span color='#cc8022' size='small'>uncommitted changes</span>";
			tooltip += "\nGit status: has uncommitted changes";
		} else if (p.git_status == GitStatus::AHEAD_ORIGIN) {
			info += "  <span color='#cc8022' size='small'>ahead</span>";
			tooltip += "\nGit status: clean, but has un-pushed commits";
		} else if (p.git_status == GitStatus::NO_REPOSITORY) {
			info += "  <span alpha='50%%' size='small'>no git</span>";
			tooltip += "\nGit status: not a repository";
		} else {
			info += "  <span alpha='50%%' size='small'>git?</span>";
			tooltip += "\nGit status: unknown";
		}
		info += format("  <span alpha='50%%' size='small'>%s</span>", nice_path(p.directory));
		tooltip += format("\nLocation: %s", nice_path(p.directory));
		set_string("info", info);
		set_tooltip("info", tooltip);
	}

	void on_name() {
		if (p.api_version == EngineData::CURRENT_API_VERSION) {
			SessionManager::start_session(p.directory);
			dlg->request_destroy();
		} else {
			xhui::QuestionDialog::ask(this, "", "Do you want to upgrade the project to the latest API?").then([this] (xhui::Answer answer) {
				if (answer == xhui::Answer::Yes) {
					ModeProject::upgrade_project(p.directory);
					SessionManager::start_session(p.directory);
					dlg->request_destroy();
				} else if (answer == xhui::Answer::No) {
					SessionManager::start_session(p.directory);
					dlg->request_destroy();
				}
			});
		}
	}

	void on_menu() {
		auto m = new xhui::Menu();
		m->add_item("forget", "Forget");
		m->add_item("delete", "Delete");
		m->add_item("upgrade", "Upgrade");
		m->add_item("pull", "Git pull");
		m->open_popup(this);
	}

	void on_forget() {
		SessionManager::remove_project(p.directory);
		xhui::run_later(0.01f, [this] {
			dlg->update_project_list();
		});
	}

	void on_delete() {
		xhui::QuestionDialog::ask(this, nice_path(p.directory), "Permanently delete this project?").then([this] (xhui::Answer answer) {
			if (answer == xhui::Answer::Yes) {
				os::fs::remove(p.directory);
				SessionManager::remove_project(p.directory);
				xhui::run_later(0.01f, [this] {
					dlg->update_project_list();
				});
			}
		});
	}

	void on_upgrade() {
		ModeProject::upgrade_project(p.directory);
		SessionManager::update_project_info(p);
		set(index);
	}

	void on_pull() {
		SessionManager::project_pull(p);
		set(index);
	}
};

WelcomeDialog::WelcomeDialog() : Window(AppName, 500, 600) {
	from_source(R"foo(
Window ? 'Welcome to edward'
	TabControl ? 'Open project\\New project'
		Grid ? '' vertical
			ListView projects 'a' nobar showselection=no
			Grid ? ''
				Button find-projects '...' tooltip='Search for projects'
				Label ? '' expandx
				Button open-file 'Open file...' tooltip='Open a single file. Will also open a project, if the file is inside.'
				Button new-model 'New model...' tooltip='No project, just start modelling'
		Grid ? '' vertical
			Grid ? ''
				Label ? 'World' right disabled
				Edit new-project-world 'main' tooltip='Name of the first world'
				---|
				Label ? 'Directory' right disabled
				Button new-project-directory '' tooltip='Directory of the new project'
			Label ? '' expandy
			Button new-project 'Create project' default disabled
)foo");

	auto list = (xhui::ListView*)get_control("projects");
	list->column_factories[0].f_create = [this] (const string& id) {
		return new ProjectListItemPanel(this, id);
	};
	list->column_factories[0].f_set = [this] (Control* c, const string& t) {
		((ProjectListItemPanel*)c)->set(t._int());
	};

	update_project_list();
	event("new-project-directory", [this] {
		xhui::FileSelectionDialog::ask_directory(this, "Select project directory", new_project_directory, {}).then([this] (const Path& dir) {
			new_project_directory = dir;
			set_string("new-project-directory", nice_path(dir));
			enable("new-project", true);
		});
	});
	event("new-project", [this] {
		string world = get_string("new-project-world");
		ModeProject::create_project(new_project_directory, world);

		SessionManager::start_session(new_project_directory );
		request_destroy();
	});
	event("open-file", [this] {
		xhui::FileSelectionDialog::ask_open(this, "Open file", "", {}).then([this] (const Path& filename) {
			SessionManager::start_session(Path::EMPTY, SessionFlags::NO_PROJECT).then([this, filename] (Session* s) {
				s->universal_edit(filename, false);
				request_destroy();
			});
		});
	});
	event("new-model", [this] {
		SessionManager::start_session(Path::EMPTY, SessionFlags::NO_PROJECT).then([this] (Session* s) {
			s->universal_new(FD_MODEL);
			request_destroy();
		});
	});
	event("find-projects", [this] {
		xhui::FileSelectionDialog::ask_directory(this, "Select base directory", "", {}).then([this] (const Path& base_dir) {
			auto files = os::fs::search(base_dir, "game.ini", "fr");
			for (const auto& f: files)
				SessionManager::add_project(base_dir | f.parent());

			update_project_list();
		});
	});
}

void WelcomeDialog::update_project_list() {
	auto projects = SessionManager::list_projects();

	reset("projects");
	for (const auto& [i, p]: enumerate(projects))
		add_string("projects", str(i));
}
