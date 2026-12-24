//
// Created by michi on 12/23/26.
//

#include "SessionManager.h"
#include "Session.h"
#include <view/EdwardWindow.h>
#include <view/MaterialPreviewManager.h>
#include <view/DocumentSession.h>
#include <stuff/PluginManager.h>
#include <storage/Storage.h>
#include <lib/base/algo.h>
#include <lib/os/app.h>
#include <lib/os/msg.h>
#include <lib/xhui/config.h>
#include <lib/xhui/Window.h>
#include <lib/kaba/kaba.h>
#include <y/helper/ResourceManager.h>

#include "lib/os/date.h"
#include "lib/os/filesystem.h"
#include "mode_project/data/GameIniData.h"


static Array<Session*> all_open_sessions;
static Array<ProjectInfo> all_projects;


SessionFlags operator|(SessionFlags lhs, SessionFlags rhs) {
	return (SessionFlags)((int)lhs | (int)rhs);
}
bool operator&(SessionFlags lhs, SessionFlags rhs) {
	return ((int)lhs & (int)rhs);
}

bool SessionManager::any_session_running() {
	return all_open_sessions.num > 0;
}

Session* SessionManager::create_new_session(SessionFlags flags) {
	auto s = new Session;
	s->kaba_ctx = kaba::Context::create();
	s->storage = new Storage(s);
	if (os::app::installed)
		s->plugin_manager = new edward::PluginManager(s, os::app::directory_static | "plugins");
	else
		s->plugin_manager = new edward::PluginManager(s, os::app::directory_static | ".." | "plugins");

	all_open_sessions.add(s);

	if (flags & SessionFlags::NO_WINDOW) {
		s->resource_manager = new ResourceManager(nullptr, "", "", {}, {}, {});
		s->material_preview_manager = new MaterialPreviewManager(s);
	} else {
		s->_win = new EdwardWindow(s);
		s->win = s->_win.get();
		xhui::fly(s->win).then([s] {
			close_session(s);
		});
	}

	return s;
}

base::future<Session*> SessionManager::start_session(const Path& path, SessionFlags flags) {
	auto s = create_new_session(flags);

	if (path and !(flags & SessionFlags::NO_PROJECT)) {
		s->promise_started.get_future().then([path] (Session* s) {
			const auto dir = Session::guess_root_directory(path.absolute());
			s->load_project(dir);
			Configuration cfg;
			if (const auto r = cfg.load(dir | ".edward.session")) {
				const auto open_docs = cfg.get("open-documents");
				for (const auto& dd: open_docs.as_list()) {
					s->universal_edit(dir | dd.as_dict()["filename"].str(), false);
				}
			}
			if (s->documents.num == 0) {
				GameIniData ini;
				ini.load(dir);
				if (auto w = ini.default_world()) {
					if (w.extension() == "")
						w = w.with(".world");
					s->universal_edit(w, true);
				}
			}
			if (s->documents.num == 0) {
				s->universal_new(FD_MODEL);
			}
		});
	}

	return s->promise_started.get_future();
}

Session* SessionManager::create_empty_session() {
	return create_new_session(SessionFlags::NO_WINDOW);
}

void SessionManager::close_session(Session *s) {
	save_session(s);
	base::remove(all_open_sessions, s);
}

void SessionManager::save_session(Session *s) {
	// save session
	if (s->project_dir) {
		Configuration cfg;
		Any open_docs = Any::EmptyList;
		for (auto d: weak(s->documents)) {
			if (!d->filename())
				continue;
			Any x = Any::EmptyDict;
			x.dict_set("filename", str(d->filename().relative_to(s->project_dir)));
			x.dict_set("last-usage", d->_last_usage_counter);
			open_docs.add(x);
		}

		cfg.set("open-documents", open_docs);
		cfg.save(s->project_dir | ".edward.session");

		add_project(s->project_dir);
		save_project_list();
	}
}

void SessionManager::init() {
	load_project_list();
}

void SessionManager::load_project_list() {
	all_projects.clear();
	for (const auto& p: xhui::config.get_str_array("projects")) {
		int64 last_usage = -1;
		if (auto t = os::fs::mtime(Path(p) | ".edward.session"))
			last_usage = t->time;
		if (last_usage < 0)
			if (auto t = os::fs::mtime(Path(p) | "game.ini"))
				last_usage = t->time;
		all_projects.add({.directory = p, .last_usage = last_usage});
	}
}

void SessionManager::save_project_list() {
	Array<string> projects;
	for (const auto& p: all_projects)
		projects.add(str(p.directory));
	xhui::config.set_str_array("projects", projects);

	//xhui::config.set_str("last-", str(s->project_dir)); // "last-project"

	xhui::config.save(os::app::directory_dynamic | "config.txt");
}

void SessionManager::add_project(const Path& dir) {
	if (!base::find_by_element(all_projects, &ProjectInfo::directory, dir))
		all_projects.add({.directory = dir, .last_usage = Date::now().time});
	save_project_list();
}

Array<ProjectInfo> SessionManager::list_projects() {
	return all_projects;

}
