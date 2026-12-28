#pragma once

#include <lib/base/optional.h>
#include <lib/ygraphics/font.h>

#include "Control.h"

namespace xhui {

enum class FontFlags {
	None = 0,
	Bold = 1,
	Italic = 2,
	Underline = 4,
	Error = 8
};

FontFlags operator|(FontFlags a, FontFlags b);
bool operator&(FontFlags a, FontFlags b);

enum class CursorMovingMode {
	Default,
	Selecting,
	ShowContext
};

class Edit : public Control {
public:
	Edit(const string& id, const string& title);

	vec2 get_content_min_size() const override;

	void set_string(const string& s) override;
	void enable(bool enabled) override;
	string get_string() override;
	void set_option(const string& key, const string& value) override;

	void on_mouse_enter(const vec2& m) override;
	//void on_mouse_leave(const vec2& m) override;
	void on_left_button_down(const vec2& m) override;
	void on_left_button_up(const vec2& m) override;
	void on_right_button_down(const vec2& m) override;
	void on_right_button_up(const vec2& m) override;
	void on_left_double_click(const vec2 &m) override;
	void on_mouse_move(const vec2& m, const vec2& d) override;
	void on_mouse_wheel(const vec2& d) override;
	//void on_left_button_up() override;
	void on_key_down(int key) override;
	void on_key_char(int character) override;

	void _draw(Painter* p) override;
	void draw_background(Painter* p);
	void draw_text(Painter* p);
	void draw_active_marker(Painter* p);
	void draw_line_numbers(Painter* p, const color& bg);

	// byte offset in text buffer
	using Index = int;

	void set_cursor_pos(Index index, CursorMovingMode mode = CursorMovingMode::Default);
	void scroll_into_view(Index index, bool with_context); // lazy request
	void _scroll_into_view(Index index, bool with_context); // actual operation during draw
	base::optional<Index> _scroll_into_view_request;
	bool _scroll_into_view_with_context = false;

	mutable float ui_scale = 1.0f;
	bool multiline = false;
	bool numerical = false;
	bool show_focus_frame = true;
	bool show_line_numbers = false;
	bool show_indents = false;
	float line_number_area_width = 0;
	string font_name;
	float font_size;
	float line_height_scale = 1.0f;
	int tab_size;
	ygfx::Face* face;
	bool alt_background = false;
	string text;
	Index cursor_pos = 0;
	int _cursor_preferred_col = 0;
	Index selection_start = 0;
	vec2 viewport_offset = {0,0};
	vec2 viewport_size() const;
	bool enabled = true;
	float text_x0 = 0;
	struct Cache {
		Array<string> lines;
		Array<Index> line_first_index;
		Array<int> line_num_characters;
		Array<float> line_height;
		Array<float> line_y0;
		Array<float> line_width;
		vec2 content_size;

		void rebuild(const string& text);
	} cache;

	void delete_range(Index i0, Index i1);
	void delete_selection();
	void _replace_range(Index i0, Index i1, const string& t);
	void replace_range(Index i0, Index i1, const string& t);
	void auto_insert(const string& t);
	void multi_line_indent(int indent);
	string get_range(Index i0, Index i1) const;
	string current_line_leading_whitespace() const;

	Index find_word_start(Index i0) const;
	Index find_word_end(Index i0) const;

	struct LinePos {
		int line, offset;
		int dummy[6]; // prevent return-by-value for kaba compatibility :P
	};

	LinePos index_to_line_pos(Index index) const;
	Index line_pos_to_index(const LinePos& lp) const;
	int index_to_column(Index index) const;
	Index column_to_index(int col, int line) const;
	Index prior_index(Index index) const;
	Index next_index(Index index) const;
	vec2 index_to_xy(Index index) const;
	Index xy_to_index(const vec2& pos) const;

	struct Markup {
		Index i0 = 0, i1 = 0;
		FontFlags flags = FontFlags::None;
		color col;
	};
	Array<Markup> markups;
	Array<Markup> annotations;
	bool markup_dirty = false;
	void add_markup(const Markup& m);
	void clean_markup(Index i0, Index i1);

	struct Operation {
		Index i0, i1;
		string t;
	};
	Array<Operation> history;
	int current_history_index = 0;
	int save_history_index = 0;
	bool user_editing = false;
	void clear_history();
	void prune_history();
	void set_save_state();
	bool is_save_state() const;
	bool is_undoable() const;
	bool is_redoable() const;
	void undo();
	void redo();


	// override in SpinButton etc
	virtual void on_edit() {}
};

}
