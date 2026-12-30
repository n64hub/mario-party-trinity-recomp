// The Game Options screen (#861): every option of the General, Graphics and Sound tabs on one screen in four columns,
// Gameplay & Party, Graphics & Display, Advanced Graphics & Engine, and Controls & Sound, with the village behind, and
// the options that skip things in a popup, Quick Options. The options themselves stay where they were, in
// RecompFrontend's three configs (general.json, graphics.json, sound.json), which MP3, the engine and src/settings.cpp
// add them to: this file says where each is on the screen, and what it does and is called comes from there. An option
// added there that is in none of the lists below comes last in the third column.
//
//   icons/game_options.svg  the pictures, drawn for this program: the title, the headings, the icons
//   icons/game_options.png  the same, rendered at twice the size: what the program has in it
//
// Everything is placed here, in dp (the window's height is 1080 of them, whatever its size). The rows share out their
// column's height, down to a least one, under which the column scrolls. A narrow window shows two columns or one, and
// goes along with the one that is used. The way between the options is this file's too (Page::goes).
#include "game_options.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

// stb_image, as src/village.cpp has it.
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb/stb_image.h"

#include "recompui/recompui.h"
#include "recompui/config.h"
#include "elements/ui_image.h"
#include "elements/ui_label.h"
#include "elements/ui_modal.h"
#include "librecomp/game.hpp"
#include "recompinput/input_state.h"
#include "recompinput/players.h"
#include "recompinput/profiles.h"
#include "recompinput/promptfont.h"
#include "recompinput/recompinput.h"

#include "village.h"

#include "game_options_bytes.h"

namespace {
    using namespace recompui;
    using recomp::config::Config;
    using recomp::config::ConfigOption;
    using recomp::config::ConfigOptionBool;
    using recomp::config::ConfigOptionEnum;
    using recomp::config::ConfigOptionNumber;
    using recomp::config::ConfigValueVariant;
    using recompinput::GameInput;
    namespace profiles = recompinput::profiles;
    namespace players = recompinput::players;
    using Clock = std::chrono::steady_clock;

    // ---- what is on the screen

    enum class Store { General, Graphics, Sound, Rumble, Deadzone };
    struct Item {
        Store store;
        std::string id;
        const char* name = nullptr; // where the screen's is another than the option's own
    };

    const std::vector<Item> gameplay{
        { Store::General, "board_movement" },
        { Store::General, "map_scrolling" },
        { Store::General, "character_detail" },
        { Store::Graphics, "board_costumes" },
        { Store::Graphics, "minigame_costumes" },
        { Store::Graphics, "room_pictures", "Mini-Game Room Pictures" },
    };
    const std::vector<Item> display{
        { Store::Graphics, config::graphics::options::res_option },
        { Store::Graphics, config::graphics::options::ds_option },
        { Store::Graphics, config::graphics::options::ar_option },
        { Store::Graphics, config::graphics::options::wm_option },
        { Store::Graphics, config::graphics::options::rr_option },
        { Store::Graphics, config::graphics::options::rr_manual_value, "Manual Framerate" },
        { Store::Graphics, config::graphics::options::msaa_option },
        { Store::Graphics, config::graphics::options::tl_option },
        { Store::Graphics, config::graphics::options::tf_option },
        { Store::Graphics, config::graphics::options::hr_option },
        { Store::Graphics, "bg_2d_mode" },
        { Store::Graphics, "console_grain" },
        { Store::General, "window_text" },
    };
    const std::vector<Item> advanced{
        { Store::Graphics, "input_lag" },
        { Store::Graphics, "background_colors" },
        { Store::Graphics, "see_through_models" },
        { Store::General, "rewind" },
        { Store::General, config::general::options::background_input_mode },
        { Store::General, "check_for_updates" },
        { Store::General, "fast_forward_speed" },
        { Store::General, "fast_forward_button" },
    };
    const std::vector<Item> sound{
        { Store::Sound, config::sound::options::main_volume },
        { Store::General, "fast_forward_volume" },
        { Store::Rumble, config::general::options::rumble_strength },
        { Store::General, config::general::options::gyro_sensitivity },
        { Store::General, config::general::options::mouse_sensitivity },
        { Store::Deadzone, config::general::options::joystick_deadzone },
    };
    const std::vector<Item> quick{
        { Store::General, "startup_logos" },
        { Store::General, "mode_rules" },
        { Store::General, "board_intro" },
        { Store::General, "quick_bank" },
        { Store::General, "quick_shop" },
        { Store::General, "quick_boo" },
        { Store::General, "quick_game_guy" },
        { Store::General, "quick_doors" },
    };

    Config& config_of(Store store) {
        return store == Store::Graphics ? config::get_graphics_config()
            : store == Store::Sound ? config::get_sound_config() : config::get_general_config();
    }

    const ConfigOption& option_of(const Item& item) { return config_of(item.store).get_option(item.id); }
    size_t index_of(const Item& item) { return config_of(item.store).get_config_schema().options_by_id.at(item.id); }

    ConfigValueVariant value_of(const Item& item) {
        const Config& config = config_of(item.store);
        return config.requires_confirmation ? config.get_temp_option_value(item.id) : config.get_option_value(item.id);
    }

    // What waits to be written: the graphics options are only tried on until they are applied, and the others work at
    // once and are written a moment after the last change.
    bool to_write = false;
    Clock::time_point changed_at;

    void set_value(const Item& item, const ConfigValueVariant& value) {
        if (item.store == Store::Rumble || item.store == Store::Deadzone) {
            const int percent = int(std::lround(std::get<double>(value)));
            for (int i = 0; i < 4; i++) {
                if (item.store == Store::Rumble) {
                    profiles::set_player_rumble_strength(i, percent);
                } else {
                    profiles::set_player_joystick_deadzone(i, percent);
                }
            }
        } else {
            config_of(item.store).set_option_value(item.id, value);
        }
        to_write = to_write || item.store != Store::Graphics;
        changed_at = Clock::now();
    }

    void write() {
        if (to_write) {
            to_write = false;
            config::get_general_config().save_config();
            config::get_sound_config().save_config();
            profiles::save_controls_config(recomp::get_config_path() / (config::controls::id + ".json"));
        }
    }

    void write_all() {
        write();
        if (config::get_graphics_config().is_dirty()) {
            config::get_graphics_config().save_config();
        }
    }

    // The options no list has, but for those that are for the program's makers or that a player can't help by changing.
    std::vector<Item> others() {
        const std::vector<std::string> kept{ config::general::options::debug_mode, config::graphics::options::developer_mode,
            config::graphics::options::api_option, config::graphics::options::hpfb_option };
        std::vector<Item> found;
        for (Store store : { Store::General, Store::Graphics, Store::Sound }) {
            for (const ConfigOption& option : config_of(store).get_config_schema().options) {
                const auto same = [&](const Item& item) { return item.id == option.id; };
                bool listed = option.hidden || std::count(kept.begin(), kept.end(), option.id) != 0;
                for (const std::vector<Item>* list : { &gameplay, &display, &advanced, &sound, &quick }) {
                    listed = listed || std::any_of(list->begin(), list->end(), same);
                }
                if (!listed) {
                    found.push_back({ store, option.id });
                }
            }
        }
        return found;
    }

    void set_defaults() {
        const std::vector<Item> unlisted = others();
        for (const std::vector<Item>* list : { &gameplay, &display, &advanced, &sound, &quick, &unlisted }) {
            for (const Item& item : *list) {
                if (!config_of(item.store).has_option(item.id) || item.store == Store::Rumble || item.store == Store::Deadzone) {
                    continue;
                }
                const auto& variant = option_of(item).variant;
                if (const auto* choice = std::get_if<ConfigOptionEnum>(&variant)) {
                    set_value(item, choice->default_value);
                } else if (const auto* on = std::get_if<ConfigOptionBool>(&variant)) {
                    set_value(item, on->default_value);
                } else if (const auto* number = std::get_if<ConfigOptionNumber>(&variant)) {
                    set_value(item, number->default_value);
                }
            }
        }
        for (int i = 0; i < 4; i++) {
            profiles::reset_player_strengths(i);
        }
        to_write = true;
        write_all();
    }

    // ---- how it looks

    // A name starting with '?' reaches RecompFrontend's queued images as it is.
    const std::string art_name = "?/trinity/game_options";
    constexpr float art_scale = 2.0f; // the picture's pixels to a dp

