#ifdef TOOLS_ENABLED

#include "fmod_editor_plugin.h"

#include "resources/fmod_plugins_settings.h"

#include <constants.h>
#include <resources/fmod_settings.h>

#ifdef GDEXTENSION
#include <classes/project_settings.hpp>
#include <core/object.hpp>
#include <variant/typed_array.hpp>

using namespace godot;
#else
#include "core/config/project_settings.h"
#include "core/io/image.h"
#include "core/object/callable_mp.h"
#include "core/object/object.h"
#include "core/variant/typed_array.h"
#include "editor/editor_interface.h"
#include "helpers/files.h"
#include "nodes/fmod_bank_loader.h"
#include "nodes/fmod_event_emitter_2d.h"
#include "nodes/fmod_event_emitter_3d.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/check_button.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/option_button.h"
#include "scene/gui/spin_box.h"
#include "scene/gui/tree.h"
#include "scene/resources/image_texture.h"
#include "servers/display/display_server.h"
#include "studio/fmod_event_description.h"
#include "studio/fmod_parameter_description.h"
#endif

static String get_setting_path(const char* p_option) {
    return vformat("%s/%s", FMOD_SETTINGS_BASE_PATH, p_option);
}

#ifndef GDEXTENSION
static String get_bank_element_path(Object* p_object) {
    if (FmodBank* bank = Object::cast_to<FmodBank>(p_object)) { return bank->get_godot_res_path(); }
    if (FmodEventDescription* event = Object::cast_to<FmodEventDescription>(p_object)) { return event->get_path(); }
    if (FmodBus* bus = Object::cast_to<FmodBus>(p_object)) { return bus->get_path(); }
    if (FmodVCA* vca = Object::cast_to<FmodVCA>(p_object)) { return vca->get_path(); }
    return String();
}

static void add_elements_to_tree(
    Tree* p_tree,
    TreeItem* p_parent,
    const Array& p_elements,
    const String& p_category_name,
    const String& p_search,
    const Ref<Texture2D>& p_icon
) {
    TreeItem* category = nullptr;
    for (int i = 0; i < p_elements.size(); ++i) {
        Variant element = p_elements[i];
        Object* object = element;
        if (object == nullptr) { continue; }
        String path = get_bank_element_path(object);
        if (!path.to_lower().contains(p_search)) { continue; }
        if (category == nullptr) {
            category = p_tree->create_item(p_parent);
            category->set_text(0, p_category_name);
            category->set_icon(0, p_icon);
        }
        TreeItem* item = p_tree->create_item(category);
        item->set_text(0, path);
        item->set_metadata(0, element);
        item->set_icon(0, p_icon);
    }
}
#endif

static bool move_old_setting(const char* p_old_option, const char* p_option) {
    ProjectSettings* project_settings = ProjectSettings::get_singleton();
    if (!project_settings->has_setting(get_setting_path(p_old_option))) { return false; }
    project_settings->set_setting(
        get_setting_path(p_option),
        project_settings->get_setting(get_setting_path(p_old_option))
    );
    project_settings->set_setting(get_setting_path(p_old_option), Variant());
    return true;
}

static bool remove_old_setting(const char* p_old_option) {
    ProjectSettings* project_settings = ProjectSettings::get_singleton();
    if (!project_settings->has_setting(get_setting_path(p_old_option))) { return false; }
    project_settings->set_setting(get_setting_path(p_old_option), Variant());
    return true;
}

#ifndef GDEXTENSION
FmodEditorPlugin::FmodEditorPlugin() {
    Ref<Image> image = memnew(Image);
    String icon_svg =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" viewBox="0 0 16 16"><path fill="#6ccdf4" d="M3 2h7v1.6H4.8v2h4.8v1.6H4.8V13H3z"/><path fill="none" stroke="#6ccdf4" stroke-width="1.4" d="M11 5c1.8 1.5 1.8 4.5 0 6"/></svg>)";
    if (image->load_svg_from_string(icon_svg) == OK) {
        module_icon = ImageTexture::create_from_image(image);
    } else {
        GODOT_LOG_ERROR("FMOD editor icon could not be created.");
    }
}
#endif

