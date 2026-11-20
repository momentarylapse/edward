/*
 * ParserKaba.h
 *
 *  Created on: 06.06.2013
 *      Author: michi
 */

#pragma once

#include "BaseParser.h"

namespace coding {
	class File;
}

namespace coding {


class ParserKaba : public Parser {
public:
	ParserKaba();

	Array<Label> find_labels(const string &text) override;
	Array<Error> find_errors(const string &text) override;
	Array<Markup> create_markup(const string &text, int offset) override;

	void clear_symbols();
	void prepare_symbols(const string &text, const Path& filename) override;

	//owned<coding::File> file;
};

}

