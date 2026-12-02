//
// Created by michi on 10/1/25.
//

#include "ComponentPanel.h"
#include "CameraPanel.h"
#include "LightPanel.h"
#include "LinkPanel.h"
#include "RigidBodyPanel.h"
#include "ModelRefPanel.h"
#include "EntityBasePanel.h"
#include "TerrainRefPanel.h"
#include "TemplateRefPanel.h"
#include "UserComponentPanel.h"
#include "../../data/DataWorld.h"
#include <y/world/components/Camera.h>
#include <ecs/Entity.h>
#include <y/world/components/Animator.h>
#include <y/world/components/Collider.h>
#include <y/world/components/Skeleton.h>
#include <y/world/components/RigidBody.h>
#include <y/world/components/Light.h>
#include <y/world/components/Link.h>
#include <y/world/Model.h>
#include <y/world/Terrain.h>

#include <lib/kaba/syntax/Class.h>
#include <lib/kaba/syntax/SyntaxTree.h>
#include <lib/kaba/Module.h>

#include <storage/Storage.h>
#include <storage/format/Format.h>
#include <stuff/PluginManager.h>
#include <lib/xhui/controls/ListView.h>
#include <lib/xhui/controls/Image.h>
#include <lib/xhui/xhui.h>
#include <lib/xhui/Theme.h>
#include <lib/base/iter.h>
#include <lib/ygraphics/graphics-impl.h>
#include <y/helper/ResourceManager.h>

#include "lib/kaba/parser/Parser.h"

ComponentContentsPanel::ComponentContentsPanel(DataWorld* _data, int _index) : Node<Panel>(p2s(this)) {
	data = _data;
	index = _index;

	// TODO... move outside...
	data->out_changed >> create_sink([this] {
		if (auto e = data->entity(index))
			if (!editing)
				update_ui();
	});
}


class DummyComponentPanel : public ComponentContentsPanel {
public:
	DummyComponentPanel(DataWorld* _data, int _index) : ComponentContentsPanel(_data, _index) {
		add_control("Label", "!italic,expandx,center\\no configuration", 0, 0, "message");
	}
};

#if 0
class MaterialComponentPanel : public xhui::Panel {
public:
	explicit MaterialComponentPanel(DataWorld* _data, yrenderer::Material* m, const Path& filename, std::function<void(const ComplexPath&)> _f_save) : Panel("material-panel") {
		from_source(R"foodelim(
Dialog material-panel ''
	Grid ? ''
		Grid ? ''
			Label ? 'Filename'
			Grid ? ''
				Button filename '' disabled
				Button load-material 'L' noexpandx
				Button save-material 'S' noexpandx
		---|
		TabControl ? 'Color\\Textures\\Shader'
			Grid ? ''
				Label ? 'Albedo' right disabled
				ColorButton albedo ''
				---|
				Label ? 'Emission' right disabled
				ColorButton emission ''
				---|
				Label ? 'Roughness' right disabled
				SpinButton roughness '' range=0:100:1
				---|
				Label ? 'Metal' right disabled
				SpinButton metal '' range=0:100:1
			ListView textures 'a\\filename' nobar format=it noexpandy height=200
			Grid ? ''
				Label ? 'Shader' right disabled
				Grid ? ''
					Button shader '' disabled
					Button load-shader 'L' noexpandx
)foodelim");
		auto list = dynamic_cast<xhui::ListView*>(get_control("textures"));
		list->column_factories[0].f_create = [] (const string& id) {
			auto im = new xhui::Image(id, "");
			im->min_width_user = 32;
			im->min_height_user = 32;
			im->size_mode_x = SizeMode::Shrink;
			im->size_mode_y = SizeMode::Shrink;
			return im;
		};
		data = _data;
		material = m;
		f_save = _f_save;
		set_string("filename", str(filename));
		set_string("shader", str(material->pass0.shader_path));
		set_color("albedo", material->albedo);
		set_color("emission", material->emission);
		set_float("roughness", material->roughness * 100);
		set_float("metal", material->metal * 100);
		fill_texture_list();

		event("load-material", [this] {

		});
		event("save-material", [this] {
			data->session->storage->file_dialog(FD_MATERIAL, true, true).then(f_save);
		});
		event("load-shader", [this] {
			data->session->storage->file_dialog(FD_SHADERFILE, false, true).then([this] (const auto& filename) {
				set_string("shader", str(filename.relative));
				material->pass0.shader_path = filename.relative;
			});
		});
		event("albedo", [this] {
			material->albedo = get_color("albedo");
		});
		event("emission", [this] {
			material->emission = get_color("emission");
		});
		event("roughness", [this] {
			material->roughness = get_float("roughness");
		});
		event("metal", [this] {
			material->metal = get_float("metal");
		});

		event("textures", [this] {
			int i = get_int("textures");
			if (i >= 0)
				data->session->storage->file_dialog(FD_TEXTURE, false, true).then([this, i] (const auto& filename) {
					material->textures[i] = data->session->resource_manager->load_texture(filename.relative);
					fill_texture_list();
					// TODO save by action
				});
		});
	}
	void fill_texture_list() {
		reset("textures");
		for (int i=0; i<min(MATERIAL_MAX_TEXTURES, material->textures.num); i++)
			add_string("textures", format("%s\\%s", xhui::texture_to_image(material->textures[i]), data->session->resource_manager->filename(material->textures[i].get())));
	}
	yrenderer::Material* material;
	DataWorld* data;
	std::function<void(const ComplexPath&)> f_save;
};
#endif