void FmodEditorPlugin::initialize_editor() {
    ProjectSettings* project_settings = ProjectSettings::get_singleton();
    Ref<FmodSettings> defaults;
    defaults.instantiate();

    bool moved = false;
    for (const FmodProjectSetting& setting : FmodSettings::PROJECT_SETTINGS) {
        if (setting.old_path) { moved |= move_old_setting(setting.old_path, setting.path); }
    }
    moved |= move_old_setting("Plugins/path_to_plugin_configuration", FmodPluginsSettings::RESOURCE_OPTION);
    moved |= remove_old_setting("3D Settings/distance_factor");
    moved |= remove_old_setting("Spatialization/distance_factor");
    if (moved) { project_settings->save(); }

    String auto_initialize = get_setting_path(FMOD_SETTING_AUTO_INITIALIZE);
    add_setting(auto_initialize, DEFAULT_AUTO_INITIALIZE, Variant::BOOL);
    // Project Settings lists settings in creation order, which differs between new projects and projects that saved
    // some.
    int order = project_settings->get_order(auto_initialize);
    Dictionary properties;

#ifdef GDEXTENSION
    TypedArray<Dictionary> property_list = defaults->get_property_list();

    for (int i = 0; i < property_list.size(); ++i) {
        Dictionary property = property_list[i];
        properties[property["name"]] = property;
    }
#else
    List<PropertyInfo> property_list;
    defaults->get_property_list(&property_list);

    for (const PropertyInfo& E : property_list) {
        Dictionary property;
        property["name"] = E.name;
        property["type"] = E.type;
        property["hint"] = E.hint;
        property["hint_string"] = E.hint_string;
        properties[E.name] = property;
    }
#endif

    for (const FmodProjectSetting& setting : FmodSettings::PROJECT_SETTINGS) {
        String path = get_setting_path(setting.path);
        Dictionary property = properties[setting.property];
        add_setting(
            path,
            defaults->get(setting.property),
            static_cast<Variant::Type>(static_cast<int>(property["type"])),
            static_cast<PropertyHint>(static_cast<int>(property["hint"])),
            property["hint_string"],
            setting.basic
        );
        project_settings->set_order(path, ++order);
    }
    String plugins = get_setting_path(FmodPluginsSettings::RESOURCE_OPTION);
    add_setting(plugins, FmodPluginsSettings::DEFAULT_RESOURCE_OPTION, Variant::STRING, PROPERTY_HINT_FILE);
    project_settings->set_order(plugins, ++order);

    update_godot_bus_settings_visibility();
    project_settings->connect(
        "settings_changed",
        callable_mp(this, &FmodEditorPlugin::update_godot_bus_settings_visibility)
    );
#ifndef GDEXTENSION
    module_export_plugin.instantiate();
    add_export_plugin(module_export_plugin);

    module_inspector_plugin = memnew(FmodModuleInspectorPlugin(this));
    add_inspector_plugin(module_inspector_plugin);

    create_main_screen();
    load_project_banks();
#endif
}

#ifdef GDEXTENSION
void FmodEditorPlugin::_ready() {
    initialize_editor();
}
#else
void FmodEditorPlugin::_notification(int p_what) {
    switch (p_what) {
        case NOTIFICATION_READY:
            initialize_editor();
            break;
        case NOTIFICATION_EXIT_TREE:
            stop_audition();
            if (module_inspector_plugin.is_valid()) { remove_inspector_plugin(module_inspector_plugin); }
            if (module_export_plugin.is_valid()) { remove_export_plugin(module_export_plugin); }
            if (main_screen != nullptr) {
                if (main_screen->get_parent() != nullptr) {
                    main_screen->get_parent()->remove_child(main_screen);
                }
                memdelete(main_screen);
                main_screen = nullptr;
            }
            project_banks.clear();
            restore_node_icons();
            break;
    }
}

bool FmodEditorPlugin::has_main_screen() const {
    return true;
}

String FmodEditorPlugin::get_plugin_name() const {
    return "FMOD";
}

const Ref<Texture2D> FmodEditorPlugin::get_plugin_icon() const {
    return module_icon;
}

void FmodEditorPlugin::make_visible(bool p_visible) {
    if (main_screen == nullptr) { return; }
    if (!p_visible && selection_target.is_valid()) {
        selection_target = ObjectID();
        selecting_bank = false;
        refresh_tree();
    }
    main_screen->set_visible(p_visible);
    if (p_visible) { refresh_tree(); }
}

