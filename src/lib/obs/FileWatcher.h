//
// Created by michi on 9/28/26.
//

#pragma once

#include "Observable.h"
#if __has_include(<lib/os/path.h>)
// for using in the kaba "obs" package with minimal dependencies
#define FILEWATCHER_HAS_PATH
#include <lib/os/path.h>
#endif


namespace obs {

#ifndef FILEWATCHER_HAS_PATH
	using Path = string;
#endif

	class FileWatcher : public Node<VirtualBase> {
	public:
		FileWatcher();
		~FileWatcher() override;
		void add(const Path& path);
		void iterate();

		struct MoveInfo {
			Path from, to;
		};

		xsource<Path> out_edited{this, "edited"};
		xsource<Path> out_deleted{this, "deleted"};
		xsource<Path> out_created{this, "created"};
		xsource<MoveInfo> out_moved{this, "moved"};

		int epoll_fd;
		int inotify_fd;
		struct Item {
			int w;
			Path path;

			string last_move_from;
		};
		Array<Item> items;
	};
} // obs

