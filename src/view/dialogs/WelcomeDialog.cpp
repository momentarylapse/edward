//
// Created by michi on 12/23/26.
//

#include "WelcomeDialog.h"
#include <SessionManager.h>
#include <Session.h>
#include <lib/os/msg.h>
#include <lib/xhui/controls/ListView.h>
#include <lib/xhui/dialogs/FileSelectionDialog.h>
#include <storage/format/Format.h>

#include "lib/base/algo.h"
#include "lib/os/app.h"
#include "lib/os/filesystem.h"
#include "mode_project/ModeProject.h"

extern string AppName;

string nice_path(const Path& p);

WelcomeDialog::WelcomeDialog() : Window(AppName, 800, 600) {
	from_source(R"foo(
Window ? 'Welcome to edward'
	Grid ? ''
		ListView projects 'a' nobar
		Grid ? '' vertical
			Grid ? ''
				Label ? 'World' right disabled
				Edit new-project-world 'main'
				---|
				Label ? 'Directory' right disabled
				Button new-project-directory ''
			Button new-project 'New project' disabled
			Button find-projects '...' tooltip='Find projects' hidden
			Label ? '' expandy
			Button open-file 'Open file...' expandx
			Button new-model 'New model...'
)foo");

	auto list = (xhui::ListView*)get_control("projects");
	list->column_factories[0].f_create = [] (const string& id) {
		return xhui::create_control("Label", "!markup", id);
	};

	update_project_list();

	event("projects", [this] {
		int n = get_int("projects");
		if (n >= 0) {
			SessionManager::start_session(projects[n].directory);
			request_destroy();
		}
	});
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
		const auto base_dir = os::app::home_directory | "Projects/y";
		auto files = os::fs::search(base_dir, "game.ini", "fr");
		for (const auto& f: files)
			SessionManager::add_project(base_dir | f.parent());

		update_project_list();
	});
}

void WelcomeDialog::update_project_list() {
	projects = SessionManager::list_projects();

	reset("projects");
	for (const auto& p: projects) {
		add_string("projects", format("<span weight='bold' size='big'>%s</span></b>\n<span alpha='50%%' size='small'>%s</span>", p.directory.basename(), nice_path(p.directory)));
	}
}