void FmodEditorPlugin::create_main_screen() {
    main_screen = memnew(VBoxContainer);
    main_screen->set_name("FmodModuleEditor");
    main_screen->set_h_size_flags(Control::SIZE_EXPAND_FILL);
    main_screen->set_v_size_flags(Control::SIZE_EXPAND_FILL);

    HBoxContainer* toolbar = memnew(HBoxContainer);
    main_screen->add_child(toolbar);

    search_field = memnew(LineEdit);
    search_field->set_placeholder("Search FMOD banks and objects");
    search_field->set_h_size_flags(Control::SIZE_EXPAND_FILL);
    toolbar->add_child(search_field);
    search_field->connect("text_changed", callable_mp(this, &FmodEditorPlugin::on_search_changed));

    Button* refresh_button = memnew(Button);
    refresh_button->set_text("Refresh Banks");
    toolbar->add_child(refresh_button);
    refresh_button->connect("pressed", callable_mp(this, &FmodEditorPlugin::load_project_banks));

    Button* copy_path_button = memnew(Button);
    copy_path_button->set_text("Copy Path");
    toolbar->add_child(copy_path_button);
    copy_path_button->connect("pressed", callable_mp(this, &FmodEditorPlugin::copy_selected_path));

    Button* copy_guid_button = memnew(Button);
    copy_guid_button->set_text("Copy GUID");
    toolbar->add_child(copy_guid_button);
    copy_guid_button->connect("pressed", callable_mp(this, &FmodEditorPlugin::copy_selected_guid));

    play_button = memnew(Button);
    play_button->set_text("Play");
    play_button->set_disabled(true);
    toolbar->add_child(play_button);
    play_button->connect("pressed", callable_mp(this, &FmodEditorPlugin::play_selected_event));

    stop_button = memnew(Button);
    stop_button->set_text("Stop");
    stop_button->set_disabled(true);
    toolbar->add_child(stop_button);
    stop_button->connect("pressed", callable_mp(this, &FmodEditorPlugin::stop_audition));

    fade_out_toggle = memnew(CheckButton);
    fade_out_toggle->set_text("Allow fade out");
    fade_out_toggle->set_pressed(true);
    toolbar->add_child(fade_out_toggle);

    bank_tree = memnew(Tree);
    bank_tree->set_columns(1);
    bank_tree->set_hide_root(true);
    bank_tree->set_h_size_flags(Control::SIZE_EXPAND_FILL);
    bank_tree->set_v_size_flags(Control::SIZE_EXPAND_FILL);
    main_screen->add_child(bank_tree);
    bank_tree->connect("item_selected", callable_mp(this, &FmodEditorPlugin::on_tree_item_selected));

    parameter_container = memnew(VBoxContainer);
    parameter_container->set_h_size_flags(Control::SIZE_EXPAND_FILL);
    parameter_container->hide();
    main_screen->add_child(parameter_container);

    EditorInterface::get_singleton()->get_editor_main_screen()->add_child(main_screen);
    main_screen->hide();
    set_node_icons();
}

void FmodEditorPlugin::set_node_icons() {
    if (module_icon.is_null()) { return; }

    editor_theme = EditorInterface::get_singleton()->get_editor_theme();
    const StringName icon_names[] =
        {"FmodEventEmitter2D", "FmodEventEmitter3D", "FmodListener2D", "FmodListener3D", "FmodBankLoader"};
    for (int i = 0; i < 5; ++i) {
        had_node_icons[i] = editor_theme->has_icon(icon_names[i], "EditorIcons");
        if (had_node_icons[i]) { previous_node_icons[i] = editor_theme->get_icon(icon_names[i], "EditorIcons"); }
        editor_theme->set_icon(icon_names[i], "EditorIcons", module_icon);
    }
}

void FmodEditorPlugin::restore_node_icons() {
    if (editor_theme.is_null()) { return; }

    const StringName icon_names[] =
        {"FmodEventEmitter2D", "FmodEventEmitter3D", "FmodListener2D", "FmodListener3D", "FmodBankLoader"};
    for (int i = 0; i < 5; ++i) {
        if (had_node_icons[i]) {
            editor_theme->set_icon(icon_names[i], "EditorIcons", previous_node_icons[i]);
        } else {
            editor_theme->clear_icon(icon_names[i], "EditorIcons");
        }
    }
}

