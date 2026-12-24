/*
 * Storage.cpp
 *
 *  Created on: 20.01.2020
 *      Author: michi
 */

#include "Storage.h"
//#include "format/FormatFontX.h"
#include "format/FormatMaterial.h"
#include "format/FormatModel.h"
#include "format/FormatModelJson.h"
#include "format/FormatModel3ds.h"
#include "format/FormatModelPly.h"
#include <lib/xhui/dialogs/FileSelectionDialog.h>

#include "format/FormatTerrain.h"
#include "format/FormatWorld.h"
#include <lib/history/Data.h>
#include "../lib/os/filesystem.h"
#include "../lib/os/msg.h"
#include "../lib/xhui/xhui.h"
#include <y/EngineData.h>
#include "../Session.h"
#include "../view/EdwardWindow.h"


Path Storage::CANONICAL_SUB_DIR[NUM_FDS];

void Storage::prepare_sub_dirs() {
	CANONICAL_SUB_DIR[FD_FONT] = "Fonts";
	CANONICAL_SUB_DIR[FD_TERRAIN] = "Maps";
	CANONICAL_SUB_DIR[FD_WORLD] = "Maps";
	CANONICAL_SUB_DIR[FD_MODEL] = "Objects";
	CANONICAL_SUB_DIR[FD_MATERIAL] = "Materials";
	CANONICAL_SUB_DIR[FD_SHADERFILE] = "Materials";
	CANONICAL_SUB_DIR[FD_SOUND] = "Sounds";
	CANONICAL_SUB_DIR[FD_TEXTURE] = "Textures";
	CANONICAL_SUB_DIR[FD_SCRIPT] = "Scripts";
	CANONICAL_SUB_DIR[FD_TEMPLATE] = "Objects";
}

Storage::Storage(Session *_s) {
	session = _s;
//	formats.add(new FormatFontX(session));
	formats.add(new FormatMaterial(session));
	formats.add(new FormatModel(session));
	formats.add(new FormatModelJson(session));
	formats.add(new FormatModel3ds(session));
	formats.add(new FormatModelPly(session));
	formats.add(new FormatTerrain(session));
	formats.add(new FormatWorld(session));
}

Storage::~Storage() {
	for (auto *f: formats)
		delete f;
}

int data_type(history::Data *data) {
	return data->type;
	/*if (dynamic_cast<DataModel*>(data))
		return FD_MODEL;
	return -1;*/
}

int Storage::guess_type(const Path &filename) {
	string ext = filename.extension();
	for (auto *f: formats) {
		if (f->extension == ext)
			return f->category;
	}
	if (ext == "kaba")
		return FD_SCRIPT;
	if (ext == "shader")
		return FD_SHADERFILE;
	if (ext == "template")
		return FD_TEMPLATE;
	return -1;
}

bool Storage::load(const Path &_filename, history::Data *data, bool deep) {
	auto filename = _filename.absolute().canonical();
	try {
		int type = data_type(data);
		string ext = filename.extension();
		for (auto *f: formats) {
			if (f->category != type)
				continue;
			if (f->extension != ext)
				continue;
			if (((int)f->flags & (int)Format::Flag::READ) == 0)
				continue;

			session->load_project(Session::guess_root_directory(filename));
			data->reset();
			f->load(filename, data, deep);
			data->filename = filename;
			data->reset_history();
			data->out_changed();
			data->out_finished_loading();

			return true;
		}
		throw FormatUnhandledError(ext);
	} catch (Exception &e) {
		if (session)
			session->error(e.message());
		else
			msg_error(e.message());
	}
	return false;
}

bool Storage::save(const Path &_filename, history::Data *data) {
	auto filename = _filename.absolute().canonical();
	try {
		int type = data_type(data);
		string ext = filename.extension();
		for (auto *f: formats) {
			if (f->category != type)
				continue;
			if (f->extension != ext)
				continue;
			if (((int)f->flags & (int)Format::Flag::READ) == 0)
				continue;

			f->save(filename, data);

			data->filename = filename;
			data->action_manager->mark_current_as_save();
			return true;
		}
		throw FormatUnhandledError(ext);
	} catch (Exception &e) {
		session->error(e.message());
	}
	return false;
}

// canonical
base::future<void> Storage::open(history::Data *data) {
	base::promise<void> promise;

	session->allow_termination().then([this, data, promise] {
		int type = data_type(data);
		file_dialog(type, false, false).then([this, data, promise] (const auto& p) mutable {
			session->load_project(Session::guess_root_directory(p.complete));

			try {
				if (this->load(p.complete, data))
					promise();
			} catch(...) {
				promise.fail();
			}
		}).on_fail([promise] () mutable {
			promise.fail();
		});
	}).on_fail([promise] () mutable {
		promise.fail();
	});

	return promise.get_future();
}

// canonical
base::future<void> Storage::save_as(history::Data *data) {
	base::promise<void> promise;

	int type = data_type(data);
	file_dialog(type, true, false).then([this, data, promise] (const auto& p) mutable {
		session->load_project(Session::guess_root_directory(p.complete));

		try {
			if (save(p.complete, data))
				promise();
			else
				promise.fail();
		} catch (...) {
			promise.fail();
		}
	}).on_fail([promise] () mutable {
		promise.fail();
	});
	return promise.get_future();
}