    struct Rect { float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f; };

    // Where the pictures are in icons/game_options.svg.
    constexpr Rect title_art{ 0, 0, 1152, 120 };
    constexpr std::array<Rect, 4> heading_art{ { { 0, 130, 420, 44 }, { 430, 130, 420, 44 }, { 0, 184, 420, 44 }, { 430, 184, 420, 44 } } };
    constexpr Rect quick_art{ 0, 238, 444, 56 };
    constexpr Rect bolt_art{ 860, 130, 44, 48 }, pad_art{ 910, 130, 88, 56 }, reset_art{ 1004, 130, 48, 48 }, tick_art{ 1058, 130, 48, 48 };

    constexpr Color white{ 255, 255, 255, 255 };
    constexpr Color cream{ 255, 240, 208, 255 };
    constexpr Color dark{ 58, 32, 0, 255 };

    struct Two { Color top, bottom, edge; };
    struct Look { Two panel, plate, chip; };
    constexpr std::array<Look, 4> looks{ {
        { { { 22, 44, 108, 240 }, { 12, 24, 68, 240 }, { 92, 150, 240, 255 } },
          { { 66, 160, 250, 255 }, { 22, 84, 204, 255 }, { 150, 206, 255, 255 } },
          { { 46, 98, 196, 255 }, { 28, 62, 146, 255 }, { 98, 156, 240, 255 } } },
        { { { 116, 22, 30, 240 }, { 70, 10, 18, 240 }, { 244, 112, 104, 255 } },
          { { 246, 88, 80, 255 }, { 196, 26, 38, 255 }, { 255, 178, 168, 255 } },
          { { 184, 44, 48, 255 }, { 138, 24, 32, 255 }, { 240, 116, 108, 255 } } },
        { { { 18, 88, 50, 240 }, { 8, 52, 30, 240 }, { 104, 214, 126, 255 } },
          { { 70, 196, 90, 255 }, { 18, 128, 50, 255 }, { 168, 242, 176, 255 } },
          { { 36, 136, 68, 255 }, { 20, 98, 46, 255 }, { 104, 206, 126, 255 } } },
        { { { 164, 102, 14, 240 }, { 104, 60, 4, 240 }, { 255, 212, 92, 255 } },
          { { 255, 206, 62, 255 }, { 226, 146, 12, 255 }, { 255, 238, 164, 255 } },
          { { 150, 92, 12, 255 }, { 110, 62, 4, 255 }, { 240, 190, 90, 255 } } },
    } };
    constexpr Two black_chip{ { 74, 78, 92, 255 }, { 44, 47, 58, 255 }, { 124, 130, 150, 255 } };
    constexpr Two chosen_chip{ { 255, 228, 92, 255 }, { 250, 176, 24, 255 }, { 255, 246, 190, 255 } };
    constexpr Two wood{ { 156, 98, 48, 255 }, { 104, 58, 24, 255 }, { 62, 32, 10, 255 } };
    constexpr Two navy{ { 22, 40, 92, 246 }, { 10, 20, 54, 246 }, { 150, 94, 44, 255 } };
    constexpr Two grey{ { 176, 184, 202, 255 }, { 104, 112, 136, 255 }, { 226, 232, 244, 255 } };
    constexpr Two yellow{ { 255, 222, 84, 255 }, { 240, 160, 16, 255 }, { 255, 244, 178, 255 } };