void FmodEditorPlugin::load_project_banks() {
    stop_audition();
    bank_tree->clear();
    selected_description.unref();
    project_banks.clear();

    String banks_root =
        ProjectSettings::get_singleton()->get_setting(get_setting_path(FmodSettings::BANKS_PATH_OPTION), String());
    PackedStringArray bank_paths;
    list_files_in_folder(bank_paths, banks_root, ".bank");
    bank_paths.sort();

    String master_strings_path = banks_root.path_join("Master.strings.bank");
    String master_path = banks_root.path_join("Master.bank");
    bool has_master_strings = bank_paths.has(master_strings_path);
    bool has_master = bank_paths.has(master_path);
    if (!has_master_strings) {
        GODOT_LOG_WARNING(vformat("FMOD master strings bank not found: %s", master_strings_path));
    }
    if (!has_master) { GODOT_LOG_WARNING(vformat("FMOD master bank not found: %s", master_path)); }
    if (!has_master_strings || !has_master) {
        refresh_tree();
        return;
    }

    Ref<FmodBank> master_strings_bank = FmodServer::get_singleton()->load_bank(master_strings_path, FmodBank::NORMAL);
    if (master_strings_bank.is_null()) {
        refresh_tree();
        return;
    }
    project_banks.push_back(master_strings_bank);
    Ref<FmodBank> master_bank = FmodServer::get_singleton()->load_bank(master_path, FmodBank::NORMAL);
    if (master_bank.is_null()) {
        project_banks.clear();
        refresh_tree();
        return;
    }
    project_banks.push_back(master_bank);
    for (const String& bank_path : bank_paths) {
        if (bank_path == master_strings_path || bank_path == master_path) { continue; }
        Ref<FmodBank> bank = FmodServer::get_singleton()->load_bank(bank_path, FmodBank::NORMAL);
        if (bank.is_valid()) { project_banks.push_back(bank); }
    }

    refresh_tree();
}

void FmodEditorPlugin::refresh_tree() {
    if (bank_tree == nullptr) { return; }
    bank_tree->clear();
    selected_description.unref();
    audition_parameter_values.clear();
    parameter_container->hide();
    play_button->set_disabled(true);
    stop_button->set_disabled(audition_event.is_null());

    TreeItem* root = bank_tree->create_item();
    String search = search_field->get_text().to_lower();

    for (const Ref<FmodBank>& bank : project_banks) {
        String bank_path = bank->get_godot_res_path();
        if (selecting_bank) {
            if (bank_path.to_lower().contains(search)) {
                TreeItem* item = bank_tree->create_item(root);
                item->set_text(0, bank_path);
                item->set_metadata(0, bank);
                item->set_icon(0, module_icon);
            }
            continue;
        }

        TreeItem* bank_item = bank_tree->create_item(root);
        bank_item->set_text(0, bank_path);
        bank_item->set_metadata(0, bank);
        bank_item->set_icon(0, module_icon);

        Array buses = bank->get_bus_list();
        Array vcas = bank->get_vca_list();
        Array events = bank->get_description_list();

        if (selection_target.is_valid()) {
            add_elements_to_tree(bank_tree, bank_item, events, "Events", search, module_icon);
        } else {
            add_elements_to_tree(bank_tree, bank_item, buses, "Buses", search, module_icon);
            add_elements_to_tree(bank_tree, bank_item, vcas, "VCAs", search, module_icon);
            add_elements_to_tree(bank_tree, bank_item, events, "Events", search, module_icon);
        }
    }
}

void FmodEditorPlugin::on_search_changed(const String&) {
    refresh_tree();
}

void FmodEditorPlugin::on_tree_item_selected() {
    TreeItem* item = bank_tree->get_selected();
    if (item == nullptr) { return; }
    Variant metadata = item->get_metadata(0);
    Object* selected_object = metadata;
    if (selected_object == nullptr) { return; }

    stop_audition();
    selected_description = Ref<FmodEventDescription>(Object::cast_to<FmodEventDescription>(selected_object));
    bool has_event = selected_description.is_valid();
    play_button->set_disabled(!has_event);
    stop_button->set_disabled(audition_event.is_null());
    update_audition_parameters();
    if (selection_target.is_valid()) { select_tree_item(); }
}