class UnknownComponentPanel : public ComponentContentsPanel {
public:
	explicit UnknownComponentPanel(DataWorld* _data, int _index, int _cindex) : ComponentContentsPanel(_data, _index) {
		from_source(R"foodelim(
Dialog unknown-component-panel ''
	Grid grid-variables ''
)foodelim");
		cindex = _cindex;

		auto e = data->entity(index);
		auto& cc = e->get_component<EdwardTag>()->unknown_components[cindex];
		data->session->plugin_manager->update_class(cc);
		set_string("group-component", cc.class_name + " (not found)");
		set_target("grid-variables");
		for (const auto& [i, v]: enumerate(cc.variables)) {
			add_control("Label", v.name, 0, i, "");
			//add_control("Label", v.type, 1, i, "");
			add_control("Edit", str(v.value), 2, i, format("var-%d", i));
		}
	}
	int cindex;
};

ComponentPanel::ComponentPanel(DataWorld* _data) : Panel("component-panel") {
	from_source(R"foodelim(
Dialog component-panel ''
	Grid card '' class=card
		Expander expander 'Component' markup expandx
			Grid contents ''
				.
				---|
				Separator ? "" horizontal
				---|
				Grid ? ''
					Label ? '' expandx
					Button edit 'Edit code' tooltip='Edit the script file that defines this component class' primary noexpandx
					Button delete 'Delete' tooltip='Remove component from entity' danger noexpandx
)foodelim");
	data = _data;
	event("delete", [this] {
		auto e = data->entity(entity_index);
		if (entity_index >= 0 and component_index >= 0) {
			if (unknown_component)
				data->entity_remove_unknown_component(e, component_index);
			else
				data->entity_remove_component(e, component_type);
		}
	});
	event("edit", [this] {
		if (entity_index >= 0 and component_index >= 0 and user_component) {
			auto t = data->entity(entity_index)->components[component_index]->component_type;
			int offset = t->owner->parser->Exp.token_offset(t->token_id);
			data->session->universal_edit(FD_SCRIPT, t->owner->module->filename, false, offset);
		}
	});
}

void ComponentPanel::update(int _entity_index, const string& category, int _component_index) {
	entity_index = _entity_index;
	component_index = _component_index;
	unknown_component = false;
	auto e = data->entity(entity_index);
	if (category == "e")
		set_class("Entity");
	else if (category == "c")
		set_class(e->components[component_index]->component_type);
	else {
		unknown_component = true;
		set_class(e->get_component<EdwardTag>()->unknown_components[component_index].class_name);
	}
	set_string("expander", "<b>" + component_class + "</b>");
	if (component_class != "Entity") {
		int h = component_class.hash() / 213;
		color c = color::mix(xhui::Theme::_default.text_label, color::from_hsb(0.03f * (float)h, 1.0f, 0.7f), 0.30f);
		set_string("expander", format("<b><span color='%s'>%s</span></b>", c.hex(), component_class));
	}
}

void ComponentPanel::set_class(const kaba::Class* _class) {
	if (_class == component_type)
		return;
	component_class = _class->name;
	component_type = _class;
	user_component = false;
	if (content_panel) {
		unembed(content_panel);
		content_panel = nullptr;
	}

	if (component_type == ModelRef::_class) {
		content_panel = new ModelRefPanel(data, entity_index);
	} else if (component_type == RigidBody::_class) {
		content_panel = new RigidBodyPanel(data, entity_index);
	} else if (component_type == MeshCollider::_class) {
		content_panel = new DummyComponentPanel(data, entity_index);
	} else if (component_type == TerrainCollider::_class) {
		content_panel = new DummyComponentPanel(data, entity_index);
	} else if (component_type == Skeleton::_class) {
		content_panel = new DummyComponentPanel(data, entity_index);
	} else if (component_type == Animator::_class) {
		content_panel = new DummyComponentPanel(data, entity_index);
	} else if (component_type == TerrainRef::_class) {
		content_panel = new TerrainRefPanel(data, entity_index);
	} else if (component_type == TemplateRef::_class) {
		content_panel = new TemplateRefPanel(data, entity_index);
	} else if (component_type == Camera::_class) {
		content_panel = new CameraPanel(data, entity_index);
	} else if (component_type == Light::_class) {
		content_panel = new LightPanel(data, entity_index);
	} else if (component_type == Link::_class) {
		content_panel = new LinkPanel(data, entity_index);
	} else {
		content_panel = new UserComponentPanel(data, entity_index, component_type);
		user_component = true;
	}

	embed("contents", 0, 0, content_panel);
	set_visible("delete", true);
	set_visible("edit", user_component);

	content_panel->update_ui();
}

void ComponentPanel::set_class(const string& _component_class) {
	if (_component_class == component_class)
		return;
	component_class = _component_class;
	component_type = nullptr;
	user_component = false;
	if (content_panel) {
		unembed(content_panel);
		content_panel = nullptr;
	}

	if (unknown_component) {
		content_panel = new UnknownComponentPanel(data, entity_index, component_index);
		user_component = true;
	} else if (component_class == "Entity") {
		content_panel = new EntityBasePanel(data, entity_index);
	}

	embed("contents", 0, 0, content_panel);
	set_visible("delete", component_class != "Entity");
	set_visible("edit", false);
	enable("edit", !unknown_component);

	content_panel->update_ui();
}

void ComponentPanel::set_selected(bool select) {
	expand("expander", select);
}