base::future<void> Storage::auto_save(history::Data *data) {
	if (data->filename) {
		base::promise<void> promise;
		if (save(data->filename, data))
			promise();
		else
			promise.fail();
		return promise.get_future();
	} else {
		return save_as(data);
	}
}



void Storage::set_root_directory(const Path &_directory) {
	Path directory = _directory.absolute().canonical();
	if (root_dir == directory)
		return;

	root_dir = directory;

	bool compact_mode = !os::fs::exists(root_dir | "game.ini");


	for (int i=0; i<NUM_FDS; i++) {
		if (compact_mode)
			root_dir_kind[i] = root_dir;
		else
			root_dir_kind[i] = root_dir | CANONICAL_SUB_DIR[i];
		last_dir[i] = root_dir_kind[i];
	}
}


Path Storage::get_root_dir(int kind) {
	if (kind==-1)
		return root_dir;
	return root_dir_kind[kind];
}

string Storage::fd_ext(int kind) {
	if (kind == FD_MODEL)
		return "model";
	if (kind == FD_TEXTURE)
		return "jpg,bmp,tga,png,avi";
	if (kind == FD_SOUND)
		return "wav,ogg";
	if (kind == FD_MATERIAL)
		return "material";
	if (kind == FD_TERRAIN)
		return "map";
	if (kind == FD_WORLD)
		return "world";
	if (kind == FD_SHADERFILE)
		return "shader";
	if (kind == FD_FONT)
		return "xfont";
	if (kind == FD_SCRIPT)
		return "kaba";
	if (kind == FD_CAMERAFLIGHT)
		return "camera";
	if (kind == FD_TEMPLATE)
		return "template";
	if (kind == FD_FILE)
		return "*";
	return "?";
}

static string _(const string& s) {
	return s;
}

string fd_name(int kind) {
	if (kind == FD_MODEL)
		return _("Model");
	if (kind == FD_TEXTURE)
		return _("Texture");
	if (kind == FD_SOUND)
		return _("Sound file");
	if (kind == FD_MATERIAL)
		return _("Material");
	if (kind == FD_TERRAIN)
		return _("Terrain");
	if (kind == FD_WORLD)
		return _("World");
	if (kind == FD_SHADERFILE)
		return _("Shader");
	if (kind == FD_FONT)
		return _("Font");
	if (kind == FD_SCRIPT)
		return _("Script");
	if (kind == FD_CAMERAFLIGHT)
		return _("Camera file");
	if (kind == FD_FILE)
		return _("arbitrary file");
	return "?";
}

int Storage::get_file_kind(const Path& filename) {
	const string ext = filename.extension();
	for (int k=0; k<NUM_FDS; k++)
		for (auto& e: fd_ext(k).explode(","))
			if (ext == e)
				return k;
	if (ext == "kaba")
		return FD_SCRIPT;
	if (ext == "shader")
		return FD_SHADERFILE;
	if (ext == "template")
		return FD_TEMPLATE;
	return FD_FILE;
}

base::future<ComplexPath> Storage::file_dialog_x(const Array<int> &kind, int preferred, bool save, bool force_in_root_dir) {
	int done;
	//static hui::promise<ComplexPath> promise;
	//promise.reset();
	base::promise<ComplexPath> promise;

	string title, show_filter, filter;
	auto add_kind = [&] (const string &t, const string &sf, const string &f) {
		if (show_filter != "")
			show_filter += ", ";
		show_filter += sf;
		if (filter != "")
			filter += ";";
		filter += f;

		if (title == "")
			title = t;
	};
	auto ext2filter = [] (const string &ext) {
		auto xx = ext.explode(",");
		Array<string> ff;
		for (auto &x: xx)
			ff.add("*." + x);
		return implode(ff, ";");
	};
	for (auto k: kind) {
		add_kind(fd_name(k), format("%s (*.%s)", fd_name(k), fd_ext(k)), ext2filter(fd_ext(k)));
	}
	if (kind.num > 1)
		title = "file";
	if (save)
		title = "Save " + title;
	else
		title = "Open " + title;


	auto on_select_base = [this, kind, force_in_root_dir, promise] (const Path &path) mutable {
		ComplexPath cp;
		cp.kind = get_file_kind(path);

		bool in_root_dir = (path.is_in(root_dir_kind[cp.kind]));

		if (force_in_root_dir and !in_root_dir) {
			session->error(path.str());
			session->error(format(_("The file is not in the appropriate directory: \"%s\"\nor in a subdirectory."), root_dir_kind[cp.kind]));
			return;
		}//else
			//MakeDirs(HuiFileDialogPath);

		if (in_root_dir)
			last_dir[cp.kind] = path.dirname();
		cp.complete = path;
		cp.relative = path.relative_to(root_dir_kind[cp.kind]);
		cp.simple = cp.relative.no_ext();
		promise(cp);
	};

	xhui::FileSelectionDialog::ask(session->win, title, last_dir[preferred], {"showfilter="+show_filter, "filter="+filter, save ? "save" : "open"})
		.then(on_select_base)
		.on_fail([promise] () mutable { promise.fail(); });

	return promise.get_future();
}

base::future<ComplexPath> Storage::file_dialog(int kind, bool save, bool force_in_root_dir) {
	return file_dialog_x({kind}, kind, save, force_in_root_dir);
}
