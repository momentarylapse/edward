#include "ResourceManager.h"
#include <lib/ygraphics/ShaderManager.h>
#include <lib/ygraphics/TextureManager.h>
#include <lib/os/filesystem.h>
#include <EngineData.h>
#include <lib/ygraphics/graphics-impl.h>
#include <lib/yrenderer/MaterialManager.h>
#include <lib/yrenderer/Context.h>
#include <lib/plugin/Instance.h>
#include <world/ModelManager.h>
#include <world/Terrain.h>
#include <lib/os/file.h>

#ifdef USING_VULKAN
namespace vulkan {
	extern string overwrite_bindings;
	extern int overwrite_push_size;
}
#endif

class TemplateManager {
public:
	Path object_dir;
	base::map<Path, Template*> templates;
	explicit TemplateManager(const Path& _object_dir) {
		object_dir = _object_dir;
	}

	Path full_path(const Path& _filename) const {
		auto filename = _filename.is_absolute() ? _filename : object_dir | _filename;
		if (filename.extension() != "template")
			return filename.with(".template");
		return filename;
	}

	// relative filename!
	Template* load(const Path& _filename) {
		auto filename = full_path(_filename);
		for (auto&& [f, t]: templates)
			if (f == filename)
				return t;
		if (!os::fs::exists(filename))
			return nullptr;
		auto t = new Template;
		templates.set(filename, t);
		plugin::InstanceData* current = nullptr;
		const auto s = os::fs::read_text(filename);
		for (const auto& l: s.explode("\n")) {
			if (l.num == 0)
				continue;
			if (l[0] == '\t') {
				if (current) {
					const auto xx = l.sub_ref(1).explode("=");
					if (xx.num >= 2) {
						current->variables.add({xx[0], Any::parse(xx[1])});
					}
				}
			} else {
				int p = l.find(" ");
				if (p >= 0) {
					t->components.add({l.sub_ref(0, p), l.sub_ref(p + 1)});
				} else {
					t->components.add({l});
				}
				current = &t->components.back();
			}
		}
		return t;
	}

	void save(const Template* t, const Path& filename) {
		string o;
		for (const auto& c: t->components) {
			if (c.is_internal())
				o += c.class_name + "\n";
			else
				o += format("%s %s\n", c.class_name, c.filename);
			for (const auto& v: c.variables)
				o += format("\t%s=%s\n", v.name, str(v.value));
		}
		os::fs::write_text(full_path(filename), o);
	}

	Path get_filename(const Template* t) const {
		for (auto&& [f, _t]: templates)
			if (_t == t)
				return f.relative_to(object_dir);
		return "";
	}

	void clear() {
		for (auto&& [f, t]: templates)
			delete t;
		templates.clear();
	}
};

class TerrainManager {
public:
	Path terrain_dir;
	owned_array<Terrain> terrains;
	explicit TerrainManager(const Path& _terrain_dir) {
		terrain_dir = _terrain_dir;
	}

	Terrain* load_lazy(const Path& filename) {
		if (!filename)
			return nullptr;
		for (auto t: weak(terrains))
			if (t->filename_rel == filename)
				return t;
		auto t = new Terrain();
		t->filename_rel = filename;
		terrains.add(t);
		return t;
	}

	Terrain* load(ResourceManager* rm, const Path& filename) {
		auto t = load_lazy(filename);
		if (t and t->filename_rel and t->height.num == 0)
			t->reload(rm, true);
		return t;
	}

	Terrain* create(int nx, int nz, const vec3& pattern) {
		auto t = new Terrain(nx, nz, pattern);
		t->filename_rel = "@" + p2s(t);
		t->changed = true;
		terrains.add(t);
		return t;
	}

	Path get_filename(const Terrain* t) const {
		for (auto _t: weak(terrains))
			if (_t == t)
				return _t->filename_rel;
		return "@" + p2s(t);
	}

	string describe(const Terrain* t, bool with_save_state) const {
		if (!t)
			return "[none]";
		string name = str(get_filename(t));
		if (!is_from_file(t))
			name = "[new terrain]";
		if (with_save_state and has_changes(t))
			name += " *";
		return name;
	}

	bool is_from_file(const Terrain* t) const {
		if (!t)
			return false;
		return str(get_filename(t)).head(1) != "@";
	}

	bool has_changes(const Terrain* t) const {
		return t and t->changed;
	}

	void clear() {
		terrains.clear();
	}
};


