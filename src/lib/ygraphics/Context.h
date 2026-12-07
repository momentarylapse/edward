#pragma once

#include <lib/base/base.h>
#include <lib/base/error.h>
#include <lib/base/pointer.h>
#include "graphics-fwd.h"
#include "font.h"

enum class ColorSpace;
struct color;
struct mat4;

namespace ygfx {

class Context;
class FontManager;
class ShaderManager;

struct DrawingHelperData {
	explicit DrawingHelperData(Context*);
	void create_basic();
	void _create_basic_internal();
#ifdef USING_VULKAN
	void rebuild(RenderPass* render_pass);
#endif
	Context* context;
	VertexBuffer* vb = nullptr;
	shared<Shader> shader;
	shared<Shader> shader_round;
	shared<Shader> shader_lines;
#ifdef USING_VULKAN
	vulkan::CommandBuffer* cb = nullptr;
	vulkan::GraphicsPipeline* pipeline = nullptr;
	vulkan::GraphicsPipeline* pipeline_z = nullptr;
	vulkan::GraphicsPipeline* pipeline_alpha = nullptr;
	vulkan::GraphicsPipeline* pipeline_round = nullptr;
	vulkan::GraphicsPipeline* pipeline_lines = nullptr;
	vulkan::DescriptorPool* pool = nullptr;

	vulkan::DescriptorSet* dset = nullptr;
	vulkan::DescriptorSet* dset_lines = nullptr;


	Array<vulkan::DescriptorSet*> descriptor_sets;
	int descriptor_sets_used = 0;
	vulkan::DescriptorSet* get_descriptor_set(Texture* texture);
#else
	Texture* tex_text = nullptr;
	Texture* tex_xxx = nullptr;
#endif

	Array<VertexBuffer*> line_vbs;
	int num_line_vbs_used = 0;
	Array<VertexBuffer*> line_vbs_with_color;
	int num_line_vbs_with_color_used = 0;
	VertexBuffer* get_line_vb(bool with_color = false);
	const mat4* projection_matrix = nullptr;

	shared_array<Texture> image_textures;
	int num_image_textures_used = 0;
	Texture* get_image_texture(const ::Image* image);

	void reset_frame();
};

class Context {
public:
#if HAS_LIB_VULKAN
	explicit Context(vulkan::Instance* instance, vulkan::Device* device);
#else
	explicit Context(nix::Context* ctx);
#endif
	~Context();

#if HAS_LIB_VULKAN
	vulkan::Instance* instance = nullptr;
	vulkan::Device* device = nullptr;
#else
	nix::Context* ctx = nullptr;
#endif
	owned<ShaderManager> shader_manager; // only internal
	base::result<shared<Shader>> create_shader(const string& source);

	void make_current();

	ColorSpace color_space_shaders; // shader input/computations
	ColorSpace color_space_output; // framebuffer input = shader output (defined by backend)
	ColorSpace color_space_input; // how to interpret parameters to Painter?

	DrawingHelperData* _create_auxiliary_stuff();

	Texture* tex_white = nullptr;
	Texture* tex_black = nullptr;
	void _create_default_textures();
};

}