    void queue_art() {
        static bool queued = false;
        if (queued) {
            return;
        }
        queued = true;
        int width = 0, height = 0;
        stbi_uc* rgba = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(game_options_bytes),
            int(sizeof(game_options_bytes)), &width, &height, nullptr, 4);
        if (rgba == nullptr) {
            return;
        }
        const char* bytes = reinterpret_cast<const char*>(rgba);
        queue_image_from_bytes_rgba32(art_name, std::vector<char>(bytes, bytes + size_t(width) * size_t(height) * 4),
            uint32_t(width), uint32_t(height));
        stbi_image_free(rgba);
    }

    // A part of the picture.
    class Cut : public Image {
    public:
        Cut(ResourceId rid, Element* parent, Rect cut) : Image(rid, parent, art_name) {
            set_attribute("rect", std::to_string(cut.x * art_scale) + " " + std::to_string(cut.y * art_scale) + " " +
                std::to_string(cut.w * art_scale) + " " + std::to_string(cut.h * art_scale));
            set_flex_shrink(0.0f);
            set_pointer_events(PointerEvents::None);
        }

    protected:
        std::string_view get_type_name() override { return "OptionsCut"; }
    };

    void place(Element* e, Rect r) {
        e->set_position(Position::Absolute);
        e->set_left(r.x);
        e->set_top(r.y);
        e->set_width(r.w);
        e->set_height(r.h);
    }

    void show(Element* e, bool shown) {
        if (shown) {
            e->display_show();
        } else {
            e->display_hide();
        }
    }

    Element* box(Element* parent) {
        Element* e = get_current_context().create_element<Element>(parent, 0, "div", false);
        e->set_position(Position::Absolute);
        e->set_pointer_events(PointerEvents::None);
        return e;
    }

    // One after the other in its parent, its own children in a row.
    Element* row(Element* parent, float gap) {
        Element* e = get_current_context().create_element<Element>(parent, 0, "div", false);
        e->set_display(Display::Flex);
        e->set_flex_direction(FlexDirection::Row);
        e->set_align_items(AlignItems::Center);
        e->set_gap(gap);
        e->set_flex_shrink(0.0f);
        return e;
    }

    Label* words(Element* parent, const std::string& text, float size, const Color& color = white) {
        Label* label = get_current_context().create_element<Label>(parent, text, theme::Typography::LabelMD);
        label->set_font_size(size);
        label->set_line_height(size * 1.12f);
        label->set_letter_spacing(0.0f);
        label->set_font_weight(700);
        label->set_color(color);
        label->set_white_space(WhiteSpace::Nowrap);
        label->set_pointer_events(PointerEvents::None);
        return label;
    }

    // A gradient covers its own element's border, so the edge round one is an element on top of it.
    Element* edge_on(Element* parent, float width, float radius) {
        Element* e = box(parent);
        e->set_inset(0.0f);
        e->set_border_width(width);
        e->set_border_radius(radius);
        return e;
    }

    void paint(Element* e, Element* edge, const Two& colours) {
        e->set_decorator_vertical_gradient(colours.top, colours.bottom);
        edge->set_border_color(colours.edge);
    }

    Element* painted(Element* e, const Two& colours, float width, float radius) {
        e->set_border_radius(radius);
        Element* edge = edge_on(e, width, radius);
        paint(e, edge, colours);
        return edge;
    }

    // ---- the pad's and the keys' names, as the village's bar has them (src/village.cpp)

    int pad_profile() {
        return players::is_single_player_mode() ? profiles::get_sp_controller_profile_index()
            : profiles::get_input_profile_for_player(0, recompinput::InputDevice::Controller);
    }

    std::string pad_button(int profile, GameInput input, bool start = false) {
        std::string first;
        for (size_t i = 0; i < recompinput::num_bindings_per_input; i++) {
            const recompinput::InputField& field = recompinput::profiles::get_input_binding(profile, input, i);
            if (start && field == recompinput::InputField::controller_digital(SDL_CONTROLLER_BUTTON_START)) {
                return field.to_string();
            }
            if (first.empty() && !field.is_empty()) {
                first = field.to_string();
            }
        }
        return first;
    }

    // What to press, and then what it does.
    void prompt(Element* parent, bool pad, const std::vector<std::string>& buttons, const char* does, float size) {
        if (std::all_of(buttons.begin(), buttons.end(), [](const std::string& b) { return b.empty(); })) {
            return;
        }
        Element* pair = row(parent, 6.0f);
        for (const std::string& button : buttons) {
            if (button.empty()) {
                continue;
            }
            if (pad) {
                Label* glyph = words(pair, button, size * 1.35f, Color{ 255, 220, 96, 255 });
                glyph->set_font_family("promptfont");
                glyph->set_font_style(FontStyle::Normal);
                glyph->set_font_weight(400);
            } else {
                Element* cap = row(pair, 0.0f);
                cap->set_justify_content(JustifyContent::Center);
                cap->set_height(size * 1.6f);
                cap->set_min_width(size * 1.6f);
                cap->set_padding_left(7.0f);
                cap->set_padding_right(7.0f);
                cap->set_border_radius(6.0f);
                cap->set_border_width(1.5f);
                cap->set_border_color(Color{ 255, 220, 96, 255 });
                cap->set_background_color(Color{ 255, 255, 255, 28 });
                words(cap, button, size * 0.88f);
            }
        }
        words(pair, does, size);
    }

    // ---- the places that can be chosen

    class Spot : public Element {
    public:
        std::function<void(Spot*)> looked; // the focus or the mouse came or went

        Spot(ResourceId rid, Element* parent, uint32_t more = 0) : Element(rid, parent,
                Events(EventType::Click, EventType::Hover, EventType::Focus) | more) {
            set_position(Position::Relative);
            set_cursor(Cursor::Pointer);
            enable_focus();
        }

        // Left and Right on it; true where it takes them.
        virtual bool step(int) { return false; }
        // A or Enter on it, or a click.
        virtual void press(bool by_mouse) = 0;
        // What it shows, once that may have changed.
        virtual void refresh() {}
        virtual std::string about() { return {}; }
        // Its part of its column's height, and the least it is.
        virtual float share() { return 1.0f; }
        virtual void lay(float height, float /*scale*/) { set_height(height); }

        bool focused() const { return has_focus; }
        bool noticed() const { return has_focus || has_mouse; }
        bool under_mouse() const { return has_mouse; }
        bool gone = false; // not on the screen now, by another option's value

    protected:
        virtual void notice() = 0;

        void process_event(const Event& e) override {
            switch (e.type) {
                case EventType::Click: {
                    // A click made of a key press is at no place.
                    const EventClick& click = std::get<EventClick>(e.variant);
                    press(click.x != 0.0f || click.y != 0.0f);
                    break;
                }
                case EventType::Hover:
                    has_mouse = std::get<EventHover>(e.variant).active;
                    told();
                    break;
                case EventType::Focus:
                    has_focus = std::get<EventFocus>(e.variant).active;
                    told();
                    break;
                default:
                    break;
            }
        }
        std::string_view get_type_name() override { return "OptionsSpot"; }

        bool has_focus = false, has_mouse = false;

    private:
        void told() {
            notice();
            if (looked) {
                looked(this);
            }
        }
    };

    class Button : public Spot {
    public:
        std::function<void()> chosen;
        Element* edge = nullptr;
        Label* label = nullptr;

        Button(ResourceId rid, Element* parent, const Two& colours, const std::string& text, float size, const Color& ink)
                : Spot(rid, parent) {
            set_display(Display::Flex);
            set_flex_direction(FlexDirection::Row);
            set_align_items(AlignItems::Center);
            set_justify_content(JustifyContent::Center);
            set_gap(10.0f);
            edge = painted(this, colours, 3.0f, 14.0f);
            ring = edge_on(this, 3.0f, 18.0f);
            ring->set_inset(-5.0f);
            ring->set_border_color(white);
            ring->display_hide();
            if (!text.empty()) {
                label = words(this, text, size, ink);
            }
        }

        void press(bool) override {
            if (chosen) {
                chosen();
            }
        }

    protected:
        void notice() override {
            show(ring, noticed());
            ring->set_border_color(has_focus ? white : Color{ 255, 255, 255, 130 });
        }
        std::string_view get_type_name() override { return "OptionsButton"; }

    private:
        Element* ring = nullptr;
    };

    // One option: its name, and its values.
    class Line : public Spot {
    public:
        const Item item;
        std::function<void()> changed;

        Line(ResourceId rid, Element* parent, const Item& item, bool in_popup, uint32_t more = 0)
                : Spot(rid, parent, more), item(item), in_popup(in_popup) {
            set_width(100.0f, Unit::Percent);
            set_flex_shrink(0.0f);
            set_border_radius(8.0f);
            divider = box(this);
            divider->set_left(6.0f);
            divider->set_right(6.0f);
            divider->set_bottom(0.0f);
            divider->set_height(1.0f);
            divider->set_background_color(Color{ 255, 255, 255, 38 });
            light = box(this);
            light->set_inset(1.0f);
            light->set_border_radius(8.0f);
            if (in_popup) {
                light->set_decorator_horizontal_gradient(Color{ 255, 190, 40, 190 }, Color{ 255, 190, 40, 30 });
            } else {
                light->set_background_color(Color{ 255, 255, 255, 46 });
            }
            light->display_hide();
            ring = edge_on(this, 2.0f, 8.0f);
            ring->set_border_color(in_popup ? Color{ 255, 226, 120, 255 } : white);
            ring->display_hide();
        }

        std::string about() override {
            const ConfigOption& option = option_of(item);
            std::string text = game_options::reworded(option.description);
            if (option.type == recomp::config::ConfigOptionType::Enum) {
                const std::string more = config_of(item.store).get_enum_option_details(index_of(item));
                if (!more.empty()) {
                    text += (text.empty() ? "" : "<br/><br/>") + game_options::reworded(more);
                }
            }
            return text;
        }

    protected:
        std::string name() const { return item.name != nullptr ? item.name : option_of(item).name; }

        void hidden_or_not() {
            const bool now = config_of(item.store).is_config_option_hidden(index_of(item))
                && item.store != Store::Rumble && item.store != Store::Deadzone;
            if (now != gone) {
                gone = now;
                show(this, !gone);
            }
        }

        void set(const ConfigValueVariant& value) {
            set_value(item, value);
            refresh();
            if (changed) {
                changed();
            }
        }

        void notice() override {
            show(light, noticed());
            light->set_opacity(has_focus ? 1.0f : 0.5f);
            show(ring, has_focus);
        }
        std::string_view get_type_name() override { return "OptionsLine"; }

        const bool in_popup;

    private:
        Element *divider = nullptr, *light = nullptr, *ring = nullptr;
    };

    // One of several values, all in sight, the chosen one yellow.
    class Choice : public Line {
        class Value : public Element {
        public:
            Choice* const line;
            const int at;
            Element* edge = nullptr;
            Label* label = nullptr;

            Value(ResourceId rid, Element* parent, Choice* line, int at, const std::string& text)
                    : Element(rid, parent, Events(EventType::Click, EventType::Hover)), line(line), at(at) {
                set_position(Position::Relative);
                set_display(Display::Flex);
                set_align_items(AlignItems::Center);
                set_justify_content(JustifyContent::Center);
                set_flex_shrink(0.0f);
                set_cursor(Cursor::Pointer);
                edge = painted(this, line->plain, 1.5f, 8.0f);
                label = words(this, text, 15.0f);
            }

        protected:
            void process_event(const Event& e) override {
                if (e.type == EventType::Click) {
                    // The line gets the same click next, which is no press of the line's own then.
                    line->taken = true;
                    line->pick(at);
                } else if (e.type == EventType::Hover) {
                    edge->set_border_width(std::get<EventHover>(e.variant).active ? 2.5f : 1.5f);
                }
            }
            std::string_view get_type_name() override { return "OptionsValue"; }
        };

    public:
        Choice(ResourceId rid, Element* parent, const Item& item, const Two& plain, bool in_popup)
                : Line(rid, parent, item, in_popup), plain(plain) {
            set_display(Display::Flex);
            set_flex_direction(FlexDirection::Row);
            set_align_items(AlignItems::Center);
            set_padding_left(in_popup ? 20.0f : 8.0f);
            set_padding_right(in_popup ? 16.0f : 6.0f);
            set_gap(8.0f);
            label = words(this, name(), 18.0f);
            label->set_position(Position::Relative); // over the light behind the line
            label->set_white_space(WhiteSpace::Normal);
            label->set_flex(1.0f, 1.0f, 0.0f, Unit::Dp);
            holder = row(this, in_popup ? 10.0f : 5.0f);
            std::vector<std::string> names;
            const auto& variant = option_of(item).variant;
            if (const auto* choice = std::get_if<ConfigOptionEnum>(&variant)) {
                for (const auto& option : choice->options) {
                    names.push_back(option.name);
                    numbers.push_back(option.value);
                }
            } else {
                names = { "Off", "On" };
            }
            ContextId context = get_current_context();
            for (size_t i = 0; i < names.size(); i++) {
                values.push_back(context.create_element<Value>(holder, this, int(i), names[i]));
            }
            refresh();
        }

        bool step(int by) override {
            for (int to = shown.at + by; to >= 0 && to < int(values.size()); to += by) {
                if (can(to)) {
                    pick(to);
                    break;
                }
            }
            return true;
        }

        void press(bool by_mouse) override {
            if (taken) {
                taken = false;
            } else if (!by_mouse) {
                for (size_t i = 1; i <= values.size(); i++) {
                    const int to = (shown.at + int(i)) % int(values.size());
                    if (can(to)) {
                        pick(to);
                        break;
                    }
                }
            }
        }

        void refresh() override {
            hidden_or_not();
            State now;
            const ConfigValueVariant value = value_of(item);
            if (const bool* on = std::get_if<bool>(&value)) {
                now.at = *on ? 1 : 0;
            } else if (const uint32_t* number = std::get_if<uint32_t>(&value)) {
                now.at = int(std::find(numbers.begin(), numbers.end(), *number) - numbers.begin());
            }
            now.off = config_of(item.store).is_config_option_disabled(index_of(item));
            for (size_t i = 0; i < numbers.size(); i++) {
                now.no |= config_of(item.store).get_enum_option_disabled(index_of(item), uint32_t(i)) ? 1u << i : 0u;
            }
            if (drawn && now == shown) {
                return;
            }
            drawn = true;
            shown = now;
            label->set_opacity(now.off ? 0.45f : 1.0f);
            for (size_t i = 0; i < values.size(); i++) {
                const bool chosen = int(i) == now.at;
                paint(values[i], values[i]->edge, chosen ? chosen_chip : plain);
                values[i]->label->set_color(chosen ? dark : white);
                values[i]->set_opacity(can(int(i)) ? 1.0f : 0.4f);
                values[i]->set_cursor(can(int(i)) ? Cursor::Pointer : Cursor::None);
            }
        }

        void lay(float height, float scale) override {
            set_height(height);
            label->set_font_size((in_popup ? 23.0f : 18.5f) * scale);
            label->set_line_height((in_popup ? 26.0f : 20.0f) * scale);
            for (Value* value : values) {
                value->set_height(in_popup ? 40.0f : std::min(34.0f, height - 12.0f));
                value->set_padding_left((in_popup ? 16.0f : 9.0f) * scale);
                value->set_padding_right((in_popup ? 16.0f : 9.0f) * scale);
                value->set_min_width((in_popup ? 110.0f : 34.0f) * scale);
                value->label->set_font_size((in_popup ? 20.0f : 15.5f) * scale);
            }
        }

    protected:
        std::string_view get_type_name() override { return "OptionsChoice"; }

    private:
        bool can(int at) const { return !shown.off && (shown.no & (1u << at)) == 0; }

        void pick(int to) {
            if (!can(to) || to == shown.at) {
                return;
            }
            if (numbers.empty()) {
                set(to == 1);
            } else {
                set(numbers[size_t(to)]);
            }
        }

        struct State {
            int at = 0;
            bool off = false;
            uint32_t no = 0;
            bool operator==(const State&) const = default;
        };
        const Two plain;
        Label* label = nullptr;
        Element* holder = nullptr;
        std::vector<Value*> values;
        std::vector<uint32_t> numbers; // an option's values; none for one that is on or off
        State shown;
        bool drawn = false, taken = false;
    };

    // A number: a bar with a knob, under its name or, `flat`, beside it.
    class Slider : public Line {
        class Bar : public Element {
        public:
            Slider* const line;
            Bar(ResourceId rid, Element* parent, Slider* line)
                    : Element(rid, parent, Events(EventType::MouseButton, EventType::Drag)), line(line) {
                set_position(Position::Relative);
                set_drag(Drag::Drag);
                set_cursor(Cursor::Pointer);
            }

        protected:
            void process_event(const Event& e) override {
                if (e.type == EventType::Drag) {
                    line->by_mouse(std::get<EventDrag>(e.variant).x);
                } else if (e.type == EventType::MouseButton) {
                    const EventMouseButton& press = std::get<EventMouseButton>(e.variant);
                    if (press.button == MouseButton::Left && press.pressed) {
                        line->by_mouse(press.x);
                    }
                }
            }
            std::string_view get_type_name() override { return "OptionsBar"; }
        };

    public:
        Slider(ResourceId rid, Element* parent, const Item& item, bool flat)
                : Line(rid, parent, item, false), number(std::get<ConfigOptionNumber>(option_of(item).variant)), flat(flat) {
            set_display(Display::Flex);
            set_flex_direction(flat ? FlexDirection::Row : FlexDirection::Column);
            set_justify_content(JustifyContent::Center);
            set_align_items(flat ? AlignItems::Center : AlignItems::Stretch);
            set_padding_left(8.0f);
            set_padding_right(8.0f);
            set_gap(flat ? 8.0f : 4.0f);
            Element* top = flat ? this : row(this, 8.0f);
            label = words(top, name(), 18.0f);
            label->set_flex(1.0f, 1.0f, 0.0f, Unit::Dp);
            if (!flat) {
                amount = words(top, "", 18.0f);
            }
            bar = get_current_context().create_element<Bar>(this, this);
            bar->set_height(26.0f);
            bar->set_flex_shrink(0.0f);
            track = box(bar);
            track->set_left(0.0f);
            track->set_right(0.0f);
            track->set_top(7.0f);
            track->set_height(12.0f);
            track->set_border_radius(6.0f);
            track->set_border_width(1.5f);
            track->set_border_color(Color{ 255, 236, 180, 150 });
            track->set_background_color(Color{ 34, 18, 0, 220 });
            fill = box(track);
            fill->set_left(0.0f);
            fill->set_top(0.0f);
            fill->set_bottom(0.0f);
            fill->set_border_radius(5.0f);
            fill->set_decorator_horizontal_gradient(Color{ 255, 236, 130, 255 }, Color{ 255, 196, 40, 255 });
            knob = box(bar);
            knob->set_width(24.0f);
            knob->set_height(24.0f);
            knob->set_top(1.0f);
            painted(knob, { { 255, 255, 255, 255 }, { 214, 218, 230, 255 }, { 70, 40, 4, 255 } }, 2.5f, 12.0f);
            if (flat) {
                bar->set_width(130.0f);
                amount = words(this, "", 18.0f);
                amount->set_width(34.0f);
                amount->set_text_align(TextAlign::Right);
            }
            refresh();
        }

        bool step(int by) override {
            // One percent is no step to go by; and a number that is no percent goes faster the longer it is held.
            const Clock::time_point now = Clock::now();
            held = now - last_step < std::chrono::milliseconds(120) ? held + 1 : 0;
            last_step = now;
            const double steps = number.percent ? 5.0 : held > 8 ? 5.0 * number.step : number.step;
            // From between two steps, to the next one.
            const double to = by > 0 ? (std::floor(value / steps + 1e-6) + 1.0) * steps : (std::ceil(value / steps - 1e-6) - 1.0) * steps;
            change(to);
            return true;
        }

        void press(bool) override {}
        float share() override { return flat ? 1.0f : 1.45f; }

        void refresh() override {
            hidden_or_not();
            const double now = item.store == Store::Rumble ? profiles::get_player_rumble_strength(0)
                : item.store == Store::Deadzone ? profiles::get_player_joystick_deadzone(0) : std::get<double>(value_of(item));
            if (drawn && now == value) {
                return;
            }
            drawn = true;
            value = now;
            const float along = std::clamp(float((value - number.min) / (number.max - number.min)), 0.0f, 1.0f);
            fill->set_width(along * 100.0f, Unit::Percent);
            knob->set_left(along * 100.0f, Unit::Percent);
            knob->set_margin_left(-24.0f * along);
            amount->set_text(std::to_string(int(std::lround(value))) + (number.percent ? "%" : ""));
        }

        void lay(float height, float scale) override {
            set_height(height);
            for (Label* text : { label, amount }) {
                text->set_font_size(18.5f * scale);
                text->set_line_height(21.0f * scale);
            }
            if (flat) {
                bar->set_width(130.0f * scale);
            }
        }

        void by_mouse(float x) {
            const float dp = get_dp_to_pixel_ratio(), knob_width = 24.0f;
            const float along = ((x - bar->get_absolute_left()) / dp - knob_width / 2.0f)
                / std::max(bar->get_client_width() / dp - knob_width, 1.0f);
            change(std::round((number.min + double(along) * (number.max - number.min)) / number.step) * number.step);
        }

    protected:
        std::string_view get_type_name() override { return "OptionsSlider"; }

    private:
        void change(double to) {
            to = std::clamp(to, number.min, item.store == Store::Deadzone ? 99.0 : number.max);
            if (to != value) {
                set(to);
            }
        }

        const ConfigOptionNumber number;
        const bool flat;
        Label *label = nullptr, *amount = nullptr;
        Bar* bar = nullptr;
        Element *track = nullptr, *fill = nullptr, *knob = nullptr;
        double value = 0.0;
        bool drawn = false;
        int held = 0;
        Clock::time_point last_step{};
    };

    // Map Inputs, in the last column under its sliders, with a line of words under it.
    class MapInputs : public Spot {
    public:
        std::function<void()> chosen;

        MapInputs(ResourceId rid, Element* parent) : Spot(rid, parent) {
            set_width(100.0f, Unit::Percent);
            set_flex_shrink(0.0f);
            set_display(Display::Flex);
            set_flex_direction(FlexDirection::Column);
            set_align_items(AlignItems::Center);
            set_justify_content(JustifyContent::Center);
            set_gap(8.0f);
            face = row(this, 12.0f);
            face->set_position(Position::Relative);
            face->set_justify_content(JustifyContent::Center);
            face->set_pointer_events(PointerEvents::None);
            face->set_width(88.0f, Unit::Percent);
            edge = painted(face, yellow, 3.0f, 16.0f);
            Cut* pad = get_current_context().create_element<Cut>(face, pad_art);
            pad->set_width(70.0f);
            pad->set_height(44.5f);
            label = words(face, "Map Inputs >", 27.0f, dark);
            caption = words(this, "Map buttons, analog stick, D-pad & hotkeys", 15.0f, cream);
            ring = edge_on(face, 3.0f, 20.0f);
            ring->set_inset(-5.0f);
            ring->set_border_color(white);
            ring->display_hide();
        }

        void press(bool) override { chosen(); }
        float share() override { return 2.5f; }
        void lay(float height, float scale) override {
            set_height(height);
            face->set_height(std::clamp(height - 50.0f, 54.0f, 84.0f));
            label->set_font_size(27.0f * scale);
            caption->set_font_size(15.0f * scale);
        }

    protected:
        void notice() override {
            show(ring, noticed());
            ring->set_border_color(has_focus ? white : Color{ 255, 255, 255, 130 });
        }
        std::string_view get_type_name() override { return "OptionsMapInputs"; }

    private:
        Element *face = nullptr, *edge = nullptr, *ring = nullptr;
        Label *label = nullptr, *caption = nullptr;
    };

    // Behind the popup: what is there gets no mouse, and a click closes the popup.
    class Shade : public Element {
    public:
        std::function<void()> chosen;
        Shade(ResourceId rid, Element* parent) : Element(rid, parent, Events(EventType::Click, EventType::Hover)) {
            set_position(Position::Absolute);
        }

    protected:
        void process_event(const Event& e) override {
            if (e.type == EventType::Click && chosen) {
                chosen();
            }
        }
        std::string_view get_type_name() override { return "OptionsShade"; }
    };

    // ---- the screen

    constexpr float strip_height = 76.0f;  // the menu's tabs, on every one of its screens
    constexpr float panels_top = 254.0f, panels_bottom = 962.0f;
    constexpr float plate_height = 50.0f;
    constexpr float footer_top = 984.0f, footer_height = 62.0f;
    constexpr float least_row = 46.0f, most_row = 72.0f;
    constexpr float popup_row = 57.0f;

    struct Column {
        Element* panel = nullptr;
        Element* scroll = nullptr;
        Cut* heading = nullptr;
        std::vector<Spot*> spots;
        size_t at = 0;    // the one used last
        int drawn = -1;   // how many of them had a place when it was laid out
    };

    // The descriptions' own coloured words are a dark blue, made for a lighter ground than the note's.
    std::string on_dark(std::string text) {
        static constexpr std::string_view was = "<recomp-color primary>", is = "<recomp-color style=\"color: #ffe27a;\">";
        for (size_t at = text.find(was); at != std::string::npos; at = text.find(was, at + is.size())) {
            text.replace(at, was.size(), is);
        }
        return text;
    }

    class Page;
    Page* page = nullptr;
    // The menu opens on this screen: the first option gets the focus, as soon as it can. Not when a tab is gone to, where
    // the focus stays on the tabs, for the next one.
    bool take_focus = true;
    unsigned open_frames = 0; // since then: the menu puts the focus on its tab first

    class Page : public Element {
    public:
        Page(ResourceId rid, Element* parent) : Element(rid, parent,
                Events(EventType::Update, EventType::Navigate)) {
            page = this;
            queue_art();
            set_position(Position::Absolute);
            set_inset(0.0f);

            TabbedModal* menu = config::get_config_modal();
            Element* behind = menu->set_full_window(true, false);
            village::behind(behind, 0);
            // Under the menu's tabs, whose words stand on the sky, as on Controller Settings.
            Element* strip = box(behind);
            strip->set_left(0.0f);
            strip->set_top(0.0f);
            strip->set_width(100.0f, Unit::Percent);
            strip->set_height(strip_height);
            strip->set_background_color(Color{ 8, 16, 44, 214 });

            // Their words are in this screen's own bar.
            menu->set_menu_action_callback(MenuAction::Back, [] { if (page) page->back(); });
            menu->set_menu_action_callback(MenuAction::Toggle, [] { if (page) page->back(); });
            menu->set_menu_action_callback(MenuAction::Apply, [] { if (page) page->apply(); });
            menu->set_menu_action_callback(MenuAction::TabLeft, [] { if (page) page->side(-1, true); });
            menu->set_menu_action_callback(MenuAction::TabRight, [] { if (page) page->side(1, true); });

            make();
            layout();
            queue_update();
        }

        ~Page() override {
            if (page == this) {
                page = nullptr;
            }
        }

        void leave() {
            popup_open = false;
            popup_along = 0.0f;
            draw_popup();
            look_at(nullptr);
        }

    protected:
        void process_event(const Event& e) override {
            if (e.type == EventType::Update) {
                tick();
                queue_update();
            }
        }
        std::string_view get_type_name() override { return "OptionsPage"; }

    private:
        // ---- what it is made of

        template <typename T, typename... Args>
        T* spot(Element* parent, std::vector<Spot*>& list, Args&&... args) {
            T* s = get_current_context().create_element<T>(parent, std::forward<Args>(args)...);
            s->looked = [this](Spot* which) {
                if (which->noticed()) {
                    look_at(which);
                } else if (which == looked_at) {
                    look_at(nullptr);
                }
            };
            list.push_back(s);
            return s;
        }

        void add(Element* parent, std::vector<Spot*>& list, const Item& item, const Two& chip, bool in_popup) {
            if (!config_of(item.store).has_option(item.id)) {
                return;
            }
            Line* line;
            if (option_of(item).type == recomp::config::ConfigOptionType::Number) {
                line = spot<Slider>(parent, list, item, item.store == Store::Graphics);
            } else {
                line = spot<Choice>(parent, list, item, chip, in_popup);
            }
            // One option's value can grey out or bring another.
            line->changed = [this] {
                unasked = nullptr;
                refresh();
            };
        }

        void sign(Element*& e, const Two& colours, float radius, float gap) {
            e = row(this, gap);
            e->set_position(Position::Absolute);
            e->set_justify_content(JustifyContent::Center);
            e->set_pointer_events(PointerEvents::None);
            painted(e, colours, 3.0f, radius);
        }

        void make() {
            ContextId context = get_current_context();
            title = context.create_element<Cut>(this, title_art);
            sign(subtitle, wood, 10.0f, 0.0f);
            subtitle_words = words(subtitle, "Configure all game, graphics, controls, and sound settings \u2022 Saved automatically", 19.0f, cream);
            sign(switch_sign, wood, 9.0f, 12.0f);
            for (int i = 0; i < 2; i++) {
                sides[i] = context.create_element<Button>(this, grey, "", 24.0f, dark);
                sides[i]->chosen = [this, i] { side(i == 0 ? -1 : 1, false); };
            }

            const std::array<const std::vector<Item>*, 4> lists{ &gameplay, &display, &advanced, &sound };
            for (size_t i = 0; i < columns.size(); i++) {
                Column& c = columns[i];
                c.panel = context.create_element<Element>(this, 0, "div", false);
                painted(c.panel, looks[i].panel, 3.0f, 16.0f);
                Element* plate = box(c.panel);
                place(plate, { 0, 0, 0, plate_height });
                plate->set_width(100.0f, Unit::Percent);
                painted(plate, looks[i].plate, 3.0f, 14.0f);
                for (int rivet = 0; rivet < 4; rivet++) {
                    Element* dot = box(plate);
                    dot->set_width(7.0f);
                    dot->set_height(7.0f);
                    dot->set_border_radius(3.5f);
                    dot->set_background_color(Color{ 255, 255, 255, 170 });
                    rivet % 2 == 0 ? dot->set_left(9.0f) : dot->set_right(9.0f);
                    rivet < 2 ? dot->set_top(9.0f) : dot->set_bottom(9.0f);
                }
                c.heading = context.create_element<Cut>(plate, heading_art[i]);
                // Its scroll bar is styled by this name (runtime-patches/controls.patch).
                c.scroll = context.create_element<Element>(c.panel, 0, "scrollpanel", false);
                c.scroll->set_display(Display::Block);
                c.scroll->set_overflow_x(Overflow::Hidden);
                c.scroll->set_overflow_y(Overflow::Auto);
                for (const Item& item : *lists[i]) {
                    add(c.scroll, c.spots, item, looks[i].chip, false);
                }
            }
            for (const Item& item : others()) {
                add(columns[2].scroll, columns[2].spots, item, looks[2].chip, false);
            }
            spot<MapInputs>(columns[3].scroll, columns[3].spots)->chosen = [] {
                config::set_tab(config::controls::id);
                config::get_config_modal()->get_active_tab()->focus();
            };

            const auto picture = [&](Button* button, Rect art, float height) {
                Cut* cut = context.create_element<Cut>(button, art);
                cut->set_height(height);
                cut->set_width(height * art.w / art.h);
                footer_art.push_back(cut);
            };
            reset = spot<Button>(this, footer, looks[0].plate, "", 21.0f, white);
            picture(reset, reset_art, 28.0f);
            reset->label = words(reset, "Reset to Default", 21.0f);
            reset->chosen = [this] { ask_reset(); };
            quick_button = spot<Button>(this, footer, yellow, "", 21.0f, dark);
            picture(quick_button, bolt_art, 32.0f);
            quick_button->label = words(quick_button, "Quick Options", 21.0f, dark);
            quick_button->chosen = [this] { open_popup(); };
            sign(bar, navy, 14.0f, 18.0f);
            apply_button = spot<Button>(this, footer, looks[2].plate, "", 21.0f, white);
            picture(apply_button, tick_art, 28.0f);
            apply_button->label = words(apply_button, "Apply Changes", 21.0f);
            apply_button->chosen = [this] { apply(); };

            shade = context.create_element<Shade>(this);
            shade->set_background_color(Color{ 0, 0, 0, 150 });
            shade->chosen = [this] { close_popup(); };
            popup = context.create_element<Element>(this, 0, "div", false);
            popup->set_border_radius(20.0f);
            popup->set_background_color(Color{ 8, 9, 14, 226 });
            Element* popup_edge = edge_on(popup, 3.0f, 20.0f);
            popup_edge->set_border_color(Color{ 236, 184, 70, 255 });
            popup_plate = box(popup);
            painted(popup_plate, wood, 3.0f, 14.0f);
            popup_heading = context.create_element<Cut>(popup_plate, quick_art);
            cross = context.create_element<Button>(popup, looks[1].plate, "X", 24.0f, white);
            cross->chosen = [this] { close_popup(); };
            popup_rows = context.create_element<Element>(popup, 0, "div", false);
            for (const Item& item : quick) {
                add(popup_rows, popup_spots, item, black_chip, true);
            }
            popup_foot = row(popup, 30.0f);
            popup_foot->set_position(Position::Absolute);
            popup_foot->set_justify_content(JustifyContent::Center);

            note = box(this);
            note->set_padding(14.0f);
            note->set_border_radius(12.0f);
            note->set_border_width(2.0f);
            note->set_border_color(Color{ 255, 226, 120, 255 });
            note->set_background_color(Color{ 10, 14, 32, 244 });
            note_words = words(note, "", 18.0f);
            note_words->set_white_space(WhiteSpace::Normal);
            note_words->set_font_weight(400);
            note_words->set_line_height(23.0f);
            note->display_hide();

            draw_prompts();
            draw_popup();
        }

        void layout() {
            const float dp = get_dp_to_pixel_ratio();
            width = get_client_width() / dp;
            top = get_absolute_top() / dp;
            if (width < 1.0f) {
                width = 1920.0f; // before its first frame
                top = strip_height;
            }
            const float mid = width / 2.0f;
            const float wide = std::min(width - 40.0f, 830.0f);
            const float side_space = 118.0f;
            // The title, between the tabs and the two signs, and the sides' buttons beside them.
            place(title, { mid - wide / 2.0f, 80.0f - top + (86.5f - wide * 120.0f / 1152.0f) / 2.0f, wide, wide * 120.0f / 1152.0f });
            const float sign_width = std::min(width - 2.0f * side_space, 860.0f), sign_scale = std::min(sign_width / 860.0f, 1.0f);
            place(subtitle, { mid - sign_width / 2.0f, 168.0f - top, sign_width, 37.0f });
            subtitle_words->set_font_size(19.0f * sign_scale);
            place(switch_sign, { mid - 140.0f, 210.0f - top, 280.0f, 32.0f });

            const int fit = width >= 1240.0f ? 4 : width >= 640.0f ? 2 : 1;
            const float gap = width >= 1700.0f ? 26.0f : 14.0f, margin = width >= 1700.0f ? 46.0f : 20.0f;
            const float each = std::min((width - 2.0f * margin - gap * float(fit - 1)) / float(fit), 540.0f);
            const float left = mid - (each * float(fit) + gap * float(fit - 1)) / 2.0f;
            place(sides[0], { left, 182.0f - top, 96.0f, 56.0f });
            place(sides[1], { mid + (mid - left) - 96.0f, 182.0f - top, 96.0f, 56.0f });
            first_shown = std::clamp(first_shown, std::max(column - fit + 1, 0), std::min(column, 4 - fit));
            const float scale = std::clamp(each / 437.0f, 0.78f, 1.1f);
            for (int i = 0; i < 4; i++) {
                Column& c = columns[size_t(i)];
                const bool shown = i >= first_shown && i < first_shown + fit;
                show(c.panel, shown);
                if (!shown) {
                    continue;
                }
                place(c.panel, { left + (each + gap) * float(i - first_shown), panels_top - top, each, panels_bottom - panels_top });
                const float head = std::min((each - 34.0f) / 420.0f, 1.0f);
                place(c.heading, { (each - 420.0f * head) / 2.0f, (plate_height - 44.0f * head) / 2.0f, 420.0f * head, 44.0f * head });
                const float room = panels_bottom - panels_top - plate_height - 16.0f;
                place(c.scroll, { 10.0f, plate_height + 6.0f, each - 20.0f, room });
                float shares = 0.0f;
                c.drawn = 0;
                for (Spot* s : c.spots) {
                    shares += s->gone ? 0.0f : s->share();
                    c.drawn += s->gone ? 0 : 1;
                }
                const float unit = std::clamp(std::floor((room - 2.0f) / std::max(shares, 1.0f) * 10.0f) / 10.0f, least_row, most_row);
                for (Spot* s : c.spots) {
                    s->lay(unit * s->share(), scale);
                }
            }

            // The buttons at the sides, and what the bar between them has room for.
            const float right = width - left, button = std::min(236.0f, (right - left) * 0.3f);
            place(reset, { left, footer_top - top, button, footer_height });
            place(quick_button, { left + button + 16.0f, footer_top - top, button, footer_height });
            place(apply_button, { right - button, footer_top - top, button, footer_height });
            const float bar_left = left + 2.0f * button + 34.0f, bar_right = right - button - 18.0f;
            show(bar, bar_right - bar_left > 420.0f);
            place(bar, { bar_left, footer_top - top, std::max(bar_right - bar_left, 1.0f), footer_height });
            for (Button* b : { reset, quick_button, apply_button }) {
                b->label->set_font_size(button < 200.0f ? 16.0f : 21.0f);
            }
            for (Cut* cut : footer_art) {
                show(cut, button >= 180.0f);
            }
            // What stood beside an option stands somewhere else now.
            if (note != nullptr && noted) {
                noted = false;
                looked_since = Clock::now();
                note->display_hide();
            }
            const float bar_scale = std::clamp((bar_right - bar_left) / 1080.0f, 0.5f, 1.0f);
            if (bar_scale != prompt_scale) {
                prompt_scale = bar_scale;
                draw_prompts();
            }

            place(shade, { -20.0f, -top - 20.0f, width + 40.0f, 1120.0f });
            const float pw = std::min(width - 40.0f, 900.0f);
            float ph = 86.0f + 58.0f;
            for (Spot* s : popup_spots) {
                s->lay(popup_row, std::min(pw / 900.0f, 1.0f));
                ph += popup_row;
            }
            popup_at = { mid - pw / 2.0f, 540.0f - ph / 2.0f - top, pw, ph };
            place(popup, popup_at);
            place(popup_plate, { pw / 2.0f - 230.0f, 14.0f, 460.0f, 62.0f });
            place(popup_heading, { 8.0f, 3.0f, 444.0f, 56.0f });
            place(cross, { pw - 66.0f, 18.0f, 48.0f, 48.0f });
            place(popup_rows, { 20.0f, 86.0f, pw - 40.0f, ph - 144.0f });
            place(popup_foot, { 0.0f, ph - 52.0f, pw, 44.0f });
        }

        void draw_prompts() {
            const bool pad = device >= 0;
            switch_sign->clear_children();
            painted(switch_sign, wood, 3.0f, 9.0f);
            bar->clear_children();
            painted(bar, navy, 3.0f, 14.0f);
            popup_foot->clear_children();
            for (Label*& name : side_names) {
                if (name != nullptr) {
                    name->get_parent()->remove_child(name);
                    name = nullptr;
                }
            }
            const std::string l = pad ? pad_button(device, GameInput::TAB_LEFT_MENU) : "Q";
            const std::string r = pad ? pad_button(device, GameInput::TAB_RIGHT_MENU) : "E";
            const std::string b = pad ? pad_button(device, GameInput::BACK_MENU) : "Esc";
            const std::string a = pad ? pad_button(device, GameInput::ACCEPT_MENU) : "Enter";
            const std::string start = pad ? pad_button(device, GameInput::APPLY_MENU, true) : "F";
            const std::vector<std::string> up_down = pad ? std::vector<std::string>{ PF_DPAD_UP_DOWN } : std::vector<std::string>{ "\u2191", "\u2193" };
            const std::vector<std::string> left_right = pad ? std::vector<std::string>{ PF_DPAD_LEFT_RIGHT } : std::vector<std::string>{ "\u2190", "\u2192" };

            words(switch_sign, "\u25C0", 14.0f, cream);
            prompt(switch_sign, pad, { l, r }, "Switch Column", 16.0f);
            words(switch_sign, "\u25B6", 14.0f, cream);
            for (int i = 0; i < 2; i++) {
                side_names[size_t(i)] = words(sides[size_t(i)], i == 0 ? "\u25C0 L" : "R \u25B6", 25.0f, dark);
            }
            const float size = 17.5f * prompt_scale;
            bar->set_gap(20.0f * prompt_scale);
            prompt(bar, pad, { l, r }, "Switch Column", size);
            prompt(bar, pad, up_down, "Navigate", size);
            prompt(bar, pad, left_right, "Change Value", size);
            prompt(bar, pad, { b }, "Back", size);
            prompt(bar, pad, { start }, "Apply", size);
            prompt(popup_foot, pad, { b }, "Close", 19.0f);
            prompt(popup_foot, pad, { a }, "Change", 19.0f);
        }

        // ---- what it does

        void refresh() {
            for (Column& c : columns) {
                for (Spot* s : c.spots) {
                    s->refresh();
                }
            }
            for (Spot* s : popup_spots) {
                s->refresh();
            }
            bool moved = false;
            for (const Column& c : columns) {
                moved = moved || (c.drawn >= 0 && c.drawn != int(std::count_if(c.spots.begin(), c.spots.end(), [](Spot* s) { return !s->gone; })));
            }
            if (moved) {
                layout();
            }
            const bool now = config::get_graphics_config().is_dirty() || Clock::now() < applied_until;
            if (now != apply_lit) {
                apply_lit = now;
                apply_button->set_opacity(now ? 1.0f : 0.62f);
            }
        }

        void apply() {
            if (popup_open) {
                return;
            }
            write_all();
            applied_until = Clock::now() + std::chrono::milliseconds(1400);
            apply_button->label->set_text("Applied!");
            refresh();
        }

        void ask_reset() {
            open_choice_prompt(
                "Reset to Default?",
                "Every option on this screen and in Quick Options goes back to its default. The buttons in Map Inputs stay as they are.",
                "Reset",
                "Cancel",
                [] {
                    set_defaults();
                    if (page != nullptr) {
                        page->reset_done = true;
                    }
                },
                [] {},
                ButtonStyle::Danger,
                ButtonStyle::Tertiary,
                true);
        }

        void back() {
            if (popup_open) {
                close_popup();
            } else {
                config::close();
            }
        }

        // The next column that way, on the option used last there. On the menu's tabs these go to the next tab.
        void side(int by, bool by_button) {
            if (popup_open) {
                return;
            }
            TabbedModal* menu = config::get_config_modal();
            if (by_button && menu->get_active_tab()->is_pseudo_class_set("focus")) {
                menu->navigate_tab_direction(by);
                return;
            }
            column = (column + by + 4) % 4;
            layout();
            focus_column();
        }

        void focus_column() {
            Column& c = columns[size_t(column)];
            if (c.at >= c.spots.size() || c.spots[c.at]->gone) {
                c.at = 0;
            }
            focus_on(c.spots[c.at]);
        }

        void focus_on(Spot* s) {
            s->focus();
            s->scroll_into_view(false);
        }

        void open_popup() {
            popup_open = true;
            popup_moved = Clock::now();
            look_at(nullptr);
            draw_popup();
            popup_focus = true;
        }

        void close_popup() {
            if (popup_open) {
                popup_open = false;
                popup_moved = Clock::now();
                quick_button->focus();
            }
        }

        // From its button to its place, or back.
        void draw_popup() {
            const bool there = popup_open || popup_along > 0.0f;
            show(shade, there);
            show(popup, there);
            if (!there) {
                return;
            }
            const float t = 1.0f - (1.0f - popup_along) * (1.0f - popup_along);
            shade->set_opacity(t);
            popup->set_opacity(t);
            popup->set_scale_2D(0.25f + 0.75f * t, 0.25f + 0.75f * t);
        }

        void look_at(Spot* s) {
            if (s == looked_at) {
                return;
            }
            looked_at = s;
            if (s != nullptr && s != unasked) {
                unasked = nullptr;
            }
            looked_since = Clock::now();
            noted = false;
            if (note != nullptr) {
                note->display_hide();
            }
        }

        // What an option does, beside it once it has been looked at for a moment, over the column next to it.
        void draw_note() {
            if (looked_at == nullptr || !looked_at->noticed() || (looked_at == unasked && !looked_at->under_mouse())) {
                return;
            }
            const float dp = get_dp_to_pixel_ratio();
            if (!noted) {
                if (Clock::now() - looked_since < std::chrono::milliseconds(900)) {
                    return;
                }
                noted = true;
                const std::string text = looked_at->about();
                if (text.empty()) {
                    return;
                }
                note_words->set_text_unsafe(on_dark(text));
                note->set_opacity(0.0f);
                note->set_top(0.0f);
                note->display_show();
                const float from = (looked_at->get_absolute_left() - get_absolute_left()) / dp;
                const float to = from + looked_at->get_client_width() / dp;
                const float after = width - to - 24.0f, before = from - 24.0f;
                note_beside = std::max(after, before) >= 260.0f;
                const float w = std::min((note_beside ? std::max(after, before) : to - from) - 20.0f, 430.0f);
                note->set_width(w);
                note->set_left(!note_beside ? from + 10.0f : after >= before || after >= 450.0f ? to + 22.0f : from - 22.0f - w);
                note_placed = false;
            } else if (!note_placed) {
                // Its height is known a frame after it has its words.
                note_placed = true;
                const float h = note->get_client_height() / dp;
                const float least = 100.0f - top, most = std::max(panels_bottom - top - h, least);
                float at = (looked_at->get_absolute_top() - get_absolute_top()) / dp;
                if (!note_beside) {
                    // No room at its sides, in a narrow window: under it, or over it.
                    const float under = at + looked_at->get_client_height() / dp + 10.0f;
                    at = under <= most ? under : at - 10.0f - h;
                }
                note->set_top(std::clamp(at, least, most));
                note->set_opacity(1.0f);
            }
        }

        void tick() {
            const float dp = get_dp_to_pixel_ratio();
            if (std::abs(get_client_width() / dp - width) > 0.5f || std::abs(get_absolute_top() / dp - top) > 0.5f) {
                layout();
            }
            frames++;
            const Clock::time_point now = Clock::now();
            if (take_focus && config::get_config_modal()->is_open_now() && ++open_frames > 3) {
                take_focus = false;
                column = 0;
                columns[0].at = 0;
                layout();
                unasked = columns[0].spots[0];
                focus_column();
            }
            if (reset_done) {
                reset_done = false;
                refresh();
                reset->focus();
            }
            if (const int now_device = get_cont_active() ? pad_profile() : -1; now_device != device) {
                device = now_device;
                draw_prompts();
            }
            if (to_write && now - changed_at > std::chrono::seconds(1)) {
                write();
            }
            // The options change from outside too: F11's full screen, and what the renderer finds the GPU can do.
            if (frames % 10 == 0) {
                refresh();
            }
            if (applied_until != Clock::time_point{} && now > applied_until) {
                applied_until = {};
                apply_button->label->set_text("Apply Changes");
                refresh();
            }
            if (const float to = popup_open ? 1.0f : 0.0f; popup_along != to) {
                const float by = std::min(std::chrono::duration<float>(now - popup_moved).count(), 0.05f) / 0.16f;
                popup_moved = now;
                popup_along = popup_open ? std::min(popup_along + by, 1.0f) : std::max(popup_along - by, 0.0f);
                draw_popup();
            }
            if (popup_open && popup_focus) {
                popup_focus = false;
                focus_on(popup_spots[popup_line]);
            }
            draw_note();
        }

        // ---- the way through it

        bool handle_navigation_event(Rml::Event& event) override {
            int dx = 0, dy = 0;
            switch (event.GetParameter<int>("key_identifier", Rml::Input::KI_UNKNOWN)) {
                case Rml::Input::KI_LEFT: dx = -1; break;
                case Rml::Input::KI_RIGHT: dx = 1; break;
                case Rml::Input::KI_UP: dy = -1; break;
                case Rml::Input::KI_DOWN: dy = 1; break;
                // A keyboard's L and R.
                case Rml::Input::KI_Q:
                case Rml::Input::KI_PRIOR:
                    event.StopPropagation();
                    side(-1, false);
                    return true;
                case Rml::Input::KI_E:
                case Rml::Input::KI_NEXT:
                    event.StopPropagation();
                    side(1, false);
                    return true;
                default: return false;
            }
            event.StopPropagation();
            goes(dx, dy);
            return true;
        }

        static int focused_in(const std::vector<Spot*>& list) {
            for (size_t i = 0; i < list.size(); i++) {
                if (list[i]->focused()) {
                    return int(i);
                }
            }
            return -1;
        }

        void goes(int dx, int dy) {
            if (popup_open) {
                const int at = focused_in(popup_spots);
                if (at < 0) {
                    popup_focus = true;
                } else if (dx != 0) {
                    popup_spots[size_t(at)]->step(dx);
                } else {
                    const int count = int(popup_spots.size());
                    popup_line = size_t((at + dy + count) % count);
                    focus_on(popup_spots[popup_line]);
                }
                return;
            }
            if (const int at = focused_in(footer); at >= 0) {
                if (dx != 0) {
                    footer[size_t(std::clamp(at + dx, 0, int(footer.size()) - 1))]->focus();
                } else if (dy < 0) {
                    // Up into the column over the button, from its end.
                    column = std::array<int, 3>{ 0, 1, 3 }[size_t(at)];
                    Column& c = columns[size_t(column)];
                    c.at = c.spots.size() - 1;
                    while (c.at > 0 && c.spots[c.at]->gone) {
                        c.at--;
                    }
                    layout();
                    focus_column();
                }
                return;
            }
            for (size_t i = 0; i < columns.size(); i++) {
                Column& c = columns[i];
                int at = focused_in(c.spots);
                if (at < 0) {
                    continue;
                }
                column = int(i);
                c.at = size_t(at);
                if (dx != 0) {
                    c.spots[size_t(at)]->step(dx);
                    return;
                }
                do {
                    at += dy;
                } while (at >= 0 && at < int(c.spots.size()) && c.spots[size_t(at)]->gone);
                if (at < 0) {
                    config::get_config_modal()->get_active_tab()->focus();
                } else if (at >= int(c.spots.size())) {
                    footer[i < 2 ? i : 2]->focus();
                } else {
                    c.at = size_t(at);
                    focus_on(c.spots[c.at]);
                }
                return;
            }
            focus_column();
        }

        float width = 0.0f, top = 0.0f;
        unsigned frames = 0;
        int device = -1; // the pad's profile, or -1 for the keys

        Cut* title = nullptr;
        Element *subtitle = nullptr, *switch_sign = nullptr, *bar = nullptr;
        Label* subtitle_words = nullptr;
        std::array<Button*, 2> sides{};
        std::array<Label*, 2> side_names{};
        float prompt_scale = 1.0f;

        std::array<Column, 4> columns;
        int column = 0, first_shown = 0;
        std::vector<Spot*> footer;
        std::vector<Cut*> footer_art;
        Button *reset = nullptr, *quick_button = nullptr, *apply_button = nullptr;
        bool apply_lit = true, reset_done = false;
        Clock::time_point applied_until{};

        Shade* shade = nullptr;
        Element *popup = nullptr, *popup_plate = nullptr, *popup_rows = nullptr, *popup_foot = nullptr;
        Cut* popup_heading = nullptr;
        Button* cross = nullptr;
        std::vector<Spot*> popup_spots;
        size_t popup_line = 0;
        bool popup_open = false, popup_focus = false;
        float popup_along = 0.0f;
        Clock::time_point popup_moved{};
        Rect popup_at;

        Element* note = nullptr;
        Label* note_words = nullptr;
        Spot* looked_at = nullptr;
        Spot* unasked = nullptr; // it has the focus because the screen opened: no note until something is done
        Clock::time_point looked_since{};
        bool noted = false, note_placed = false, note_beside = true;
    };
}