void FmodEditorPlugin::play_selected_event() {
    if (selected_description.is_null()) { return; }
    stop_audition();
    audition_event = FmodServer::get_singleton()->create_event_instance_from_description(selected_description);
    if (audition_event.is_null()) { return; }
    for (const KeyValue<uint64_t, Variant>& parameter : audition_parameter_values) {
        const uint64_t parameter_id = parameter.key;
        const Variant& value = parameter.value;
        if (value.get_type() == Variant::STRING) {
            audition_event->set_parameter_by_id_with_label(parameter_id, static_cast<String>(value));
        } else {
            audition_event->set_parameter_by_id(parameter_id, static_cast<float>(value));
        }
    }
    audition_event->start();
    stop_button->set_disabled(false);
}

void FmodEditorPlugin::stop_audition() {
    if (audition_event.is_null()) { return; }
    audition_event->stop(
        fade_out_toggle != nullptr && fade_out_toggle->is_pressed() ? FmodEvent::ALLOWFADEOUT : FmodEvent::IMMEDIATE
    );
    audition_event->release();
    audition_event.unref();
    if (stop_button != nullptr) { stop_button->set_disabled(true); }
}

void FmodEditorPlugin::update_audition_parameters() {
    if (parameter_container == nullptr) { return; }
    parameter_container->queue_free();
    parameter_container = memnew(VBoxContainer);
    parameter_container->set_h_size_flags(Control::SIZE_EXPAND_FILL);
    main_screen->add_child(parameter_container);

    if (selected_description.is_null()) {
        parameter_container->hide();
        return;
    }

    Array parameters = selected_description->get_parameters();
    for (int i = 0; i < parameters.size(); ++i) {
        Ref<FmodParameterDescription> parameter = parameters[i];
        if (parameter.is_null() || parameter->is_global() || parameter->is_automatic() || parameter->is_read_only()) {
            continue;
        }

        PackedStringArray labels;
        int default_label = -1;
        if (parameter->is_labeled()) {
            labels = selected_description->get_parameter_labels_by_id(parameter->get_id());
            default_label = static_cast<int>(parameter->get_default_value());
            if (default_label < 0 || default_label >= labels.size()) { continue; }
        }

        HBoxContainer* row = memnew(HBoxContainer);
        parameter_container->add_child(row);
        Label* label = memnew(Label);
        label->set_text(parameter->get_name());
        label->set_custom_minimum_size(Size2(180, 0));
        row->add_child(label);

        uint64_t parameter_id = parameter->get_id();
        if (parameter->is_labeled()) {
            OptionButton* option = memnew(OptionButton);
            option->set_h_size_flags(Control::SIZE_EXPAND_FILL);
            for (const String& item : labels) {
                option->add_item(item);
            }
            option->select(default_label);
            row->add_child(option);
            option->connect(
                "item_selected",
                callable_mp(this, &FmodEditorPlugin::on_parameter_label_selected).bind(parameter_id, labels)
            );
            audition_parameter_values[parameter_id] = labels[default_label];
        } else {
            SpinBox* spin_box = memnew(SpinBox);
            spin_box->set_h_size_flags(Control::SIZE_EXPAND_FILL);
            spin_box->set_min(parameter->get_minimum());
            spin_box->set_max(parameter->get_maximum());
            spin_box->set_step(parameter->is_discrete() ? 1.0 : 0.01);
            spin_box->set_value(parameter->get_default_value());
            row->add_child(spin_box);
            spin_box->connect(
                "value_changed",
                callable_mp(this, &FmodEditorPlugin::on_parameter_value_changed).bind(parameter_id)
            );
            audition_parameter_values[parameter_id] = parameter->is_discrete()
                                                        ? static_cast<int64_t>(parameter->get_default_value())
                                                        : parameter->get_default_value();
        }
    }
    parameter_container->set_visible(parameter_container->get_child_count() > 0);
}

void FmodEditorPlugin::on_parameter_value_changed(double p_value, uint64_t p_id) {
    audition_parameter_values[p_id] = p_value;
    if (audition_event.is_valid()) { audition_event->set_parameter_by_id(p_id, p_value); }
}

void FmodEditorPlugin::on_parameter_label_selected(int p_index, uint64_t p_id, PackedStringArray p_labels) {
    if (p_index < 0 || p_index >= p_labels.size()) { return; }
    String label = p_labels[p_index];
    audition_parameter_values[p_id] = label;
    if (audition_event.is_valid()) { audition_event->set_parameter_by_id_with_label(p_id, label); }
}

