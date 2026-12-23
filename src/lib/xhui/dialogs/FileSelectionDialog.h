//
// Created by Michael Ankele on 2025-01-26.
//

#pragma once

#include <lib/base/optional.h>

#include "../Dialog.h"
#include "../../base/future.h"
#include "../../os/path.h"

namespace xhui {

class FileSelector;

class FileSelectionDialog : public Dialog {
public:
	FileSelectionDialog(Panel* parent, const string& title, const Path& dir, const Array<string>& params);

	FileSelector* selector;
	base::optional<Path> answer;
	base::promise<Path> promise;

	bool saving;
	bool directory_mode;
	Path selected_path() const;

	static base::future<Path> ask(Panel* parent, const string& title, const Path& dir, const Array<string>& params);
	static base::future<Path> ask_open(Panel* parent, const string& title, const Path& dir, const Array<string>& params);
	static base::future<Path> ask_save(Panel* parent, const string& title, const Path& dir, const Array<string>& params);
	static base::future<Path> ask_directory(Panel* parent, const string& title, const Path& dir, const Array<string>& params);
};

} // xhui