void game_options::opening() {
    take_focus = true;
    open_frames = 0;
}

std::string game_options::reworded(std::string text) {
    static const std::array<std::pair<std::string_view, std::string_view>, 4> tabs{ {
        { "on the General tab", "in Game Options" },
        { "on the Graphics tab", "in Game Options" },
        { "as a part of the main volume on the Sound tab", "as a part of Main Volume" },
        { "on the Sound tab", "in Game Options" },
    } };
    for (const auto& [was, is] : tabs) {
        for (size_t at = text.find(was); at != std::string::npos; at = text.find(was, at + is.size())) {
            text.replace(at, was.size(), is);
        }
    }
    return text;
}

void combined_create_options_tab() {
    config::create_tab(
        "Game Options",
        game_options::id,
        [](ContextId context, Element* parent) { context.create_element<Page>(parent); },
        nullptr,
        // What was changed is kept, the graphics options too: leaving the screen applies them, and nothing asks.
        [](TabCloseContext to) {
            write_all();
            if (page != nullptr) {
                page->leave();
            }
            if (to == TabCloseContext::ModalClose) {
                take_focus = true;
                open_frames = 0;
            } else if (open_frames > 0 || !config::get_config_modal()->is_open_now()) {
                take_focus = false;
            } // else the menu opens: it leaves the tab it is on for that same tab
        });
}

void combined_hide_option_tabs() {
    for (const std::string& tab : { config::general::id, config::graphics::id, config::sound::id }) {
        config::set_tab_visible(tab, false);
    }
}