void FmodEditorPlugin::select_tree_item() {
    Object* target = ObjectDB::get_instance(selection_target);
    TreeItem* item = bank_tree->get_selected();
    if (target == nullptr || item == nullptr) {
        selection_target = ObjectID();
        return;
    }

    Object* selected_object = item->get_metadata(0);
    if (selected_object == nullptr) { return; }

    if (selecting_bank) {
        FmodBank* bank = Object::cast_to<FmodBank>(selected_object);
        FmodBankLoader* bank_loader = Object::cast_to<FmodBankLoader>(target);
        if (bank == nullptr || bank_loader == nullptr) { return; }
        Array bank_paths = bank_loader->get_bank_paths();
        String bank_path = bank->get_godot_res_path();
        if (!bank_paths.has(bank_path)) {
            bank_paths.append(bank_path);
            bank_loader->set_bank_paths(bank_paths);
        }
    } else if (selected_description.is_valid()) {
        target->set("event_name", selected_description->get_path());
        target->set("event_guid", fmod_guid_to_string(selected_description->get_guid()));
        populate_event_parameters(target, selected_description);
    } else {
        return;
    }

    selection_target = ObjectID();
    selecting_bank = false;
    refresh_tree();
}

void FmodEditorPlugin::open_event_selector(ObjectID p_target) {
    selection_target = p_target;
    selecting_bank = false;
    search_field->clear();
    refresh_tree();
    EditorInterface::get_singleton()->set_main_screen_editor(get_plugin_name());
}

void FmodEditorPlugin::open_bank_selector(ObjectID p_target) {
    selection_target = p_target;
    selecting_bank = true;
    search_field->clear();
    refresh_tree();
    EditorInterface::get_singleton()->set_main_screen_editor(get_plugin_name());
}

void FmodEditorPlugin::populate_event_parameters(Object* p_target, const Ref<FmodEventDescription>& p_description) {
    p_target->call("tool_remove_all_parameters");
    Array parameters = p_description->get_parameters();
    for (int i = 0; i < parameters.size(); ++i) {
        Ref<FmodParameterDescription> parameter = parameters[i];
        if (parameter.is_null() || parameter->is_global() || parameter->is_automatic() || parameter->is_read_only()) {
            continue;
        }

        uint64_t parameter_id = parameter->get_id();
        String parameter_name = parameter->get_name();
        String prefix = vformat("fmod_parameters/%s", parameter_name);

        Variant::Type value_type = Variant::FLOAT;
        Variant value = parameter->get_default_value();
        if (parameter->is_labeled()) {
            value_type = Variant::STRING;
            PackedStringArray labels = p_description->get_parameter_labels_by_id(parameter_id);
            int default_label = static_cast<int>(parameter->get_default_value());
            if (default_label < 0 || default_label >= labels.size()) { continue; }
            value = labels[default_label];
            p_target->set(prefix + "/labels", labels);
        } else if (parameter->is_discrete()) {
            value_type = Variant::INT;
            value = static_cast<int64_t>(parameter->get_default_value());
        }

        p_target->set(prefix + "/id", static_cast<int64_t>(parameter_id));
        p_target->set(prefix, value);
        p_target->set(prefix + "/variant_type", static_cast<int64_t>(value_type));
    }
    p_target->notify_property_list_changed();
}

void FmodEditorPlugin::copy_selected_path() {
    TreeItem* item = bank_tree->get_selected();
    if (item == nullptr) { return; }
    Object* object = item->get_metadata(0);
    if (object == nullptr) { return; }
    String path = get_bank_element_path(object);
    if (!path.is_empty()) { DisplayServer::get_singleton()->clipboard_set(path); }
}

void FmodEditorPlugin::copy_selected_guid() {
    TreeItem* item = bank_tree->get_selected();
    if (item == nullptr) { return; }

    Object* object = item->get_metadata(0);
    if (object == nullptr || Object::cast_to<FmodBank>(object) != nullptr) { return; }

    String guid;

    if (FmodEventDescription* event = Object::cast_to<FmodEventDescription>(object)) {
        guid = fmod_guid_to_string(event->get_guid());
    } else if (FmodBus* bus = Object::cast_to<FmodBus>(object)) {
        guid = fmod_guid_to_string(bus->get_guid());
    } else if (FmodVCA* vca = Object::cast_to<FmodVCA>(object)) {
        guid = fmod_guid_to_string(vca->get_guid());
    }

    if (!guid.is_empty()) {
        DisplayServer::get_singleton()->clipboard_set(guid);
    }
}

