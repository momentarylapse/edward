/*
 * Theme.h
 *
 *  Created on: 06.06.2013
 *      Author: michi
 */

#pragma once

#include <lib/image/color.h>
#include "BaseParser.h"

namespace coding {

	struct ThemeContext {
		color fg = Black;
		color bg = White;
		bool set_bg = false;
		bool bold = false;
		bool italic = false;
	};

	struct Theme {
		string name;
		color bg;
		ThemeContext context[(int)MarkupType::NUM_TYPES];
		bool is_default, changed;
		Theme();
		Theme *copy(const string &name);
	};

	Array<Theme*> create_themes();
}
