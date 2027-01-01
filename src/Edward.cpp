

#include <Session.h>
#include <SessionManager.h>
#include <helper/ResourceManager.h>
#include <view/EdwardWindow.h>
#include <view/DocumentSession.h>
#include <view/dialogs/WelcomeDialog.h>
#include <stuff/PluginManager.h>
#include <storage/Storage.h>
#include <storage/format/Format.h>
#include <mode_project/ModeProject.h>
#include <lib/os/CommandLineParser.h>
#include <lib/os/msg.h>
#include <lib/os/app.h>
#include <lib/os/filesystem.h>
#include <lib/kaba/lib/lib.h>
#include <lib/xhui/Application.h>
#include <lib/ygraphics/ShaderManager.h>
#include <mode_material/data/DataMaterial.h>
#include <mode_model/data/DataModel.h>
#include <mode_world/data/DataWorld.h>
#include <test/UnitTest.h>
#include <lib/any/conversion.h>
#include <lib/profiler/Profiler.h>
#include <mode_model/data/ModelMesh.h>
#include <y/world/World.h>
#include <y/helper/ErrorHandler.h>


string AppVersion = "0.5.-1.0";
string AppName = "Edward";

//EdwardApp *app = nullptr;
void* app = nullptr;

namespace hui {
	string get_language_s(const string& lang) {
		return "";
	}
}

extern bool DataModelAllowUpdating;

void update_file(const Path &filename, bool allow_write) {

	auto session = SessionManager::create_empty_session();
	auto storage = session->storage.get();
	auto doc = session->create_doc();


	auto _filename = filename.absolute().canonical();

	session->load_project(Session::guess_root_directory(_filename));
	session->resource_manager->shader_manager->shader_dirs = {storage->root_dir_kind[FD_MATERIAL], os::app::directory_static | "shader"};
	//msg_write(storage->root_dir.str());

	/*int pp = filename.str().find("/Objects/", 0);
	if (pp > 0) {
		kaba::config.directory = Path(filename.str().sub(0, pp)) | "Scripts";
		//msg_write(kaba::config.directory.str());
	}*/


	history::Data *data = nullptr;
	string ext = filename.extension();

#if 0
	if (ext == "shader") {
		auto mat = new DataMaterial(doc);
		msg_write("loading " + filename.str());
		auto &s = mat->material.pass0.shader_path;
		s.file = _filename.relative_to(storage->root_dir_kind[FD_MATERIAL]);
		s.load_from_file(doc);
		if (s.from_graph)
			s.save_to_file(doc);
		delete mat;
		delete storage;
		delete session;
		return;
	}
#endif


	if (ext == "model") {
		//MaterialInit();
		//session->ctx->material_manager->set_default(new yrenderer::Material(session->ctx));
		data = new DataModel(doc);
		DataModelAllowUpdating = false;
	} else if (ext == "material") {
		data = new DataMaterial(doc);
	} else if (ext == "world") {
		data = new DataWorld(doc);
	}

	if (data) {
		msg_write("loading " + filename.str());
		storage->load(filename, data, false);
		if (allow_write)
			storage->save(filename, data);
		delete data;
	}
	delete storage;
	delete session;
}

// only temporarily needed...
void templatify(const Path &filename) {
	auto session = SessionManager::create_empty_session();
	auto storage = session->storage.get();
	auto doc = session->create_doc();
	session->load_project(Session::guess_root_directory(filename), false);


	auto _filename = filename.absolute().canonical();

	//storage->guess_root_directory(_filename);
	//session->resource_manager->shader_manager->shader_dir = storage->root_dir_kind[FD_MATERIAL];
	//msg_write(storage->root_dir.str());

	/*int pp = filename.str().find("/Objects/", 0);
	if (pp > 0) {
		kaba::config.directory = Path(filename.str().sub(0, pp)) | "Scripts";
		//msg_write(kaba::config.directory.str());
	}*/


	string ext = filename.extension();

	if (ext == "model") {
		//MaterialInit();
		//session->ctx->material_manager->set_default(new yrenderer::Material(session->ctx));
		auto data = new DataModel(doc);
		storage->load(_filename, data, false);
		DataModelAllowUpdating = false;

	    Template t;
		{
		    plugin::InstanceData c;
		    c.class_name = "ModelRef";
		    //c.set("model", "", str(_filename.basename()));
			c.set("model", str(_filename.relative_to(session->project_dir | "Objects")));
			c.set("materials", Any::EmptyList);
		    t.components.add(c);
		}
		if (data->phys_mesh->vertices.num > 0) {
		    t.components.add({"MeshCollider"});
		}
	    if (data->meta_data.passive_physics) {
	    	auto T = data->meta_data.inertia_tensor;
	        plugin::InstanceData c;
	        c.class_name = "RigidBody";
	        c.set("dynamic", data->meta_data.active_physics);
	        c.set("g_factor", 1.0);
	        c.set("mass", data->meta_data.mass);
	        c.set("theta", mat3_to_any(T));
	        t.components.add(c);
	    }
		if (data->bones.num > 0) {
	        t.components.add({"Skeleton"});
	    }
		if (data->moves.num > 0) {
	        t.components.add({"Animator"});
	    }
		session->resource_manager->save_template(&t, str(_filename).replace(".model", ".template"));
	}

	delete session;
}