FmodModuleInspectorPlugin::FmodModuleInspectorPlugin(FmodEditorPlugin* p_editor_plugin) {
    editor_plugin = p_editor_plugin;
}

bool FmodModuleInspectorPlugin::can_handle(Object* p_object) {
    return Object::cast_to<FmodEventEmitter2D>(p_object) != nullptr
        || Object::cast_to<FmodEventEmitter3D>(p_object) != nullptr
        || Object::cast_to<FmodBankLoader>(p_object) != nullptr;
}

void FmodModuleInspectorPlugin::parse_category(Object* p_object, const String& p_category) {
    if (Object::cast_to<FmodBankLoader>(p_object) != nullptr && p_category == "FmodBankLoader") {
        Button* button = memnew(Button);
        button->set_text("Add Bank from FMOD Explorer");
        button->connect(
            "pressed",
            callable_mp(editor_plugin, &FmodEditorPlugin::open_bank_selector).bind(p_object->get_instance_id())
        );
        add_custom_control(button);
    } else if ((Object::cast_to<FmodEventEmitter2D>(p_object) != nullptr && p_category == "FmodEventEmitter2D")
               || (Object::cast_to<FmodEventEmitter3D>(p_object) != nullptr && p_category == "FmodEventEmitter3D")) {
        Button* button = memnew(Button);
        button->set_text("Choose Event from FMOD Explorer");
        button->connect(
            "pressed",
            callable_mp(editor_plugin, &FmodEditorPlugin::open_event_selector).bind(p_object->get_instance_id())
        );
        add_custom_control(button);
    }
}

void FmodModuleInspectorPlugin::_bind_methods() {}
#endif

void FmodEditorPlugin::update_godot_bus_settings_visibility() {
    ProjectSettings* project_settings = ProjectSettings::get_singleton();
    int output_routing =
        project_settings->get_setting(get_setting_path(FmodSettings::OUTPUT_ROUTING_OPTION), FmodSettings::DEVICE);
    bool hidden = output_routing != FmodSettings::GODOT_BUS;
    if (hidden == godot_bus_settings_hidden) { return; }
    godot_bus_settings_hidden = hidden;

    for (const char* option :
         {FmodSettings::GODOT_AUDIO_BUS_OPTION,
          FmodSettings::GODOT_BUS_MIXING_OPTION,
          FmodSettings::SYNC_TO_GODOT_MIX_RATE_OPTION}) {
        project_settings->set_as_internal(get_setting_path(option), hidden);
    }

    // The Project Settings dialog rereads which settings it shows only when it rebuilds its sections.
    TypedArray<Node> inspectors =
        get_node_or_null(NodePath("/root"))->find_children("*", "SectionedInspector", true, false);
    for (int i = 0; i < inspectors.size(); ++i) {
        Object::cast_to<Node>(inspectors[i])->call("update_category_list");
    }
}

void FmodEditorPlugin::add_setting(
    const String& p_name,
    const Variant& p_default_value,
    Variant::Type p_type,
    PropertyHint p_hint,
    const String& p_hint_string,
    bool p_basic
) {
    if (!ProjectSettings::get_singleton()->has_setting(p_name)) {
        ProjectSettings::get_singleton()->set_setting(p_name, p_default_value);
    }

#ifdef GDEXTENSION
    Dictionary setting;
    setting["name"] = p_name;
    setting["type"] = p_type;
    setting["hint"] = p_hint;
    setting["hint_string"] = p_hint_string;

    ProjectSettings::get_singleton()->add_property_info(setting);
#else
    PropertyInfo pinfo;
    pinfo.name = p_name;
    pinfo.type = p_type;
    pinfo.hint = p_hint;
    pinfo.hint_string = p_hint_string;

    ProjectSettings::get_singleton()->set_custom_property_info(pinfo);
#endif

    ProjectSettings::get_singleton()->set_as_basic(p_name, p_basic);
    ProjectSettings::get_singleton()->set_initial_value(p_name, p_default_value);
}

void FmodEditorPlugin::_bind_methods() {}

#endif
