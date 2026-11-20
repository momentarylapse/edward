/*
 * ParserKaba.cpp
 *
 *  Created on: 06.06.2013
 *      Author: michi
 */

#include "ParserKaba.h"
#include <lib/base/sort.h>
#include <lib/base/iter.h>
#include <lib/base/algo.h>
#include <lib/coding/File.h>
#include <lib/kaba/kaba.h>
#include <lib/kaba/parser/Parser.h>
#include <lib/os/file.h>
#include <lib/os/msg.h>


using namespace kaba;


namespace coding {

//static bool verbose = false;

ParserKaba::ParserKaba() : Parser("Kaba") {
	macro_begin = "#define";
	line_comment_begin = "#";
	string_sub_begin = "{{";
	string_sub_end = "}}";
	keywords.append(kaba::default_context->list_keywords());
	modifiers.append(kaba::default_context->list_modifiers());
	compiler_functions.append(kaba::default_context->list_special_functions());
	operator_functions.append(kaba::default_context->list_operator_functions());

	//for (auto &s: kaba::Statements)
	//	special_words.add(s.name);
}

void ParserKaba::clear_symbols() {
	types.clear();
	global_variables.clear();
	functions.clear();
	constants.clear();
}

void ParserKaba::prepare_symbols(const string &text, const Path& filename) {
}


Array<Label> ParserKaba::find_labels(const string& text) {
	Array<Label> labels;

	auto ff = [] (const string& s) {
		auto x = s.replace(" virtual ", " ").replace(" extern ", " ").replace(" mut ", " ").replace(" selfref ", " ").replace(" globalref ", " ").replace(" pure ", " ").replace(" override ", " ").replace(" static ", " ").replace(" as Sharable", "").replace(" as @noauto", "");
		int p = x.find(" extends ");
		if (p > 0)
			return x.head(p);
		return x;
	};

	auto lines = text.explode("\n");
	string last_class;
	for (const auto& [line_no, l]: enumerate(lines)) {
		if (l.num < 4)
			continue;
		auto ll = l.trim();
		int level = 0;
		if (l[0] == '\t')
			level ++;
		if (l[1] == '\t')
			level ++;
		if (l[2] == '\t')
			level ++;
		// meh :P
		int p0 = ll.find(" ");
		if (p0 < 0)
			continue;
		string cat = ll.head(p0);
		if (cat == "class" or cat == "struct" or cat == "namespace" or cat == "enum" or cat == "trait" or cat == "func" or cat == "macro") {
			// sub(1)... we keep " " at the beginning for cleaner removal of " extern " etc
			labels.add({cat, ff(ll.sub(p0)).sub(1), line_no, level});
		}
	}
	return labels;
}

Array<Error> ParserKaba::find_errors(const string &text) {
	Array<Error> errors;
	/*for (const auto& e: file->errors) {
		errors.add({.filename = e.filename, .message = e.message, .position = e.position});
	}*/
	return errors;
}

Array<Markup> ParserKaba::create_markup(const string &text, int offset) {
	return create_markup_default(text, offset);
}

}