namespace os::app {
int main(const Array<string>& args) {
	xhui::color_space_shaders = ColorSpace::Linear;

	ErrorHandler::init();

	try {
		xhui::init(args, "edward");
		xhui::Application::set_property("name", AppName);
		xhui::Application::set_property("version", AppVersion);
		xhui::Application::set_property("comment", "Editor for the y game engine");
		xhui::Application::set_property("website", "https://github.com/momentarylapse/edward");
	//	xhui::Application::set_property("website", "http://michi.is-a-geek.org/software");
		xhui::Application::set_property("copyright", "© 2006-2026 by Michael Ankele"); // ??? min=2004 (objectmaker) max=2006
		xhui::Application::set_property("logo-big", "icons/png/model_128.png");

		xhui::register_file_icon("model", "icons/png/model_32.png");
		xhui::register_file_icon("world", "icons/png/world_32.png");
		xhui::register_file_icon("map", "icons/png/terrain_32.png");
		xhui::register_file_icon("material", "icons/png/material_32.png");
		xhui::register_file_icon("kaba", "icons/png/kaba_64.png");
		xhui::register_file_icon("bmp", "icons/hicolor/24x24/actions/model-uv.png");
		xhui::register_file_icon("tga", "icons/hicolor/24x24/actions/model-uv.png");
		xhui::register_file_icon("jpg", "icons/hicolor/24x24/actions/model-uv.png");
		xhui::register_file_icon("png", "icons/hicolor/24x24/actions/model-uv.png");
	} catch (Exception &e) {
		msg_error(e.message());
		return 1;
	}

	profiler::init();
	kaba::init();
	kaba::config.show_filenames = true;
	SessionManager::init();
	Storage::prepare_sub_dirs();
	bool force_run = false;

	world = new World;


	CommandLineParser p;
	p.info(AppName, "");
	p.cmd("execute", "FILENAME", "(NOT WORKING) execute a script", [] (const Array<string>& args) {
		SessionManager::start_session(args[0], SessionFlags::NO_PROJECT).then([filename=args[0]] (Session* s) {
			s->plugin_manager->execute(Path(filename).absolute());
		});
	});
	p.cmd("-h/--help", "", "show this help page", [&p] (const Array<string> &arg) {
		p.show();
	});
	p.cmd("file update", "FILENAME", "load and re-write a file", [] (const Array<string> &arg) {
		update_file(arg[0], true);
	});
	p.cmd("file check", "FILENAME", "load file and check for errors", [] (const Array<string> &arg) {
		update_file(arg[0], false);
	});
	p.cmd("@hidden templatify", "FILENAME", "convert to new template system", [] (const Array<string> &arg) {
		templatify(arg[0]);
	});
	p.cmd("new material", "", "open editor in material mode", [] (const Array<string> &arg) {
		SessionManager::start_session(Path::EMPTY, SessionFlags::NO_PROJECT).then([] (Session* s) {
			s->universal_new(FD_MATERIAL);
		});
	});
	p.cmd("new model", "", "open editor in model mode", [] (const Array<string> &arg) {
		SessionManager::start_session(Path::EMPTY, SessionFlags::NO_PROJECT).then([] (Session* s) {
			s->universal_new(FD_MODEL);
		});
	});
/*	p.cmd("new world", "", "open editor in world mode", [] (const Array<string> &arg) {
		SessionManager::start_session(Path::EMPTY, SessionFlags::NO_PROJECT);
		session->universal_new(FD_WORLD);
	});*/
	p.cmd("project create", "DIR FIRST_WORLD", "create a new project", [] (const Array<string> &arg) {
		ModeProject::create_project(arg[0], arg[1]);
	});
	p.cmd("project upgrade", "DIR", "upgrade scripts of a project", [] (const Array<string> &arg) {
		for (const auto& a: arg)
			ModeProject::upgrade_project(a);
	});
	p.cmd("xxx", "", "", [] (const Array<string> &arg) {
		/*Session session;
		ModeAdministration mode_admin(&session);*/
		msg_todo("mode admin");
	});
	p.cmd("@hidden test", "", "", [] (const Array<string> &arg) {
		unittest::run_all("*");
	});
	p.cmd("", "[FILENAME]", "open editor and load a file", [&force_run] (const Array<string> &arg) {
		msg_write(AppName + " " + AppVersion);
		msg_write("");

		if (arg.num > 0) {
			SessionManager::start_session(arg[0]).then([arg] (Session* s) {
				if (os::fs::is_directory(arg[0])) {
					if (s->documents.num == 0)
						s->universal_new(FD_MODEL);

				} else {
					s->universal_edit(arg[0], false);
				}
			});
		} else {
			auto win = new WelcomeDialog();
			xhui::fly(win);
			force_run = true;
		}
	});
	p.parse(args);

	try {
		if (SessionManager::any_session_running() or force_run)
			xhui::run();
	} catch (Exception& e) {
		msg_error(e.message());
	}
	return 0;
}
}

