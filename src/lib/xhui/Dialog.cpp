//
// Created by Michael Ankele on 2025-01-26.
//

#include "Dialog.h"

#include <lib/os/msg.h>

#include "Window.h"
#include "Theme.h"
#include "Painter.h"
#include "controls/Button.h"
#include "controls/Grid.h"
#include "controls/Label.h"

namespace xhui {

static constexpr float HEADER_HEIGHT = 35;

DialogFlags operator|(DialogFlags a, DialogFlags b) {
	return (DialogFlags)((int)a | (int)b);
}

bool operator&(DialogFlags a, DialogFlags b) {
	return (int)a & (int)b;
}

class DialogHeader : public Grid {
public:
	DialogHeader(const string& id, const string& title, const std::function<void()>& f) : Grid(id) {
		label = new Label(id + ":label", title);
		label->bold = true;
		label->align = Label::Align::Center;
		label->size_mode_x = SizeMode::Expand;
		close_button = new CallbackButton(id + ":close", "x", f);
		close_button->min_height_user = HEADER_HEIGHT-5;
		close_button->size_mode_y = SizeMode::Shrink;
		close_button->size_mode_x = SizeMode::Shrink;
		Grid::add_child(label, 0, 0);
		Grid::add_child(close_button, 1, 0);
	}
	void set_title(const string& title) {
		label->set_string(title);
	}
	Label* label;
	CallbackButton* close_button;
};

class DialogOutside : public Control {
public:
	explicit DialogOutside(const std::function<void()>& f) : Control(":outside:") {
		f_click = f;
	}
	void on_left_button_down(const vec2& m) override {
		f_click();
	}
	std::function<void()> f_click;
};

Dialog::Dialog(const string& _title, int _width, int _height, Panel* parent, DialogFlags _flags) : Panel("dialog") {
	type = ControlType::Dialog;
	flags = _flags;
	outside = new DialogOutside([this] {
		if (flags & DialogFlags::CloseByClickOutside)
			request_destroy();
	});
	if (!(flags & DialogFlags::NoHeader))
		header = new DialogHeader(id + ":header", _title, [this] {
			if (!handle_event(event_id::Close, event_id::Close, true))
				request_destroy();
		});
	min_width_user = (float)_width;
	min_height_user = (float)_height;
	pos = {0, 0};
	area = {0, min_width_user, 0, min_height_user};
	float wp = Theme::_default.window_padding;
	padding = rect(wp, wp, wp, wp);

	// forward default activation ([Return] key) to default button
	event_x("*", event_id::ActivateDialogDefault, [this] {
		for (auto c: controls)
			if (c->type == ControlType::Button) {
				auto b = static_cast<Button*>(c);
				if (b->_default)
					b->emit_event(event_id::Activate, true);
			}
	});
}

Dialog::Dialog(const string& id, Panel* parent) : Dialog("", 400, 300, parent) {
	from_resource(id);
}

Dialog::~Dialog() = default;

Array<const layout::Node*> Dialog::_get_children(ChildFilter f) const {
	Array<const Node*> r;
	r.add(outside.get());
	if (header)
		r.add(header.get());
	if (top_control)
		r.add(top_control.get());
	return r;
}

vec2 Dialog::get_content_min_size() const {
	vec2 s = Panel::get_content_min_size();
	if (header)
		s.y += HEADER_HEIGHT;//header->get_effective_min_size().y;
	return s;
}

void Dialog::negotiate_content_area(const rect& available) {
	outside->area = {0, 10000, 0, 10000}; // what could go wrong :P
	rect content_available = available;
	if (header) {
	//	area = {available.p00() - vec2(0, HEADER_HEIGHT), available.p11()};
		float h = HEADER_HEIGHT;//header->get_effective_min_size().y;
		header->negotiate_outer_area({area.p00(), area.p10() + vec2(0, h)});
		content_available.y1 += h;
	}
	if (top_control)
		top_control->negotiate_outer_area(content_available);
}

void Dialog::on_key_down(int key) {
	if (flags & DialogFlags::CloseByEscape and key == KEY_ESCAPE)
		request_destroy();
}


void Dialog::_draw(Painter* p) {
	p->set_color(Black.with_alpha(0.3f));
	p->set_roundness(25);
	p->softness = 50;
	p->draw_rect(area.grow(30));
	p->softness = 0;

	// background
	p->set_color(Theme::_default.background);
	p->set_roundness(Theme::_default.window_radius);
	p->draw_rect(area);
	p->set_roundness(0);

	if (header)
		header->_draw(p);
	if (top_control)
		top_control->_draw(p);
}

void Dialog::request_destroy() {
	_destroy_requested = true;
}

void Dialog::set_title(const string& title) {
	header->set_title(title);
}

rect Dialog::suggest_area(const rect& parent_area) const {
	const vec2 m = parent_area.center();
	const vec2 size = vec2::min(effective_min_size(), parent_area.size() - vec2(30, 30));
	if (flags & DialogFlags::FixedPosition)
		return {pos, pos + size};
	return {m - size/2, m + size/2};
}



Dialog* as_dialog(Control* c) {
	if (c->type == ControlType::Dialog)
		return static_cast<Dialog*>(c);
	return nullptr;
}



} // xhui