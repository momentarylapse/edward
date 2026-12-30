#pragma once

#include "Node.h"
#include <lib/base/sort.h>

namespace layout {

// "up" - from leaves to root
// - F : Node* -> bool
//     (return: finished/stop)
template<class F>
bool visit_up(Node* node, const vec2& p, F f) {
	// branch filter
	if (!node->area.inside(p) or !node->visible)
		return false;

	// children?
	for (auto c: base::reverse(node->_get_children(ChildFilter::OnlyActive)))
		if (c->area.inside(p) and c->visible) {
			if (visit_up(const_cast<Node*>(c), p, f))
				return true;
		}

	// self
	if (node->ignore_hover)
		return false;
	return f(node);
}

/*template<class F>
void iterate_down(Node* root, const vec2& p, F f) {
	Array<const Node*> seeds = {root};
	int cur_seed = 0;

	// we might need multiple seeds, if we encounter Overlays!

	const Node* best = nullptr;
	while (cur_seed < seeds.num) {
		auto c = seeds[cur_seed ++];
		while (c) {
			if (c->area.inside(p) and !c->ignore_hover and c->visible)
				best = c;
			const Node* next = nullptr;
			for (auto cc: c->_get_children(ChildFilter::OnlyActive))
				if (cc->area.inside(p) and cc->visible) {
					if (next)
						seeds.add(cc);
					else
						next = cc;
				}
			c = next;
		}
	}
}*/

}
