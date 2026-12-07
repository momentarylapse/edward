//
// Created by Michael Ankele on 2025-02-03.
//

#pragma once

#include "Button.h"
#include "../../image/color.h"

namespace xhui {

class ColorButton : public Button {
public:
	explicit ColorButton(const string& id);
	void _draw(Painter* p) override;

	void on_click() override;

	color _color; // internal (color_space_input)
	void set_color(const color& c) override;
	color get_color() override;

	bool with_alpha = false;
	ColorSpace color_space_user;
	void set_option(const string& key, const string& value) override;

	color color_to_user(const color &c) const;
	color color_from_user(const color &c) const;
};

} // xhui
