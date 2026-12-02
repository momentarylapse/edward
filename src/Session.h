/*
 * Session.h
 *
 *  Created on: 12 Sept 2023
 *      Author: michi
 */

#pragma once

#include <lib/base/base.h>
#include <lib/base/map.h>
#include <lib/base/future.h>
#include <lib/os/time.h>
#include <lib/os/path.h>
#include <lib/obs/Observable.h>
#include <lib/ygraphics/graphics-fwd.h>
#include <lib/yrenderer/Context.h>


namespace yrenderer {
	class LineHelper;
}

class MultiView;
class Mode;
class Storage;
class Progress;
class MaterialPreviewManager;
class ResourceManager;
namespace edward {
	class PluginManager;
}
class DrawingHelper;
class EdwardWindow;
namespace kaba {
	class Context;
}
namespace coding {
	struct Error;
	class Session;
}
class DocumentSession;



// multiview data
enum class MultiViewType {
	MODEL_SURFACE,
	MODEL_VERTEX,
	MODEL_SKIN_VERTEX,
	MODEL_POLYGON,
	MODEL_EDGE,
	MODEL_BALL,
	MODEL_CYLINDER,
	MODEL_POLYHEDRON,
	SKELETON_BONE,
	WORLD_ENTITY,
	WORLD_TERRAIN,
	WORLD_TERRAIN_VERTEX,
	WORLD_LINK,
	WORLD_SCRIPT,
	WORLD_CAM_POINT,
	WORLD_CAM_POINT_VEL,
	ACTION_MANAGER,
	GRID,
	_NUM
};


class Session : public obs::Node<VirtualBase> {
public:
	Session();
	~Session() override;

	obs::source out_started{this, "started"};
	obs::source out_project_loaded{this, "project-loaded"};
	obs::source out_document_switched{this, "document-switched"};
	obs::source out_mode_switched{this, "mode-switched"};
	obs::source out_errors_clear{this, "errors-clear"};
	obs::xsource<coding::Error> out_error_found{this, "error-found"};

	void on_command(const string &id);
	void on_close();

	void universal_new(int type);
	void universal_open(int preferred_type);
	void universal_edit(int type, const Path &filename, bool relative_path, int offset=0);

	void info(const string &message);
	void warning(const string &message);
	void remove_message();
	void error(const string &message);
	struct Message {
		enum class Type {
			INFO,
			WARNING,
			ERROR
		};
		Type type;
		string message;
	};
	Array<Message> messages;

	base::future<void> allow_termination();

	EdwardWindow* win;
	shared<EdwardWindow> _win;

	yrenderer::Context *ctx;
	ResourceManager *resource_manager;
	DrawingHelper *drawing_helper;
	yrenderer::LineHelper* line_helper;
	edward::PluginManager* plugin_manager;
	owned<MaterialPreviewManager> material_preview_manager;
	owned<coding::Session> coding_session;

	owned_array<DocumentSession> documents;
	DocumentSession* cur_doc = nullptr;
	DocumentSession* create_doc();
	base::future<DocumentSession*> emit_doc();
	void set_active_doc(DocumentSession* doc);
	void close_doc(DocumentSession* doc);

	Storage *storage;

	Progress *progress;

	base::map<ygfx::Texture*, string> icon_image;
	string get_tex_image(ygfx::Texture *tex);

	os::Timer timer;
	owned<kaba::Context> kaba_ctx;

	base::promise<Session*> promise_started;

	Path project_dir;
	void load_project(const Path& dir, bool serious = true);
	static Path guess_root_directory(const Path& filename);
};

Session* create_session(bool with_window = true);
