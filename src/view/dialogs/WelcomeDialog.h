//
// Created by michi on 12/23/26.
//

#pragma once

#include <lib/xhui/Window.h>
#include <SessionManager.h>

class WelcomeDialog: public xhui::Window {
public:
	WelcomeDialog();
	void update_project_list();

	Array<ProjectInfo> projects;
	Path new_project_directory;
};