ResourceManager::ResourceManager(yrenderer::Context* _ctx, const Path& object_dir, const Path& terrain_dir, const Array<Path>& texture_dirs, const Array<Path>& material_dirs, const Array<Path>& shader_dirs) {
	ctx = _ctx;
	texture_manager = new ygfx::TextureManager(ctx ? ctx->context : nullptr, texture_dirs);
	shader_manager = new ygfx::ShaderManager(ctx ? ctx->context : nullptr, shader_dirs);
	material_manager = new yrenderer::MaterialManager(texture_manager, material_dirs);
	model_manager = new ModelManager(this, material_manager, object_dir);
	shader_manager->ignore_missing_files = engine.ignore_missing_files;
	template_manager = new TemplateManager(object_dir);
	terrain_manager = new TerrainManager(terrain_dir);
	map_dir = terrain_dir;

	material_manager->out_material_edited >> create_data_sink<yrenderer::Material*>([this] (yrenderer::Material* m) {
		out_material_edited(Notification{.material = m});
	});
}

void ResourceManager::set_dirs(const Path &object_dir, const Path &terrain_dir, const Array<Path> &texture_dirs, const Array<Path> &material_dirs, const Array<Path> &shader_dirs) {
	terrain_manager->terrain_dir = terrain_dir;
	template_manager->object_dir = object_dir;
	texture_manager->texture_dirs = texture_dirs;
	model_manager->object_dir = object_dir;
	shader_manager->shader_dirs = shader_dirs;
	material_manager->material_dirs = material_dirs;
	map_dir = terrain_dir;
}

yrenderer::Material* ResourceManager::load_material(const Path& filename) {
	return material_manager->load(filename);
}

yrenderer::Material* ResourceManager::create_material() {
	return material_manager->create_internal();
}

Model* ResourceManager::load_model(const Path& filename) {
	return model_manager->load(filename);
}

Terrain* ResourceManager::load_terrain_lazy(const Path& filename) {
	return terrain_manager->load_lazy(filename);
}

Terrain* ResourceManager::load_terrain(const Path& filename) {
	return terrain_manager->load(this, filename);
}

Terrain *ResourceManager::create_terrain(int nx, int nz, const vec3 &pattern) {
	return terrain_manager->create(nx, nz, pattern);
}

Template* ResourceManager::load_template(const Path &filename) {
	return template_manager->load(filename);
}

void ResourceManager::save_template(const Template *t, const Path &filename) {
	template_manager->save(t, filename);
}


base::result<shared<ygfx::Texture>> ResourceManager::load_texture(const Path& filename) {
	return texture_manager->load_texture(filename);
}

shared<ygfx::Texture> ResourceManager::load_texture_or_white(const Path &path) {
	return texture_manager->load_texture_or_white(path);
}

base::result<shared<ygfx::Shader>> ResourceManager::load_shader(const Path &path) {
	return shader_manager->load_shader(path);
}

base::result<shared<ygfx::Shader>> ResourceManager::create_shader(const string &code) {
	return shader_manager->create_shader(code);
}

Path ResourceManager::filename(const Model *m) const {
	return model_manager->get_filename(m);
}

Path ResourceManager::filename(const Terrain* t) const {
	return terrain_manager->get_filename(t);
}

Path ResourceManager::filename(const yrenderer::Material* m) const {
	return material_manager->get_filename(m);
}

Path ResourceManager::filename(const ygfx::Texture* t) const {
	return texture_manager->get_filename(t);
}

Path ResourceManager::filename(const Template* t) const {
	return template_manager->get_filename(t);
}

string ResourceManager::describe(const yrenderer::Material* m, bool with_save_state) const {
	return material_manager->describe(m, with_save_state);
}

string ResourceManager::describe(const Terrain* t, bool with_save_state) const {
	return terrain_manager->describe(t, with_save_state);
}

bool ResourceManager::is_from_file(const yrenderer::Material* m) const {
	return material_manager->is_from_file(m);
}

bool ResourceManager::is_from_file(const Terrain* t) const {
	return terrain_manager->is_from_file(t);
}

void ResourceManager::invalidate(yrenderer::Material* m) {
	material_manager->invalidate(m);
}

void ResourceManager::set_save_state(yrenderer::Material* m) {
	material_manager->set_save_state(m);
}

bool ResourceManager::has_changes(const yrenderer::Material* m) const {
	return material_manager->has_changes(m);
}

void ResourceManager::clear() {
	shader_manager->clear();
	texture_manager->clear();
	material_manager->reset();
	template_manager->clear();
	terrain_manager->clear();
}


