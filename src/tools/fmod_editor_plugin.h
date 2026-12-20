#ifdef TOOLS_ENABLED

#ifndef GODOTFMOD_FMOD_EDITOR_PLUGIN_H
#define GODOTFMOD_FMOD_EDITOR_PLUGIN_H

#include "fmod_editor_export_plugin.h"
#include "studio/fmod_bank.h"
#include "studio/fmod_event.h"
#include "studio/fmod_event_description.h"

#ifdef GDEXTENSION
#include <classes/editor_plugin.hpp>
#else
#include "core/object/object_id.h"
#include "core/templates/hash_map.h"
#include "core/templates/vector.h"
#include "core/variant/variant.h"
#include "editor/inspector/editor_inspector.h"
#include "editor/plugins/editor_plugin.h"
#include "scene/resources/texture.h"
#include "scene/resources/theme.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

#ifndef GDEXTENSION
    class Button;
    class CheckButton;
    class Control;
    class EditorDock;
    class ItemList;
    class LineEdit;
    class Tree;
    class VBoxContainer;
#endif

    class FmodEditorPlugin : public EditorPlugin {
        GDCLASS(FmodEditorPlugin, EditorPlugin)

    public:
#ifdef GDEXTENSION
        void _ready() override;
#else
    void _notification(int p_what);
#endif

#ifdef GDEXTENSION
        FmodEditorPlugin() = default;
#else
    FmodEditorPlugin();
#endif
        ~FmodEditorPlugin() = default;

#ifndef GDEXTENSION
        void open_event_selector(ObjectID p_target);
        void open_bank_selector(ObjectID p_target);
#endif

    private:
        bool godot_bus_settings_hidden = false;
        void initialize_editor();

        static void add_setting(
            const String& p_name,
            const Variant& p_default_value,
            Variant::Type p_type,
            PropertyHint p_hint = PROPERTY_HINT_NONE,
            const String& p_hint_string = "",
            bool p_basic = true
        );
        void update_godot_bus_settings_visibility();

#ifndef GDEXTENSION
        EditorDock* editor_dock = nullptr;
        Control* main_screen = nullptr;
        LineEdit* search_field = nullptr;
        Tree* bank_tree = nullptr;
        Button* play_button = nullptr;
        Button* stop_button = nullptr;
        Button* cancel_selection_button = nullptr;
        CheckButton* fade_out_toggle = nullptr;
        VBoxContainer* parameter_container = nullptr;
        Ref<Texture2D> module_icon;
        Ref<Theme> editor_theme;
        Ref<Texture2D> previous_node_icons[5];
        bool had_node_icons[5] = {};
        Ref<FmodEditorExportPlugin> module_export_plugin;
        Ref<EditorInspectorPlugin> module_inspector_plugin;
        Ref<FmodEvent> audition_event;
        Ref<FmodEventDescription> selected_description;
        Vector<Ref<FmodBank>> project_banks;
        HashMap<uint64_t, Variant> audition_parameter_values;
        ObjectID selection_target;
        bool selecting_bank = false;

        void create_main_screen();
        void load_project_banks();
        void refresh_tree();
        void on_search_changed(const String& p_search);
        void on_tree_item_selected();
        void update_audition_parameters();
        void on_parameter_value_changed(double p_value, uint64_t p_id);
        void on_parameter_label_selected(int p_index, uint64_t p_id, PackedStringArray p_labels);
        void play_selected_event();
        void stop_audition();
        void copy_selected_path();
        void copy_selected_guid();
        void select_tree_item();
        void cancel_selection();
        void populate_event_parameters(Object* p_target, const Ref<FmodEventDescription>& p_description);
        void restore_node_icons();
        void set_node_icons();
#endif

    protected:
        static void _bind_methods();
    };

#ifndef GDEXTENSION
    class FmodModuleBankPathEditor : public EditorProperty {
        GDCLASS(FmodModuleBankPathEditor, EditorProperty)

        FmodEditorPlugin* editor_plugin = nullptr;
        ItemList* bank_list = nullptr;
        LineEdit* manual_path = nullptr;
        int last_selected_index = -1;

        void add_manual_path();
        void add_manual_path_from_text(const String& p_text);
        void remove_selected_path();
        void move_selected_path(bool p_down);

    protected:
        static void _bind_methods();

    public:
        explicit FmodModuleBankPathEditor(FmodEditorPlugin* p_editor_plugin);
        void update_property() override;
        void add_bank_path(const String& p_path);
    };

    class FmodModuleInspectorPlugin : public EditorInspectorPlugin {
        GDCLASS(FmodModuleInspectorPlugin, EditorInspectorPlugin)

        FmodEditorPlugin* editor_plugin = nullptr;

    protected:
        static void _bind_methods();

    public:
        explicit FmodModuleInspectorPlugin(FmodEditorPlugin* p_editor_plugin);
        bool can_handle(Object* p_object) override;
        void parse_category(Object* p_object, const String& p_category) override;
        bool parse_property(
            Object* p_object,
            const Variant::Type p_type,
            const String& p_path,
            const PropertyHint p_hint,
            const String& p_hint_text,
            const BitField<PropertyUsageFlags> p_usage,
            const bool p_wide = false
        ) override;
    };
#endif

#ifdef GDEXTENSION
}
#endif

#endif // GODOTFMOD_FMOD_EDITOR_PLUGIN_H

#endif
