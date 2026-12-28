#include "Edit.h"
#include "../Painter.h"
#include "../Theme.h"
#include <lib/base/algo.h>
#include <lib/base/iter.h>
#include <lib/base/sort.h>
//#include <lib/os/time.h>
#include <lib/ygraphics/font.h>
#include <lib/ygraphics/TextCache.h>
#include <lib/os/msg.h>
#include <cmath>
#include <locale>

namespace xhui {


//#define PERF_OUT

constexpr float DEFAULT_LINE_NUMBER_WIDTH = 50.0f;


FontFlags operator|(FontFlags a, FontFlags b) {
	return (FontFlags)((int)a | (int)b);
}
bool operator&(FontFlags a, FontFlags b) {
	return (int)a & (int)b;
}

int next_utf8_index(const string& text, int index) {
	for (int i=index; i<min(index + 8, text.num); i++)
		if ((text[i] & 0x80) == 0x00 or (text[i] & 0xc0) == 0x80)
			return i + 1;
	return index;
}

int prior_utf8_index(const string& text, int index) {
	for (int i=max(index-1,0); i>=index-8; i--)
		if ((text[i] & 0x80) == 0x00 or (text[i] & 0xc0) == 0xc0)
			return i;
	return index;
}

Edit::Edit(const string &_id, const string &t) : Control(_id) {
	//state = State::DEFAULT;
	can_grab_focus = true;

	size_mode_x = SizeMode::Expand;
	size_mode_y = SizeMode::Fill;

	font_name = Theme::_default.font_name;
	font_size = Theme::_default.font_size;

	padding.x1 = padding.x2 = Theme::_default.edit_margin_x;
	padding.y1 = padding.y2 = 4;

	tab_size = 4;
	face = nullptr;

	Edit::set_string(t);
}

void Edit::Cache::rebuild(const string& text) {
	*this = {};
	lines = text.explode("\n");
	if (lines.num == 0)
		lines.add("");
	int index = 0;
	for (const string& l: lines) {
		line_num_characters.add(l.num);
		line_first_index.add(index);
		index += l.num + 1;
	}
}

void Edit::set_string(const string &s) {
	text = s;
	cache.rebuild(text);
	//set_cursor_pos(0); // depends on cache update (after on_draw!)
	cursor_pos = 0;
	selection_start = 0;
	request_redraw();
}

void Edit::enable(bool _enabled) {
	enabled = _enabled;
	request_redraw();
}

string Edit::get_string() {
	return text;
}


vec2 Edit::get_content_min_size() const {
	return {80, 20};
}

void Edit::on_mouse_enter(const vec2 &m) {
	get_window()->set_cursor(CursorType::IBeam);
}

/*void Edit::on_mouse_leave(const vec2 &m) {
	get_window()->set_cursor(CursorType::Default);
}*/

void Edit::on_left_button_down(const vec2& m) {
	set_cursor_pos(xy_to_index(m), get_window()->is_key_pressed(KEY_SHIFT) ? CursorMovingMode::Selecting : CursorMovingMode::Default);
	emit_event(event_id::LeftButtonDown, false);
}

void Edit::on_left_button_up(const vec2&) {
	emit_event(event_id::LeftButtonUp, false);
}

void Edit::on_right_button_down(const vec2& m) {
	emit_event(event_id::RightButtonDown, false);
}

void Edit::on_right_button_up(const vec2&) {
	emit_event(event_id::RightButtonUp, false);
}

void Edit::on_left_double_click(const vec2 &m) {
	Index p0 = xy_to_index(m);
	float x = index_to_xy(p0).x;
	if (m.x < x)
		p0 --;
	set_cursor_pos(find_word_start(p0+1));
	set_cursor_pos(find_word_end(p0), CursorMovingMode::Selecting);
}

void Edit::on_mouse_move(const vec2& m, const vec2& d) {
	if (owner->get_window()->button(0)) {
		set_cursor_pos(xy_to_index(m), CursorMovingMode::Selecting);
	}
}

vec2 Edit::viewport_size() const {
	return vec2::max(cache.content_size - area.size() + vec2(line_number_area_width, 0) + padding.p00() + padding.p11(), vec2::ZERO);
}


void Edit::on_mouse_wheel(const vec2& d) {
	viewport_offset = vec2::max(vec2::min(viewport_offset - d * 20, viewport_size()), vec2::ZERO);
	request_redraw();
	emit_event(event_id::Scroll, false);
}


void Edit::on_key_down(int key) {
	if (!enabled) {
		request_redraw();
		return;
	}
	const auto cur_lp = index_to_line_pos(cursor_pos);
	user_editing = true;

	bool shift = (key & KEY_SHIFT);
	int key_no_shift = key & ~KEY_SHIFT;
	auto cursor_mode = shift ? CursorMovingMode::Selecting : CursorMovingMode::Default;

#ifdef OS_MAC
	constexpr int mod = KEY_SUPER;
	constexpr int mod_word = KEY_ALT;
	constexpr int key_line_begin = KEY_LEFT + KEY_SUPER;
	constexpr int key_line_end = KEY_RIGHT + KEY_SUPER;
#else
	constexpr int mod = KEY_CONTROL;
	constexpr int mod_word = KEY_CONTROL;
	constexpr int key_line_begin = KEY_HOME;
	constexpr int key_line_end = KEY_END;
#endif

	auto smart_line_begin = [this, &cur_lp] {
		int i0 = cache.line_first_index[cur_lp.line];
		int i1 = cache.line_first_index[cur_lp.line] + cache.line_num_characters[cur_lp.line];
		string line = get_range(i0, i1);
		int ii0 = i0;
		for (int i=0; i<line.num; i++) {
			if (line[i] == ' ' or line[i] == '\t')
				ii0 = i0 + i + 1;
			else
				break;
		}
		return clamp((cursor_pos == ii0) ? i0 : ii0, 0, text.num);
	};

	if (key_no_shift == KEY_LEFT) {
		if (cursor_pos != selection_start and !shift) {
			set_cursor_pos(min(cursor_pos, selection_start));
		} else {
			set_cursor_pos(clamp(prior_index(cursor_pos), 0, text.num), cursor_mode);
		}
		prevent_event_propagation();
	} else if (key_no_shift == KEY_RIGHT) {
		if (cursor_pos != selection_start and !shift) {
			set_cursor_pos(max(cursor_pos, selection_start));
		} else {
			set_cursor_pos(clamp(next_index(cursor_pos), 0, text.num), cursor_mode);
		}
		prevent_event_propagation();
	} else if (key_no_shift == key_line_begin) {
		set_cursor_pos(smart_line_begin(), cursor_mode);
		prevent_event_propagation();
	} else if (key_no_shift == key_line_end) {
		set_cursor_pos(cache.line_first_index[cur_lp.line] + cache.line_num_characters[cur_lp.line], cursor_mode);
		prevent_event_propagation();
	} else if (key_no_shift == key_line_begin + KEY_CONTROL) {
		set_cursor_pos(0, cursor_mode);
		prevent_event_propagation();
	} else if (key_no_shift == key_line_end + KEY_CONTROL) {
		set_cursor_pos(text.num, cursor_mode);
		prevent_event_propagation();
	}

	auto jump_lines = [this, cur_lp, cursor_mode] (int dlines) {
		int line = cur_lp.line + dlines;
		int col0 = _cursor_preferred_col;
		set_cursor_pos(column_to_index(_cursor_preferred_col, line), cursor_mode);
		_cursor_preferred_col = col0;
	};
	if (multiline) {
		if (key_no_shift == KEY_UP) {
			jump_lines(-1);
			prevent_event_propagation();
		} else if (key_no_shift == KEY_DOWN) {
			jump_lines(1);
			prevent_event_propagation();
		} else if (key_no_shift == KEY_PAGE_UP) {
			jump_lines(- (int)(area.height() / cache.line_height[0]));
			prevent_event_propagation();
		} else if (key_no_shift == KEY_PAGE_DOWN) {
			jump_lines((int)(area.height() / cache.line_height[0]));
			prevent_event_propagation();
		}
	}



	if (key == KEY_C + mod) {
		clipboard::copy(get_range(selection_start, cursor_pos));
		prevent_event_propagation();
	} else if (key == KEY_V + mod) {
		auto_insert(clipboard::paste());
		prevent_event_propagation();
	} else if (key == KEY_X + mod) {
		clipboard::copy(get_range(selection_start, cursor_pos));
		delete_selection();
		prevent_event_propagation();
	} else if (key == KEY_A + mod) {
		// select all
		selection_start = 0;
		cursor_pos = text.num;
		request_redraw();
		prevent_event_propagation();
	} else if (key == KEY_Z + mod) {
		undo();
		prevent_event_propagation();
	} else if (key == KEY_Y + mod) {
		redo();
		prevent_event_propagation();
	} else if (key == KEY_BACKSPACE or key == KEY_BACKSPACE + KEY_SHIFT) {
		if (cursor_pos != selection_start) {
			delete_selection();
		} else if (cursor_pos > 0) {
			delete_range(prior_index(cursor_pos), cursor_pos);
		}
		prevent_event_propagation();
	} else if (key == KEY_DELETE) {
		if (cursor_pos != selection_start) {
			delete_selection();
		} else if (cursor_pos < text.num) {
			delete_range(cursor_pos, next_index(cursor_pos));
		}
		prevent_event_propagation();
	} else if (key == KEY_BACKSPACE + mod_word) {
		if (cursor_pos != selection_start) {
			delete_selection();
		} else if (cursor_pos > 0) {
			delete_range(find_word_start(cursor_pos-1), cursor_pos);
		}
		prevent_event_propagation();
	} else if (key == KEY_DELETE + mod_word) {
		if (cursor_pos != selection_start) {
			delete_selection();
		} else if (cursor_pos < text.num) {
			delete_range(cursor_pos, find_word_end(cursor_pos+1));
		}
		prevent_event_propagation();
	} else if (key_no_shift == KEY_LEFT + mod_word) {
		set_cursor_pos(find_word_start(cursor_pos-1), cursor_mode);
		prevent_event_propagation();
	} else if (key_no_shift == KEY_RIGHT + mod_word) {
		set_cursor_pos(find_word_end(cursor_pos+1), cursor_mode);
		prevent_event_propagation();
	} else if (key == KEY_RETURN) {
		if (multiline)
			auto_insert("\n" + current_line_leading_whitespace());
		else
			emit_event(event_id::ActivateDialogDefault, false);
		prevent_event_propagation();
	} else if (key == KEY_TAB and multiline) {
		if (index_to_line_pos(selection_start).line != index_to_line_pos(cursor_pos).line) {
			multi_line_indent(1);
		} else {
			auto_insert("\t");
		}
		prevent_event_propagation();
	} else if (key == (KEY_TAB | KEY_SHIFT) and multiline) {
		multi_line_indent(-1);
		prevent_event_propagation();
	}

	emit_event(event_id::KeyDown, false);
	request_redraw();
	user_editing = false;
}

string Edit::current_line_leading_whitespace() const {
	int line0 = index_to_line_pos(cursor_pos).line;
	if (line0 < 0 or line0 >= cache.lines.num)
		return "";
	const auto& l = cache.lines[line0];
	for (int i=0; i<l.num; i++)
		if (l[i] != ' ' and l[i] != '\t')
			return l.head(i);
	return l;
}

void Edit::multi_line_indent(int indent) {
	int line0 = index_to_line_pos(min(selection_start, cursor_pos)).line;
	int line1 = index_to_line_pos(max(selection_start, cursor_pos)).line;
	for (int l=line0; l<=line1; l++) {
		int p = line_pos_to_index({l, 0});
		if (indent > 0) {
			replace_range(p, p, "\t");
		} else {
			if (get_range(p, p + 1) == "\t")
				replace_range(p, p + 1, "");
			else if (get_range(p, p + tab_size) == string(" ").repeat(tab_size))
				replace_range(p, p + tab_size, "");
		}
	}
}

void Edit::on_key_char(int character) {
	if (!enabled) {
		request_redraw();
		return;
	}

	user_editing = true;
	if (character != '\n' or multiline)
		auto_insert(utf32_to_utf8({character}));
	user_editing = false;

	request_redraw();
}

void Edit::draw_active_marker(Painter* p) {

}

void Edit::draw_text(Painter* p) {
#ifdef PERF_OUT
	os::Timer timer;
#endif

	const auto clip0 = p->clip();

	p->set_clip(area and clip0);
	p->set_font(font_name, font_size, false, false);
	face = p->face;

	text_x0 = area.x1 + padding.x1 + line_number_area_width - viewport_offset.x;

	// update text dims
	float inner_height = 0;
	float line_height = 0;
	{
		auto& lines = cache.lines;
		cache.line_y0.clear();
		cache.line_height.clear();
		cache.line_width.clear();
		float y0 = area.y1 + padding.y1 - viewport_offset.y;
		cache.content_size = {0,0};
		for (const string &l: lines) {
			auto dim = p->text_cache->get_dimensions(l, face, font_size, p->ui_scale.y);
			inner_height = dim.inner_height() / ui_scale;
			line_height = dim.bounding_height / ui_scale * line_height_scale;
			cache.line_height.add(line_height);
			cache.line_y0.add(y0);
			cache.line_width.add(dim.bounding_width / ui_scale);
			cache.content_size.x = max(cache.content_size.x, dim.bounding_width / ui_scale);
			y0 += line_height;
			cache.content_size.y += line_height;
		}
		if (!multiline)
			cache.line_y0[0] = area.center().y - line_height / 2;
	}
	float tab_dx = p->get_str_width("\t");


	// annotations
	for (const auto& m: annotations) {
		const auto p0 = index_to_xy(m.i0);
		p->set_color(Red.with_alpha(0.08f));
		if (color_space_shaders == ColorSpace::Linear)
			p->set_color(Red.with_alpha(0.018f));
		p->draw_rect({area.x1, area.x2, p0.y, p0.y + cache.line_height[0]});
	}

	// highlight current line?
	if (multiline and enabled) {
		const vec2 pos = index_to_xy(cursor_pos);
		p->set_color(Theme::_default.text.with_alpha(0.05f));
		if (color_space_shaders == ColorSpace::Linear)
			p->set_color(Theme::_default.text.with_alpha(0.012f)); // FIXME find a more correct/intuitive way
		p->draw_rect({area.x1, area.x2, pos.y, pos.y + cache.line_height[0]});
	}

	// selection
	if (cursor_pos != selection_start) {
		p->set_color(color(0.4f, 0.3f, 0.3f, 1.0f));
		auto a = cursor_pos;
		auto b = selection_start;
		if (a > b)
			std::swap(a, b);
		const auto lp0 = index_to_line_pos(a);
		const auto lp1 = index_to_line_pos(b);
		for (int l=lp0.line; l<=lp1.line; l++) {
			float x0 = (l == lp0.line) ? index_to_xy(a).x : text_x0;
			float x1 = (l == lp1.line) ? index_to_xy(b).x : text_x0 + cache.line_width[l];
			p->draw_rect({x0, x1, cache.line_y0[l], cache.line_y0[l] + cache.line_height[0]});
		}
		if (lp1.line == lp0.line) {
			const vec2 pos0 = index_to_xy(a);
			const vec2 pos1 = index_to_xy(b);
			p->draw_rect({pos0.x, pos1.x, pos0.y, pos0.y + cache.line_height[0]});
		}
	}


	// text
	color col0 = Theme::_default.text_label;
	if (!enabled)
		col0 = Theme::_default.text_disabled;
	p->set_color(col0);
	const float dy = (line_height - inner_height) / 2;
	for (const auto& [line, l]: enumerate(cache.lines)) {
		if (cache.line_y0[line] + cache.line_height[line] < area.y1)
			continue;
		if (cache.line_y0[line] > area.y2)
			continue;

		// indentation lines
		if (show_indents and l.head(2) == "\t\t") {
			p->set_color(Theme::_default.text.with_alpha(0.08f));
			if (color_space_shaders == ColorSpace::Linear)
				p->set_color(Theme::_default.text.with_alpha(0.02f)); // FIXME find a more correct/intuitive way
			for (int i=1; i<l.num-1; i++) {
				p->draw_line({text_x0 + tab_dx*(float)i, cache.line_y0[line]}, {text_x0 + tab_dx*(float)i, cache.line_y0[line+1]});
				if (l[i+1] != '\t')
					break;
			}
		}

		// text
		if (markups.num > 0 or annotations.num > 0) {
			int i0 = cache.line_first_index[line];
			int i1 = i0 + l.num;
			float x0 = text_x0;

			for (const auto& m: annotations)
				if (m.i1 >= i0 and m.i0 <= i1) {
					p->set_color(Red.with_alpha(0.20f));
					if (color_space_shaders == ColorSpace::Linear)
						p->set_color(Red.with_alpha(0.10f));
					const auto p0 = index_to_xy(max(m.i0, i0));
					const auto p1 = index_to_xy(min(m.i1, i1));
					//p->set_roundness(Theme::_default.button_radius);
					p->draw_rect({p0.x, p1.x, p0.y, p1.y + line_height});
					p->set_roundness(0);
				}

			for (const auto& m: markups) {
				if (m.i1 >= i0 and m.i0 <= i1) {
					if (m.i0 > i0) {
						// before marker
						p->set_font(font_name, font_size, false, false);
						p->set_color(col0);
						string t = text.sub(i0, m.i0);
						p->draw_str({x0, cache.line_y0[line] + dy}, t);
						x0 += p->get_str_width(t);
						i0 = m.i0;
					}

					{
						// marker
						p->set_color(m.col);
						p->set_font(font_name, font_size, m.flags & FontFlags::Bold, m.flags & FontFlags::Italic);
						string t = text.sub(i0, min(m.i1, i1));
						p->draw_str({x0, cache.line_y0[line] + dy}, t);
						x0 += p->get_str_width(t);
						i0 = min(m.i1, i1);
					}
				}
			}

			if (i0 < i1) {
				// after markers
				p->set_color(col0);
				p->set_font(font_name, font_size, false, false);
				string t = text.sub(i0, i1);
				p->draw_str({x0, cache.line_y0[line] + dy}, t);
			}

		} else {
			p->draw_str({text_x0, cache.line_y0[line] + dy}, l);
		}
	}

	// cursor
	if (has_focus() and enabled) {
		const vec2 pos = index_to_xy(cursor_pos);
		p->set_line_width(2);
		p->set_color(col0);
		p->draw_line({pos.x+1, pos.y}, {pos.x+1, pos.y + cache.line_height[0]});
	}

	p->set_clip(clip0);

#ifdef PERF_OUT
	float t = timer.get();
	msg_write(f2s(t * 1000, 2));
#endif
}

string Edit::get_range(Index _i0, Index _i1) const {
	auto i0 = min(_i0, _i1);
	auto i1 = max(_i0, _i1);
	return text.sub(i0, i1);
}

static bool is_word_char(unsigned char c) {
	return isalnum(c) or c == '_';
}

// TODO better operator handling...
Edit::Index Edit::find_word_start(Index i0) const {
	while (true) {
		auto i = prior_index(i0);
		if (i == i0 or (is_word_char(text[i0]) and !is_word_char(text[i])))
			return i0;
		i0 = i;
	}
}

Edit::Index Edit::find_word_end(Index i0) const {
	while (true) {
		auto i = next_index(i0);
		if (i == i0 or (is_word_char(text[i0]) and !is_word_char(text[i])))
			return i;
		i0 = i;
	}
}

void Edit::delete_range(Index i0, Index i1) {
	replace_range(i0, i1, "");
}

void Edit::delete_selection() {
	delete_range(selection_start, cursor_pos);
}

// i0 <= i1
void Edit::_replace_range(Index i0, Index i1, const string& t) {
	clean_markup(i0, i1);
	for (auto& m: markups)
		if (m.i0 >= i1) {
			m.i0 += (i0 - i1) + t.num;
			m.i1 += (i0 - i1) + t.num;
		}
	for (auto& m: annotations)
		if (m.i0 >= i1) {
			m.i0 += (i0 - i1) + t.num;
			m.i1 += (i0 - i1) + t.num;
		}

	text = text.sub_ref(0, i0) + t + text.sub_ref(i1);
	cache.rebuild(text);
	auto map_index = [i0, i1, &t] (int index) {
		if (index >= i1)
			return index - (i1 - i0) + t.num;
		if (index >= i0)
			return i0 + t.num;
		return index;
	};
	cursor_pos = map_index(cursor_pos);
	if (user_editing)
		_cursor_preferred_col = index_to_column(cursor_pos);
	//scroll_into_view(cursor_pos);
	selection_start = map_index(selection_start);
	on_edit();
	if (user_editing)
		emit_event(event_id::Changed, true);
}

void Edit::clear_history() {
	history.clear();
	current_history_index = 0;
	save_history_index = -1;
}

void Edit::set_save_state() {
	save_history_index = current_history_index;
	emit_event(event_id::Changed, true);
}

bool Edit::is_save_state() const {
	return current_history_index == save_history_index;
}

bool Edit::is_undoable() const {
	return current_history_index > 0;
}

bool Edit::is_redoable() const {
	return current_history_index < history.num;
}

void Edit::undo() {
	if (is_undoable()) {
		auto& op = history[-- current_history_index];
		string old = get_range(op.i0, op.i1);
		_replace_range(op.i0, op.i1, op.t);
		set_cursor_pos(op.i0 + op.t.num);
		op.i1 = op.i0 + op.t.num;
		op.t = old;
	}
}

void Edit::redo() {
	if (is_redoable()) {
		auto& op = history[current_history_index ++];
		string old = get_range(op.i0, op.i1);
		_replace_range(op.i0, op.i1, op.t);
		set_cursor_pos(op.i0 + op.t.num);
		op.i1 = op.i0 + op.t.num;
		op.t = old;
	}
}

void Edit::prune_history() {
	history.resize(current_history_index);
	if (save_history_index > current_history_index)
		save_history_index = -1;
}

void Edit::replace_range(Index _i0, Index _i1, const string& t) {
	auto i0 = min(_i0, _i1);
	auto i1 = max(_i0, _i1);
	string old = get_range(i0, i1);
	prune_history();
	history.add({i0, i0 + t.num, old});
	current_history_index ++;
	_replace_range(i0, i1, t);
}

void Edit::auto_insert(const string& t) {
	replace_range(selection_start, cursor_pos, t);
}

void Edit::set_cursor_pos(Index index, CursorMovingMode mode) {
	cursor_pos = index;
	if (mode != CursorMovingMode::Selecting)
		selection_start = index;
	scroll_into_view(cursor_pos, mode == CursorMovingMode::ShowContext);
	_cursor_preferred_col = index_to_column(cursor_pos);
	request_redraw();
}

void Edit::scroll_into_view(Index index, bool with_context) {
	_scroll_into_view_request = index;
	_scroll_into_view_with_context = with_context;
}

void Edit::_scroll_into_view(Index index, bool with_context) {
	if (!face)
		return;
	const auto xy = index_to_xy(index);
	if (xy.x < area.x1 + line_number_area_width)
		viewport_offset.x -= (area.x1 + line_number_area_width - xy.x);
	else if (xy.x > area.x2)
		viewport_offset.x += (xy.x - area.x2);
	if (with_context) {
		viewport_offset.y += (xy.y - area.center().y);
	} else {
		float dy = cache.line_height[0];
		if (xy.y - dy < area.y1)
			viewport_offset.y -= (area.y1 - xy.y) + dy;
		else if (xy.y + dy * 2 > area.y2)
			viewport_offset.y += (xy.y - area.y2) + dy * 2;
	}
	viewport_offset = vec2::max(vec2::min(viewport_offset, viewport_size()), vec2::ZERO);
	_scroll_into_view_request = base::None;
	run_later(0.01f, [this] {
		request_redraw();
	});
}


vec2 Edit::index_to_xy(Index index) const {
	if (!face)
		return {0,0};
	auto lp = index_to_line_pos(index);
	int first = cache.line_first_index[lp.line];
	face->set_size(font_size * ui_scale);
	auto dim = face->get_text_dimensions(text.sub_ref(first, index));
	float x = text_x0 + dim.bounding_width / ui_scale;
	float y0 = cache.line_y0[lp.line];
	return {x, y0};
}

Edit::Index Edit::xy_to_index(const vec2& pos) const {
	float dx = pos.x - text_x0;
	float dy = pos.y - cache.line_y0[0];

	face->set_size(font_size * ui_scale);
	int line_no = clamp((int)(dy / cache.line_height[0]), 0, cache.lines.num - 1);
	const auto& l = cache.lines[line_no];

	if (dx > cache.line_width[line_no])
		return line_pos_to_index({line_no, cache.line_num_characters[line_no]});

	int best_i = 0;
	float best_dx = 10000000;
	for (int i=0; i<l.num; i=next_utf8_index(l, i)) {
		auto dim = face->get_text_dimensions(l.sub_ref(0, i));
		float ddx = fabs(dim.bounding_width / ui_scale - dx);
		if (ddx < best_dx) {
			best_dx = ddx;
			best_i = i;
		}
	}
	return line_pos_to_index({line_no, best_i});
}


void Edit::draw_line_numbers(Painter* p, const color& bg) {
	const auto clip0 = p->clip();

	p->set_clip(area and clip0);

	p->set_font("monospace", font_size, false, false);
	//p->set_font(Theme::_default.font_name, Theme::_default.font_size, false, false);
	line_number_area_width = DEFAULT_LINE_NUMBER_WIDTH;//p->get_str_width(str(cache.lines.num));


	p->set_color(alt_background ? Theme::_default.background : color::mix(Theme::_default.background_active, bg, 0.7f));
	p->draw_rect({area.x1, area.x1 + line_number_area_width, area.y1, area.y2});


	for (const auto& m: annotations) {
		const auto p0 = index_to_xy(m.i0);
		p->set_color(Red.with_alpha(0.20f));
		if (color_space_shaders == ColorSpace::Linear)
			p->set_color(Red.with_alpha(0.10f));
		p->set_roundness(cache.line_height[0]/2);
		p->draw_rect({area.x1, area.x1 + line_number_area_width, p0.y, p0.y + cache.line_height[0]});
		p->set_roundness(0);
	}

	int cursor_line = index_to_line_pos(cursor_pos).line;
	float dy = -1;
	for (const auto& [l, y0]: enumerate(cache.line_y0))
		if (y0 + cache.line_height[l] > area.y1 and y0 < area.y2) {
			p->set_color(Theme::_default.text_disabled);
			if (l == cursor_line)
				p->set_color(Theme::_default.text);
			if (dy < 0) {
				auto size = p->get_str_size("0");
				dy = (cache.line_height[l] - size.y) / 2.0f;
			}
			p->draw_str({area.x1, y0 + dy}, format("%3d", l+1));
		}

	p->set_clip(clip0);
}


void Edit::_draw(Painter *p) {
	ui_scale = p->ui_scale.y;

	if (markup_dirty) {
		base::inplace_sort(markups, [] (const Markup& a, const Markup& b) {
			return a.i0 <= b.i0;
		});
		base::inplace_sort(annotations, [] (const Markup& a, const Markup& b) {
			return a.i0 <= b.i0;
		});
		markup_dirty = false;
	}

	// background
	color bg = Theme::_default.background_button;
	if (alt_background)
		bg = Theme::_default.background_low;
	p->set_color(bg);
	p->set_roundness(Theme::_default.button_radius);
	p->draw_rect(area);

	// focus frame
	if (has_focus() and show_focus_frame) {
		p->set_color(Theme::_default.background_button_primary.with_alpha(0.6f));
		p->draw_rect(area);

		float dr = Theme::_default.focus_frame_width;
		p->set_roundness(Theme::_default.button_radius - dr);
		p->set_color(bg);
		p->draw_rect(area.grow(-dr));
	}
	p->set_roundness(0);

	draw_text(p);

	if (show_line_numbers)
		draw_line_numbers(p, bg);

	p->set_font(Theme::_default.font_name, Theme::_default.font_size, false, false);
	p->set_line_width(1);
	p->set_roundness(0);

	if (_scroll_into_view_request)
		_scroll_into_view(*_scroll_into_view_request, _scroll_into_view_with_context);
}

// TODO count utf8 chars
Edit::LinePos Edit::index_to_line_pos(Index index) const {
	LinePos r = {0, 0};
	for (const auto& [line, first]: enumerate(cache.line_first_index)) {
		if (index < first)
			break;
		r = {line, index - first};
	}
	return r;
}

// TODO count utf8 chars
Edit::Index Edit::line_pos_to_index(const LinePos& lp) const {
	if (lp.line < 0)
		return 0;
	if (lp.line >= cache.lines.num)
		return text.num;
	return cache.line_first_index[lp.line] + clamp(lp.offset, 0, cache.line_num_characters[lp.line]);
}

int Edit::index_to_column(Index index) const {
	auto lp = index_to_line_pos(index);
	int i0 = cache.line_first_index[lp.line];
	auto line = get_range(i0, i0 + lp.offset);
	int col = 0;
	int offset = 0;
	while (true) {
		int next = next_utf8_index(line, offset);
		if (next == offset)
			break;
		if (line[offset] == '\t')
			col = ((col + tab_size) / tab_size) * tab_size;
		else
			col ++;
		offset = next;
	}
	return col;
}

Edit::Index Edit::column_to_index(int col_target, int line_no) const {
	if (line_no < 0)
		return 0;
	if (line_no >= cache.lines.num)
		return text.num;
	int i0 = cache.line_first_index[line_no];
	auto line = get_range(i0, i0 + cache.line_num_characters[line_no]);
	int col = 0;
	int offset = 0;
	while (col < col_target) {
		int next = next_utf8_index(line, offset);
		if (next == offset)
			break;
		if (line[offset] == '\t')
			col = ((col + tab_size) / tab_size) * tab_size;
		else
			col ++;
		if (col <= col_target)
			offset = next;
	}
	return clamp(i0 + offset, 0, text.num);
}

Edit::Index Edit::next_index(Index index) const {
	return next_utf8_index(text, index);
}

Edit::Index Edit::prior_index(Index index) const {
	return prior_utf8_index(text, index);
}

void Edit::add_markup(const Markup& m) {
	if (m.flags >= FontFlags::Error) {
		annotations.add(m);
		markup_dirty = true;
	} else {
		markups.add(m);
		markup_dirty = true;
	}
	request_redraw();
}

void Edit::clean_markup(Index i0, Index i1) {
	// markup completely covered? -> remove
	base::remove_if(markups, [i0, i1] (const Markup& m) {
		return i0 <= m.i0 and i1 >= m.i1;
	});
	// shrink?
	for (auto& m: markups) {
		if (m.i0 >= i0 and m.i0 <= i1)
			m.i0 = i1;
		if (m.i1 >= i0 and m.i1 <= i1)
			m.i1 = i0;
	}
	// middle of markup?
	Array<Markup> to_add;
	for (auto& m: markups)
		if (i0 > m.i0 and i1 < m.i1) {
			to_add.add({i1, m.i1, m.flags, m.col});
			m.i1 = i0;
		}
	for (const auto& m: to_add)
		add_markup(m);

	// annotations... meh :P
	base::remove_if(annotations, [i0, i1] (const Markup& m) {
		return i0 < m.i1 and i1 > m.i0;
	});

	markup_dirty = true;
	request_redraw();
}



void Edit::set_option(const string& key, const string& value) {
	if (key == "focusframe") {
		show_focus_frame = value._bool();
		request_redraw();
	} else if (key == "font") {
		font_name = value;
		request_redraw();
	} else if (key == "monospace") {
		font_name = "monospace";
		request_redraw();
	} else if (key == "fontsize") {
		font_size = value._float();
		request_redraw();
	} else if (key == "lineheightscale") {
		line_height_scale = value._float();
		request_redraw();
	} else if (key == "altbg") {
		alt_background = true;
		request_redraw();
	} else if (key == "linenumbers") {
		show_line_numbers = true;
		line_number_area_width = DEFAULT_LINE_NUMBER_WIDTH;
		request_redraw();
	} else if (key == "showindents") {
		show_indents = true;
		request_redraw();
	} else if (key == "savestate") {
		set_save_state();
	} else if (key == "resetsavestate") {
		save_history_index = -1;
		emit_event(event_id::Changed, true);
	} else if (key == "select") {
		set_cursor_pos(0);
		set_cursor_pos(text.num, CursorMovingMode::Selecting);
	} else {
		Control::set_option(key, value);
	}
}


}
