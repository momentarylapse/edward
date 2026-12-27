//
// Created by michi on 12/23/26.
//

#pragma once

#include <lib/base/base.h>
#include <lib/base/future.h>
#include <lib/os/path.h>

class Session;

enum class SessionFlags {
	NONE = 0,
	NO_WINDOW = 1,
	NO_PROJECT = 2
};

SessionFlags operator|(SessionFlags lhs, SessionFlags rhs);

enum class GitStatus {
	UNKNOWN,
	NO_REPOSITORY,
	CLEAN,
	UNCOMMITTED_CHANGES,
	AHEAD_ORIGIN,
	BEHIND_ORIGIN
};

struct ProjectInfo {
	Path directory;
	string api_version;
	int64 last_usage;
	GitStatus git_status;
	string name() const;
	bool missing() const;
};

class SessionManager {
public:
	static base::future<Session*> start_session(const Path& path, SessionFlags = SessionFlags::NONE);
	static Session* create_empty_session();
	static void close_session(Session* s);
	static void save_session(Session* s);
	static bool any_session_running();

	static void init();
	static Array<ProjectInfo> list_projects();
	static void add_project(const Path& dir);
	static void remove_project(const Path& dir);
	static void update_project_info(ProjectInfo& p); // accepts copies... will also update internal db :S
	static void project_pull(ProjectInfo& p);

private:
	static Session* create_new_session(SessionFlags flags);
	static void read_project_info(ProjectInfo& p);
	static void load_project_list();
	static void save_project_list();
};

