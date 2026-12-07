#pragma once

#include <lib/image/ImagePainter.h>
#include <lib/math/vec2.h>
#include <lib/math/mat4.h>
#include <lib/any/any.h>
#include <lib/ygraphics/graphics-fwd.h>


#if HAS_LIB_VULKAN
namespace vulkan {
	class CommandBuffer;
	class DescriptorSet;
}
#endif

namespace ygfx {

struct DrawingHelperData;
class Context;
struct Face;
class FontManager;
class TextCache;

class Painter : public ::Painter {
public:
	explicit Painter(DrawingHelperData* aux, FontManager* fm, TextCache* tc, const rect& native_area, const rect& area);
	//virtual ~Painter();

	void set_color(const color &c) override;
	void set_font(const string &font, float size, bool bold, bool italic) override;
	void set_font_size(float size) override;
	void set_antialiasing(bool enabled) override {}
	void set_line_width(float w) override;
	void set_line_dash(const Array<float> &dash, float offset) override {}
	void set_roundness(float radius) override;
	void set_fill(bool fill) override { this->fill = fill; }
	void set_clip(const rect &r) override;
	void draw_point(const vec2 &p) override {}
	void draw_line(const vec2 &a, const vec2 &b) override;
	void draw_lines(const Array<vec2> &p) override;
	void draw_polygon(const Array<vec2> &p) override {}
	void draw_rect(const rect &r) override;
	void draw_circle(const vec2 &p, float radius) override;
	void draw_str(const vec2 &p, const string &str) override;
	vec2 get_str_size(const string &str) override;
	void draw_image(const vec2 &p, const ::Image *image) override;
	void draw_mask_image(const vec2 &p, const ::Image *image) override {}
	void set_option(const string &key, const string &value) override;

	void draw_arc(const vec2& p, float r, float w0, float w1);

	void clear(const color &c);
	void set_transform(float rot[], const vec2 &offset) override;

	rect clip() const override {
		return _clip;
	}
	rect area() const override {
		return _area;
	}

	void set_font_face(Face* f);
	void set_texture(Texture* tex);
	void set_shader(Shader* s);
	void set_shader_data(const Any& data);

	rect _area;
	rect native_area;
	rect native_area_window;

	color _color = White; // shaders color space
	string font_name;
	rect _clip;
	mat4 mat_pixel_to_rel;
	//Array<float> dash;
	//float dash_offset;
	float line_width = 1;
	//bool anti_aliasing;
	vec2 offset = vec2(0, 0);
	float corner_radius = 0;
	float softness = 0;
	bool fill = true;
	Face* face;
	Shader* user_shader = nullptr;
	Texture* user_texture = nullptr;
	Any user_shader_data;
	float image_scale = 1.0f;
	string image_filter = "nearest";
	ColorSpace color_space_input = ColorSpace::SRGB;
	ColorSpace color_space_shaders = ColorSpace::SRGB;

	bool accumulate_alpha = false;

	Context* context = nullptr;
	DrawingHelperData* aux;
	FontManager* font_manager = nullptr;
	TextCache* text_cache = nullptr;
#if HAS_LIB_VULKAN
	vulkan::CommandBuffer* cb;
#endif
};

void draw_simple(DrawingHelperData* aux, const Array<VertexX>& p, const mat4& mat, const color& col, bool use_z, bool use_blending);

}
