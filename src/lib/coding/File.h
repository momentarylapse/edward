//
// Created by michi on 11/22/26.
//

#pragma once

#include <lib/base/optional.h>

#if __has_include("../kaba/kaba.h")
#define SYNTAX_HIGHLIGHT_KABA
#include "../kaba/kaba.h"
#include "highlight/BaseParser.h"

namespace coding {
	struct Theme;
	class Parser;
	class ParserDB;

struct AutoCompleteData {
	struct Item {
		string name, context;
	};
	Array<Item> suggestions;
	int offset;
	void add(const string &name, const string &context);
	void append(const AutoCompleteData &d);
};

struct SymbolInfo {
	string description;
	Path filename;
	int position = -1;
	int line = -1;
};


struct CodeContext {
	kaba::Module* module = nullptr;
	const kaba::Class* c = nullptr;
	const kaba::Function* f = nullptr;
	const kaba::Block* b = nullptr;
	int start = -1, end = -1;
};

class File;

class Session {
public:
	//owned<kaba::IContext> context;
	Session();
	File* create_file(const Path& filename);

	owned<ParserDB> parser_db;
	Array<Theme*> themes;
	Theme* get_theme(const string& name);
};

class File {
public:
	File(Session* s, const Path& filename);
	void set_filename(const Path& filename);
	void update(const string& text);

	bool is_kaba() const;
	Array<Label> find_labels();
	Array<Error> find_errors();
	Array<Markup> create_markup(const string& text, int offset);
	MarkupType word_type(const string &name);
	AutoCompleteData run_autocomplete(const string &code, int offset);
	base::optional<SymbolInfo> symbol_info(const string& text, int offset, int length);

	CodeContext guess_context(int offset);

	Session* session;
	owned<kaba::IContext> context;
	Path filename;
	string current_code;
	shared<kaba::Module> module;
	owned<Parser> parser;
	Array<Error> errors;

	Array<CodeContext> block_map;
};

}
#endif
