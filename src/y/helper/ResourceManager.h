#pragma once

#include <lib/ygraphics/graphics-fwd.h>
#include <lib/base/error.h>
#include <lib/base/pointer.h>
#include <lib/os/path.h>
#include <lib/obs/Observable.h>


struct string;
class ModelManager;
class Model;
class Terrain;
struct Template;
struct vec3;
class TemplateManager;
class TerrainManager;

namespace ygfx {
	class ShaderManager;
	class TextureManager;
}

namespace yrenderer {
	struct Context;
	struct Material;
	class MaterialManager;
}

class ResourceManager : public obs::Node<VirtualBase> {
public:
	explicit ResourceManager(yrenderer::Context *ctx, const Path& object_dir, const Path& terrain_dir, const Array<Path>& texture_dirs, const Array<Path>& material_dirs, const Array<Path>& shader_dirs);
	void set_dirs(const Path& object_dir, const Path& terrain_dir, const Array<Path>& texture_dirs, const Array<Path>& material_dirs, const Array<Path>& shader_dirs);

	struct Notification {
		yrenderer::Material* material;
		int dummy;
	};

	obs::xsource<Notification> out_material_edited{this, "material-edited"};

	yrenderer::Context* ctx;
	yrenderer::MaterialManager* material_manager;
	ModelManager* model_manager;
	ygfx::ShaderManager* shader_manager;
	ygfx::TextureManager* texture_manager;
	owned<TemplateManager> template_manager;
	owned<TerrainManager> terrain_manager;
	Path map_dir;

	base::result<shared<ygfx::Texture>> load_texture(const Path& path);
	shared<ygfx::Texture> load_texture_or_white(const Path& path);
	base::result<shared<ygfx::Shader>> load_shader(const Path& path);
	base::result<shared<ygfx::Shader>> create_shader(const string& code);
	yrenderer::Material* load_material(const Path& filename);
	yrenderer::Material* create_material();
	Model* load_model(const Path& filename);
	Terrain* load_terrain(const Path& filename);
	Terrain* load_terrain_lazy(const Path& filename);
	Terrain* create_terrain(int nx, int nz, const vec3& pattern);
	Template* load_template(const Path& filename);

	void save_template(const Template* t, const Path& filename);

	Path filename(const Model* m) const;
	Path filename(const Terrain* t) const;
	Path filename(const yrenderer::Material* m) const;
	Path filename(const ygfx::Texture* t) const;
	Path filename(const Template* t) const;

	string describe(const yrenderer::Material* m, bool with_save_state = false) const;
	string describe(const Terrain* t, bool with_save_state = false) const;
	void invalidate(yrenderer::Material* m);
	void set_save_state(yrenderer::Material* m);
	bool is_from_file(const yrenderer::Material* m) const;
	bool is_from_file(const Terrain* t) const;
	bool has_changes(const yrenderer::Material* m) const;

	void clear();
};

