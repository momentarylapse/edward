#include "../image/image.h"
#include "../kapi/KabaExporter.h"
#include "../os/msg.h"
#include <lib/ygraphics/graphics-impl.h>
#include <lib/ygraphics/Context.h>
#include "Context.h"
#include "Material.h"
#include "MaterialManager.h"
#include <lib/ygraphics/TextureManager.h>
#include <lib/ygraphics/ShaderManager.h>
#include "helper/ComputeTask.h"
#include "helper/CubeMapSource.h"
#include "helper/LightMeter.h"
#include "helper/LineHelper.h"
#include "post/HDRResolver.h"
#include "regions/RegionRenderer.h"
#include "scene/CameraParams.h"
#include "scene/Light.h"
#include "scene/MeshEmitter.h"
#include "scene/RenderViewData.h"
#include "scene/SceneRenderer.h"
#include "scene/SceneView.h"
#include "scene/mesh/CubeEmitter.h"
#include "scene/path/RenderPath.h"
#include "scene/path/RenderPathDeferred.h"
#include "scene/path/RenderPathForward.h"
#include "target/TextureRenderer.h"
#include "target/WindowRenderer.h"
#include "target/XhuiRenderer.h"


#define _OFFSET(VAR, MEMBER)	(char*)&VAR.MEMBER - (char*)&VAR


//using namespace yrenderer;
using namespace ygfx;

KABA_LINK_GROUP_BEGIN

enum class Api {
	None,
	OpenGL,
	Vulkan
};

Api get_api() {
#ifdef USING_VULKAN
	return Api::Vulkan;
#endif
#ifdef USING_OPENGL
	return Api::OpenGL;
#endif
	return Api::None;
}

void framebuffer_init(FrameBuffer *fb, const shared_array<Texture> &tex) {
#ifdef USING_VULKAN
	msg_error("not implemented: FrameBuffer.__init__() for vulkan");
	//kaba::kaba_raise_exception(new kaba::KabaException("not implemented: FrameBuffer.__init__() for vulkan"));
#else
	new(fb) FrameBuffer(tex);
#endif
}

shared<Texture> framebuffer_depthbuffer(FrameBuffer *fb) {
#ifdef USING_VULKAN
	return fb->attachments.back().get();
#else
	return fb->depth_buffer.get();
#endif
}

shared_array<Texture> framebuffer_color_attachments(FrameBuffer *fb) {
#ifdef USING_VULKAN
	return fb->attachments;//.sub_ref(0, -1));
#else
	return fb->color_attachments;
#endif
}

void buffer_update_array(Buffer *buf, const DynamicArray &data) {
	buf->update_array(data);
}

void buffer_update_chunk(Buffer *buf, const void* data, int size) {
	buf->update_part(data, 0, size);
}

void buffer_read_chunk(Buffer *buf, void* data, int size) {
#ifdef USING_VULKAN
	auto p = buf->map();
	memcpy(data, p, size);
	buf->unmap();
#else
	buf->read(data, size);
#endif
}

void buffer_read_array(Buffer *buf, DynamicArray &data) {
#ifdef USING_VULKAN
	buffer_read_chunk(buf, data.data, data.num * data.element_size);
#else
	buf->read_array(data);
#endif
}

void vertexbuffer_update_array(VertexBuffer *buf, const DynamicArray& data) {
	buf->update(data);
}

void vertexbuffer_update_index(VertexBuffer *buf, const Array<int>& data) {
	buf->update_index(data);
}

void uniformbuffer_init(UniformBuffer* buf, int size) {
	new(buf) UniformBuffer(size);
}

void storagebuffer_init(ShaderStorageBuffer* buf, int size) {
	new(buf) ShaderStorageBuffer(size);
}

void computetask_init(yrenderer::ComputeTask* task, yrenderer::Context* ctx, const string& name, const shared<Shader>& shader, const Array<int>& n) {
	int nx = 1;
	int ny = 1;
	int nz = 1;
	if (n.num >= 1)
		nx = n[0];
	if (n.num >= 2)
		ny = n[1];
	if (n.num >= 3)
		nz = n[2];
	new(task) yrenderer::ComputeTask(ctx, name, shader, nx, ny, nz);
}

void texture_write(Texture *t, const Image &im) {
	t->write(im);
}

void texture_write_float(Texture *t, const DynamicArray& data) {
	t->write_float(data);
}

void texture_read(Texture* t, Image& im) {
#ifdef USING_VULKAN
	t->read(im.data.data);
#else
	t->read(im);
#endif
}

void cubemap_init(CubeMap *t, int size, const string &format) {
	new(t) CubeMap(size, format);
}

void depthbuffer_init(DepthBuffer *t, int w, int h, const string &format) {
#ifdef USING_VULKAN
	new(t) DepthBuffer(w, h, format, true);
#else
	new(t) DepthBuffer(w, h, format);
#endif
}

void storagetexture_init(DepthBuffer *t, int nx, int ny, int nz, const string &format) {
	new(t) StorageTexture(nx, ny, nz, format);
}

void volumetexture_init(VolumeTexture *t, int nx, int ny, int nz, const string &format) {
	new(t) VolumeTexture(nx, ny, nz, format);
}

void shader_set_float(Shader *s, const string &name, float f) {
#ifdef USING_VULKAN
	msg_error("unimplemented:  Shader.set_float()");
#else
	s->set_float(name, f);
#endif
}

void shader_set_floats(Shader *s, const string &name, float *f, int num) {
#ifdef USING_VULKAN
	msg_error("unimplemented:  Shader.set_floats()");
#else
	s->set_floats(name, f, num);
#endif
}

KABA_LINK_GROUP_END



shared_array<Texture> hdr_resolver_get_tex_bloom(yrenderer::HDRResolver &r) {
	//Array<Texture*> hdr_resolver_get_tex_bloom(HDRResolver &r) {
	msg_write("get bloom...");
	return {r.bloom_levels[0].tex_out.get(), r.bloom_levels[1].tex_out.get(), r.bloom_levels[2].tex_out.get(), r.bloom_levels[3].tex_out.get()};
	//return {r.bloom_levels[0].tex_out.get(), r.bloom_levels[1].tex_out.get(), r.bloom_levels[2].tex_out.get(), r.bloom_levels[3].tex_out.get()};
}


void _export_package_yrenderer_internal(kaba::IExporter* ext) {
	using namespace yrenderer;

	ext->declare_class_size("Material.Pass", sizeof(Material::RenderPassData));
	ext->declare_class_element("Material.Pass.shader_path", &Material::RenderPassData::shader_path);
	ext->declare_class_element("Material.Pass.cull_mode", &Material::RenderPassData::cull_mode);
	ext->declare_class_element("Material.Pass.wire_mode", &Material::RenderPassData::wire_mode);
	ext->declare_class_element("Material.Pass.z_write", &Material::RenderPassData::z_write);
	ext->declare_class_element("Material.Pass.z_test", &Material::RenderPassData::z_test);
	ext->declare_class_element("Material.Pass.mode", &Material::RenderPassData::mode);
	ext->declare_class_element("Material.Pass.source", &Material::RenderPassData::source);
	ext->declare_class_element("Material.Pass.destination", &Material::RenderPassData::destination);
	ext->link_class_func("Material.Pass.__assign__", &kaba::generic_assign<Material::RenderPassData>);

	ext->declare_class_size("Material.Friction", sizeof(Material::Friction));
	ext->declare_class_element("Material.Friction.sliding", &Material::Friction::sliding);
	ext->declare_class_element("Material.Friction.rolling", &Material::Friction::rolling);
	ext->declare_class_element("Material.Friction._static", &Material::Friction::_static);
	ext->declare_class_element("Material.Friction.jump", &Material::Friction::jump);

	ext->declare_class_size("Material", sizeof(Material));
	ext->link_class_func("Material.__init__", &kaba::generic_init<Material>);
	ext->link_class_func("Material.__delete__", &kaba::generic_delete<Material>);
	ext->link_class_func("Material.__assign__", &kaba::generic_assign<Material>);
	ext->declare_class_element("Material.parent", &Material::parent);
	ext->declare_class_element("Material.textures", &Material::textures);
	ext->declare_class_element("Material.pass0", &Material::pass0);
	ext->declare_class_element("Material.num_passes", &Material::num_passes);
	ext->declare_class_element("Material.albedo", &Material::albedo);
	ext->declare_class_element("Material.roughness", &Material::roughness);
	ext->declare_class_element("Material.metal", &Material::metal);
	ext->declare_class_element("Material.emission", &Material::emission);
	ext->declare_class_element("Material.cast_shadow", &Material::cast_shadow);
	ext->declare_class_element("Material.friction", &Material::friction);
	ext->declare_class_element("Material.shader_data", &Material::shader_data);
	ext->link_class_func("Material.get_pass", (Material::RenderPassData&(Material::*)(int))&Material::pass);
	ext->link_class_func("Material.set_num_passes", &Material::set_num_passes);
	ext->link_class_func("Material.derive_from", &Material::derive_from);

	{
		ext->declare_class_size("YLight", sizeof(Light));
		ext->declare_class_element("YLight.type", &Light::type);
		ext->declare_class_element("YLight.pos", &Light::pos);
		ext->declare_class_element("YLight.ang", &Light::_ang);
		ext->declare_class_element("YLight.color", &Light::col);
		ext->declare_class_element("YLight.power", &Light::power);
	//	ext->declare_class_element("YLight.radius", _OFFSET(light, light.radius));
		ext->declare_class_element("YLight.theta", &Light::theta);
		ext->declare_class_element("YLight.harshness", &Light::harshness);
		ext->declare_class_element("YLight.enabled", &Light::enabled);
		ext->declare_class_element("YLight.allow_shadows", &Light::allow_shadows);
		ext->declare_class_element("YLight.user_shadow_control", &Light::user_shadow_control);
		ext->declare_class_element("YLight.user_shadow_theta", &Light::user_shadow_theta);
		ext->declare_class_element("YLight.shadow_dist_max", &Light::shadow_dist_max);
		ext->declare_class_element("YLight.shadow_dist_min", &Light::shadow_dist_min);
		//	ext->link_class_func("Light.set_direction", &Light::set_direction);
		ext->link_class_func("YLight.init", &Light::init);
		ext->link_class_func("YLight.suggest_shadow_projection", &Light::suggest_shadow_projection);
	}

	ext->declare_enum("LightType.DIRECTIONAL", LightType::DIRECTIONAL);
	ext->declare_enum("LightType.POINT", LightType::POINT);
	ext->declare_enum("LightType.CONE", LightType::CONE);
	ext->declare_enum("LightType.AMBIENT", LightType::AMBIENT);


	ext->link_func("api", &get_api);

	ext->declare_enum("PrimitiveTopology.TRIANGLES", PrimitiveTopology::TRIANGLES);
	ext->declare_enum("PrimitiveTopology.TRIANGLE_FAN", PrimitiveTopology::TRIANGLE_FAN);
	ext->declare_enum("PrimitiveTopology.LINES", PrimitiveTopology::LINES);
	ext->declare_enum("PrimitiveTopology.LINE_STRIP", PrimitiveTopology::LINE_STRIP);
	ext->declare_enum("PrimitiveTopology.POINTS", PrimitiveTopology::POINTS);
	ext->declare_enum("PrimitiveTopology.PATCHES", PrimitiveTopology::PATCHES);

	ext->declare_enum("CullMode.NONE", CullMode::NONE);
	ext->declare_enum("CullMode.BACK", CullMode::BACK);
	ext->declare_enum("CullMode.FRONT", CullMode::FRONT);

	ext->declare_enum("Alpha.ZERO", Alpha::ZERO);
	ext->declare_enum("Alpha.ONE", Alpha::ONE);
	ext->declare_enum("Alpha.SOURCE_COLOR", Alpha::SOURCE_COLOR);
	ext->declare_enum("Alpha.SOURCE_INV_COLOR", Alpha::SOURCE_INV_COLOR);
	ext->declare_enum("Alpha.SOURCE_ALPHA", Alpha::SOURCE_ALPHA);
	ext->declare_enum("Alpha.SOURCE_INV_ALPHA", Alpha::SOURCE_INV_ALPHA);
	ext->declare_enum("Alpha.DEST_COLOR", Alpha::DEST_COLOR);
	ext->declare_enum("Alpha.DEST_INV_COLOR", Alpha::DEST_INV_COLOR);
	ext->declare_enum("Alpha.DEST_ALPHA", Alpha::DEST_ALPHA);
	ext->declare_enum("Alpha.DEST_INV_ALPHA", Alpha::DEST_INV_ALPHA);

	ext->declare_enum("TransparencyMode.NONE", TransparencyMode::NONE);
	ext->declare_enum("TransparencyMode.FUNCTIONS", TransparencyMode::FUNCTIONS);
	ext->declare_enum("TransparencyMode.COLOR_KEY_HARD", TransparencyMode::COLOR_KEY_HARD);
	ext->declare_enum("TransparencyMode.COLOR_KEY_SMOOTH", TransparencyMode::COLOR_KEY_SMOOTH);

	ext->declare_enum("ColorSpace.Linear", ColorSpace::Linear);
	ext->declare_enum("ColorSpace.SRGB)", ColorSpace::SRGB);

	ext->declare_class_size("FrameBuffer", sizeof(FrameBuffer));
	ext->declare_class_element("FrameBuffer.width", &FrameBuffer::width);
	ext->declare_class_element("FrameBuffer.height", &FrameBuffer::height);
	ext->link_class_func("FrameBuffer.__init__", &framebuffer_init);
	ext->link_class_func("FrameBuffer.depth_buffer", &framebuffer_depthbuffer);
	ext->link_class_func("FrameBuffer.color_attachments", &framebuffer_color_attachments);

	ext->link_class_func("Buffer.update", &buffer_update_array);
	ext->link_class_func("Buffer.update_chunk", &buffer_update_chunk);
	ext->link_class_func("Buffer.read", &buffer_read_array);
	ext->link_class_func("Buffer.read_chunk", &buffer_read_chunk);

	ext->declare_class_size("VertexBuffer", sizeof(VertexBuffer));
	ext->link_class_func("VertexBuffer.__init__", &kaba::generic_init_ext<VertexBuffer, const string&>);
	ext->link_class_func("VertexBuffer.update", &vertexbuffer_update_array);
	ext->link_class_func("VertexBuffer.update_index", &vertexbuffer_update_index);
	ext->link_class_func("VertexBuffer.create_quad", &VertexBuffer::create_quad);

	ext->link_class_func("DynamicVertexBuffer.__init__", &kaba::generic_init_ext<DynamicVertexBuffer, const string&>);

	ext->declare_class_size("UniformBuffer", sizeof(UniformBuffer));
	ext->link_class_func("UniformBuffer.__init__", &uniformbuffer_init);

	ext->declare_class_size("ShaderStorageBuffer", sizeof(ShaderStorageBuffer));
	ext->link_class_func("ShaderStorageBuffer.__init__", &storagebuffer_init);

	ext->declare_class_size("Texture", sizeof(Texture));
	ext->declare_class_element("Texture.width", &Texture::width);
	ext->declare_class_element("Texture.height", &Texture::height);
	ext->declare_class_element("Texture.depth", &Texture::depth);
	ext->link_class_func("Texture.__init__", &kaba::generic_init_ext<Texture, int, int, const string&>);
	ext->link_class_func("Texture.__delete__", &kaba::generic_delete<Texture>);
	ext->link_class_func("Texture.write", &texture_write);
	ext->link_class_func("Texture.write_float", &texture_write_float);
	ext->link_class_func("Texture.read", &texture_read);
	ext->link_class_func("Texture.set_options", &Texture::set_options);
	ext->link_class_func("Texture.color_space", &Texture::color_space);

	ext->link_class_func("CubeMap.__init__", &cubemap_init);

	ext->link_class_func("DepthBuffer.__init__", &depthbuffer_init);

	ext->link_class_func("StorageTexture.__init__", &storagetexture_init);

	ext->link_class_func("VolumeTexture.__init__", &volumetexture_init);

	ext->link_class_func("Shader.set_float", &shader_set_float);
	ext->link_class_func("Shader.set_floats", &shader_set_floats);

	ext->link_class_func("GfxContext.make_public", &ygfx::Context::make_current);

	{
		ext->declare_class_size("RenderParams", sizeof(RenderParams));
		ext->declare_class_element("RenderParams.desired_aspect_ratio", &RenderParams::desired_aspect_ratio);
		ext->declare_class_element("RenderParams.target_is_window", &RenderParams::target_is_window);
		ext->declare_class_element("RenderParams.frame_buffer", &RenderParams::frame_buffer);
		ext->declare_class_element("RenderParams.area", &RenderParams::area);
		ext->link_class_func("RenderParams.__assign__", &kaba::generic_assign<RenderParams>);
	}

	{
		ext->declare_class_size("CameraParams", sizeof(CameraParams));
		ext->declare_class_element("CameraParams.pos", &CameraParams::pos);
		ext->declare_class_element("CameraParams.ang", &CameraParams::ang);
		ext->declare_class_element("CameraParams.fov", &CameraParams::fov);
		ext->declare_class_element("CameraParams.min_depth", &CameraParams::min_depth);
		ext->declare_class_element("CameraParams.max_depth", &CameraParams::max_depth);
		ext->declare_class_element("CameraParams.offset", &CameraParams::offset);
		ext->link_class_func("CameraParams.projection_matrix", &CameraParams::projection_matrix);
		ext->link_class_func("CameraParams.view_matrix", &CameraParams::view_matrix);
	}

	{
		Renderer renderer(nullptr, "");
		ext->declare_class_size("Renderer", sizeof(Renderer));
	//	ext->link_class_func("Renderer.__init__", &renderer);
		ext->link_virtual("Renderer.__delete__", &kaba::generic_virtual<Renderer>::__delete__, &renderer);
		ext->link_class_func("Renderer.add_child", &Renderer::add_child);
		ext->link_virtual("Renderer.prepare", &Renderer::prepare, &renderer);
		ext->link_virtual("Renderer.draw", &Renderer::draw, &renderer);
	}
	{
#ifdef HAS_LIB_GLFW
		WindowRenderer wr(nullptr, nullptr, OutputFlags::NONE, SyncMode::UNSYNCED);
		ext->declare_class_size("WindowRenderer", sizeof(WindowRenderer));
		ext->link_class_func("WindowRenderer.__init__", &kaba::generic_init_ext<WindowRenderer, yrenderer::Context*, GLFWwindow*, OutputFlags, SyncMode>);
		ext->link_virtual("WindowRenderer.__delete__", &kaba::generic_virtual<WindowRenderer>::__delete__, &wr);
		ext->link_class_func("WindowRenderer.start_frame", &WindowRenderer::start_frame);
		ext->link_class_func("WindowRenderer.end_frame", &WindowRenderer::end_frame);
		ext->link_class_func("WindowRenderer.create_params", &WindowRenderer::create_params);
		ext->link_virtual("WindowRenderer.prepare", &WindowRenderer::prepare, &wr);
		ext->link_virtual("WindowRenderer.draw", &WindowRenderer::draw, &wr);
#endif
	}
	{

		XhuiRenderer xr(nullptr);
		ext->declare_class_size("XhuiRenderer", sizeof(XhuiRenderer));
		ext->link_class_func("XhuiRenderer.__init__", &kaba::generic_init_ext<XhuiRenderer, yrenderer::Context*>);
		ext->link_virtual("XhuiRenderer.__delete__", &kaba::generic_virtual<XhuiRenderer>::__delete__, &xr);
		ext->link_virtual("XhuiRenderer.render", &XhuiRenderer::render, &xr);
		ext->link_class_func("XhuiRenderer.before_draw", &XhuiRenderer::before_draw);
		ext->link_class_func("XhuiRenderer.draw", &XhuiRenderer::draw);
		ext->link_class_func("XhuiRenderer.extract_params", &XhuiRenderer::extract_params);
	}
	{
		ext->declare_class_size("SceneRenderer", sizeof(SceneRenderer));
		ext->declare_class_element("SceneRenderer.background_color", &SceneRenderer::background_color);
		ext->link_class_func("SceneRenderer.__init__", &kaba::generic_init_ext<SceneRenderer, yrenderer::Context*, RenderPathType, SceneView&>);
		ext->link_class_func("SceneRenderer.set_view", &SceneRenderer::set_view);
		ext->link_class_func("SceneRenderer.add_emitter", &SceneRenderer::add_emitter);
	}
	{
		MeshEmitter emitter(nullptr, "");
		ext->declare_class_size("MeshEmitter", sizeof(MeshEmitter));
		ext->declare_class_element("MeshEmitter.ctx", &MeshEmitter::ctx);
		ext->declare_class_element("MeshEmitter._shared_ref_count", &MeshEmitter::_pointer_ref_counter);
		ext->link_class_func("MeshEmitter.__init__", &kaba::generic_init_ext<MeshEmitter, yrenderer::Context*, const string&>);
		ext->link_virtual("MeshEmitter.prepare", &MeshEmitter::prepare, &emitter);
		ext->link_virtual("MeshEmitter.emit", &MeshEmitter::emit, &emitter);
	}
	{
		CubeEmitter emitter(nullptr);
		ext->declare_class_size("CubeEmitter", sizeof(CubeEmitter));
		ext->declare_class_element("CubeEmitter.material", &CubeEmitter::material);
		ext->declare_class_element("CubeEmitter.matrix", &CubeEmitter::matrix);
		ext->link_class_func("CubeEmitter.__init__", &kaba::generic_init_ext<CubeEmitter, yrenderer::Context*>);
		ext->link_class_func("CubeEmitter.set_cube", &CubeEmitter::set_cube);
		ext->link_virtual("CubeEmitter.emit", &CubeEmitter::emit, &emitter);
	}

	{
		ComputeTask ct(nullptr, "", nullptr, 0, 0, 0);
		ext->declare_class_size("RenderTask", sizeof(RenderTask));
		ext->declare_class_element("RenderTask.active", &RenderTask::active);
		//ext->link_virtual("RenderTask.prepare", &RenderTask::prepare, &ct);
		//ext->link_virtual("RenderTask.draw", &RenderTask::draw, &ct);
		ext->link_virtual("RenderTask.render", &RenderTask::render, &ct);

		ext->declare_class_size("ComputeTask", sizeof(ComputeTask));
		ext->declare_class_element("ComputeTask.nx", &ComputeTask::nx);
		ext->declare_class_element("ComputeTask.ny", &ComputeTask::ny);
		ext->declare_class_element("ComputeTask.nz", &ComputeTask::nz);
		ext->declare_class_element("ComputeTask.shader_data", &ComputeTask::bindings); // eh, close enough
		ext->link_class_func("ComputeTask.__init__", &computetask_init);
		ext->link_class_func("ComputeTask.bind_texture", &ComputeTask::bind_texture);
		ext->link_class_func("ComputeTask.bind_image", &ComputeTask::bind_image);
		ext->link_class_func("ComputeTask.bind_uniform_buffer", &ComputeTask::bind_uniform_buffer);
		ext->link_class_func("ComputeTask.bind_storage_buffer", &ComputeTask::bind_storage_buffer);
		ext->link_virtual("ComputeTask.render", &ComputeTask::render, &ct);
	}

	{
		ext->declare_class_size("ComputeScheduler", sizeof(ComputeScheduler));
		ext->link_class_func("ComputeScheduler.__init__", &kaba::generic_init_ext<ComputeScheduler, yrenderer::Context*>);
		ext->link_class_func("ComputeScheduler.__delete__", &kaba::generic_delete<ComputeScheduler>);
		ext->link_class_func("ComputeScheduler.start", &ComputeScheduler::start);
		ext->link_class_func("ComputeScheduler.submit", &ComputeScheduler::submit);
		ext->link_class_func("ComputeScheduler.wait", &ComputeScheduler::wait);
	}

	{
		ext->declare_class_size("TextureRenderer", sizeof(TextureRenderer));
		ext->declare_class_element("TextureRenderer.clear_z", &TextureRenderer::clear_z);
		ext->declare_class_element("TextureRenderer.clear_colors", &TextureRenderer::clear_colors);
		ext->link_class_func("TextureRenderer.__init__", &kaba::generic_init_ext<TextureRenderer, yrenderer::Context*, const string&, const shared_array<Texture>&, const Array<string>&>);
		ext->link_class_func("TextureRenderer.set_area", &TextureRenderer::set_area);
	}

	{
		ext->declare_class_size("RegionsRenderer", sizeof(yrenderer::RegionRenderer));
		ext->declare_class_element("RegionRenderer.regions", &yrenderer::RegionRenderer::regions);
		ext->link_class_func("RegionRenderer.add_region", &yrenderer::RegionRenderer::add_region);
		ext->link_class_func("RegionRenderer.remove_region", &yrenderer::RegionRenderer::remove_region);
		ext->link_class_func("RegionRenderer.get_region", &yrenderer::RegionRenderer::get_region);

		ext->declare_class_size("RegionRenderer.Region", sizeof(yrenderer::RegionRenderer::Region));
		ext->declare_class_element("RegionRenderer.Region.dest", &yrenderer::RegionRenderer::Region::dest);
		ext->declare_class_element("RegionRenderer.Region.z", &yrenderer::RegionRenderer::Region::z);
		ext->declare_class_element("RegionRenderer.Region.renderer", &yrenderer::RegionRenderer::Region::renderer);
	}

	{
		ext->declare_class_size("SceneView", sizeof(SceneView));
		ext->declare_class_element("SceneView.main_camera_params", &SceneView::main_camera_params);
		ext->declare_class_element("SceneView.lights", &SceneView::lights);
		ext->declare_class_element("SceneView.shadow_indices", &SceneView::shadow_indices);
		ext->declare_class_element("SceneView.shadow_box_size", &SceneView::shadow_box_size);
		ext->declare_class_element("SceneView.surfel_buffer", &SceneView::surfel_buffer);
		ext->declare_class_element("SceneView.num_surfels", &SceneView::num_surfels);
		ext->declare_class_element("SceneView.probe_cells", &SceneView::probe_cells);
		ext->declare_class_element("SceneView.probe_min", &SceneView::probe_min);
		ext->declare_class_element("SceneView.probe_max", &SceneView::probe_max);
		ext->declare_class_element("SceneView.ray_tracing_data", &SceneView::ray_tracing_data);
		ext->declare_class_element("SceneView.fog_enabled", &SceneView::fog_enabled);
		ext->declare_class_element("SceneView.fog_density", &SceneView::fog_density);
		ext->declare_class_element("SceneView.fog_color", &SceneView::fog_color);
		ext->link_class_func("SceneView.__init__", &kaba::generic_init<SceneView>);
		ext->link_class_func("SceneView.__delete__", &kaba::generic_delete<SceneView>);
		ext->link_class_func("SceneView.choose_lights", &SceneView::choose_lights);
		ext->link_class_func("SceneView.choose_shadows", &SceneView::choose_shadows);
	}

	{
		ext->declare_class_size("RenderData", sizeof(RenderData));
		ext->link_class_func("RenderData.draw_triangles", &RenderData::draw_triangles);
		ext->link_class_func("RenderData.draw_instanced", &RenderData::draw_instanced);
		ext->link_class_func("RenderData.draw", &RenderData::draw);
	}

	{
		ext->declare_class_size("RenderViewData", sizeof(RenderViewData));
		//ext->declare_class_element("RenderViewData.x", &RenderViewData::c);
		ext->link_class_func("RenderViewData.__init__", &kaba::generic_init_ext<RenderViewData, yrenderer::Context*>);
		ext->link_class_func("RenderViewData.set_view", &RenderViewData::set_view);
		ext->link_class_func("RenderViewData.get_shader", &RenderViewData::get_shader);
		ext->link_class_func("RenderViewData.clear_shader", &RenderViewData::clear_shader);
		ext->link_class_func("RenderViewData.start", &RenderViewData::start);
	}

	{
		ext->declare_class_size("LineHelper", sizeof(LineHelper));
		ext->link_class_func("LineHelper.__init__", &kaba::generic_init<LineHelper>);
		ext->link_class_func("LineHelper.__delete__", &kaba::generic_delete<LineHelper>);
		ext->link_class_func("LineHelper.start_frame", &LineHelper::start_frame);
		ext->link_class_func("LineHelper.begin_draw", &LineHelper::begin_draw);
		ext->link_class_func("LineHelper.set_z_test", &LineHelper::set_z_test);
		ext->link_class_func("LineHelper.set_blending", &LineHelper::set_blending);
		ext->link_class_func("LineHelper.set_color", &LineHelper::set_color);
		ext->link_class_func("LineHelper.set_line_width", &LineHelper::set_line_width);
		ext->link_class_func("LineHelper.draw_lines", &LineHelper::draw_lines);
		ext->link_class_func("LineHelper.draw_lines_colored", &LineHelper::draw_lines_colored);
		ext->link_class_func("LineHelper.draw_circle", &LineHelper::draw_circle);
	}

	{
		RenderPath rp(nullptr, "");
		ext->declare_class_size("RenderPath", sizeof(RenderPath));
		ext->declare_class_element("RenderPath.wireframe", &RenderPath::wireframe);
		ext->declare_class_element("RenderPath.view", &RenderPath::view);
		ext->declare_class_element("RenderPath.background_color", &RenderPath::background_color);
		ext->declare_class_element("RenderPath.ambient_occlusion_radius", &RenderPath::ambient_occlusion_radius);
		ext->declare_class_element("RenderPath.scene_view", &RenderPath::scene_view);
		ext->link_class_func("RenderPath.set_lights", &RenderPath::set_lights);
		ext->link_class_func("RenderPath.set_view", &RenderPath::set_view);
		ext->link_virtual("RenderPath.remove_all_emitters", &RenderPath::remove_all_emitters, &rp);
		ext->link_virtual("RenderPath.add_background_emitter", &RenderPath::add_background_emitter, &rp);
		ext->link_virtual("RenderPath.add_opaque_emitter", &RenderPath::add_opaque_emitter, &rp);
		ext->link_virtual("RenderPath.add_transparent_emitter", &RenderPath::add_transparent_emitter, &rp);
		ext->link("RenderPath.light_sources_module", &RenderPath::light_sources_module);
		ext->link("RenderPath.lighting_method", &RenderPath::lighting_method);
		ext->link("RenderPath.shadow_method", &RenderPath::shadow_method);
	}
	{
		RenderPathForward fw(nullptr, 1024);
		ext->declare_class_size("RenderPathForward", sizeof(RenderPathForward));
		ext->link_class_func("RenderPathForward.__init__", &kaba::generic_init_ext<RenderPathForward, yrenderer::Context*, int>);
		ext->link_virtual("RenderPathForward.add_background_emitter", &RenderPathForward::add_background_emitter, &fw);
		ext->link_virtual("RenderPathForward.add_opaque_emitter", &RenderPathForward::add_opaque_emitter, &fw);
		ext->link_virtual("RenderPathForward.add_transparent_emitter", &RenderPathForward::add_transparent_emitter, &fw);
	}
	{
		ext->declare_class_size("RenderPathDeferred", sizeof(RenderPathDeferred));
		ext->link_class_func("RenderPathDeferred.__init__", &kaba::generic_init_ext<RenderPathDeferred, yrenderer::Context*, int, int, int>);
	}

	{
		ext->declare_class_size("HDRResolver.BloomLevel", sizeof(HDRResolver::BloomLevel));
		ext->declare_class_element("HDRResolver.BloomLevel.tex_out", &HDRResolver::BloomLevel::tex_out);

		ext->declare_class_size("HDRResolver", sizeof(HDRResolver));
		ext->declare_class_element("HDRResolver.exposure", &HDRResolver::exposure);
		ext->declare_class_element("HDRResolver.bloom_factor", &HDRResolver::bloom_factor);
		ext->declare_class_element("HDRResolver.texture", &HDRResolver::texture);
		ext->declare_class_element("HDRResolver.depth_buffer", &HDRResolver::depth_buffer);
		ext->declare_class_element("HDRResolver.bloom_levels", &HDRResolver::bloom_levels);
		ext->link_class_func("HDRResolver.__init__", &kaba::generic_init_ext<HDRResolver, yrenderer::Context*>);
		ext->link_class_func("HDRResolver.set_resolution", &HDRResolver::set_resolution);
		//ext->link_class_func("HDRResolver.tex_bloom", &hdr_resolver_get_tex_bloom);
	}

	ext->declare_class_size("LightMeter", sizeof(LightMeter));
	ext->declare_class_element("LightMeter.active", &LightMeter::active);
	ext->declare_class_element("LightMeter.buffer", &LightMeter::buf);
	ext->link_class_func("LightMeter.read_histogram", &LightMeter::read_histogram);

	ext->declare_class_size("TextureManager", sizeof(TextureManager));
	ext->declare_class_size("MaterialManager", sizeof(MaterialManager));
	ext->declare_class_size("ShaderManager", sizeof(ShaderManager));
	ext->declare_class_element("ShaderManager.default_shader", &ShaderManager::default_shader);
	ext->link_class_func("ShaderManager.add_directory", &ShaderManager::add_directory);
	ext->link_class_func("ShaderManager.load_shader_module", &ShaderManager::load_shader_module);

	ext->declare_class_size("Context", sizeof(yrenderer::Context));
	ext->declare_class_element("Context.ctx", &yrenderer::Context::context);
	ext->declare_class_element("Context.texture_manager", &yrenderer::Context::texture_manager);
	ext->declare_class_element("Context.shader_manager", &yrenderer::Context::shader_manager);
	ext->declare_class_element("Context.material_manager", &yrenderer::Context::material_manager);
	ext->declare_class_element("Context.tex_white", &yrenderer::Context::tex_white);
	ext->link_class_func("Context.create_managers", &yrenderer::Context::create_managers);
	ext->link_class_func("Context.load_material", &yrenderer::Context::load_material);
	ext->link_class_func("Context.create_internal_material", &yrenderer::Context::create_internal_material);
	ext->link_class_func("Context.load_texture", &yrenderer::Context::load_texture);
	ext->link_class_func("Context.load_shader", &yrenderer::Context::load_shader);
	ext->link_class_func("Context.create_shader", &yrenderer::Context::create_shader);
	ext->link_class_func("Context.load_shader_module", &yrenderer::Context::load_shader_module);
	ext->link_class_func("Context.load_surface_shader", &yrenderer::Context::load_surface_shader);

	ext->link_func("apply_shader_data", &apply_shader_data);

#ifdef HAS_LIB_GLFW
	ext->link_func("api_init_glfw", &api_init_glfw);
#endif
	ext->link_func("api_init_hui", &api_init_xhui);
	ext->link_func("api_init_xhui", &api_init_xhui); // legacy
}

void export_package_yrenderer(kaba::IExporter* ext) {
	ext->package_info("yrenderer", "0.27");
	_export_package_yrenderer_internal(ext);
}


