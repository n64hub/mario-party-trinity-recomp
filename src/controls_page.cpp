// The Controls tab as a Controller Settings screen (#859): the village behind a framed panel, a tab for each player, a
// drawing of a controller in the middle with a line from every button to the row that sets it, two slots a row, and the
// player's own rumble strength and stick deadzone as star meters. runtime-patches/config.patch has MP3 make this tab in
// place of RecompFrontend's, and runtime-patches/controls.patch keeps the bindings, the rumble and the deadzone by
// player and lets a tab fill the window.
//
//   icons/controller_settings.svg  the pictures, drawn for this program: the title, the controller, the star, the icons
//   icons/controller_settings.png  the same, rendered at twice the size: what the program has in it
//
// Everything is placed here, in dp (the window's height is 1080 of them, whatever its size): the rows' height is always
// the same and nothing scrolls, and a narrower window brings the columns in and the controller down. The way between the
// places is this file's too (Page::goes), from where they stand, since two columns of rows around a picture are no list.
#include "controls_page.h"

#include <algorithm>
#include <array>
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
#include "composites/ui_assign_players_modal.h"
#include "elements/ui_image.h"
#include "elements/ui_label.h"
#include "elements/ui_modal.h"
#include "librecomp/game.hpp"
#include "recompinput/input_binding.h"
#include "recompinput/input_state.h"
#include "recompinput/players.h"
#include "recompinput/profiles.h"
#include "recompinput/recompinput.h"

#include "game_options.h"
#include "village.h"

#include "controller_settings_bytes.h"

namespace {
    using namespace recompui;
    using recompinput::GameInput;
    using recompinput::InputDevice;
    using recompinput::InputField;
    namespace profiles = recompinput::profiles;
    namespace players = recompinput::players;
    namespace binding = recompinput::binding;

    // A name starting with '?' reaches RecompFrontend's queued images as it is.
    const std::string art_name = "?/trinity/controller_settings";
    constexpr float art_scale = 2.0f; // the picture's pixels to a dp

    constexpr int player_count = 4;
    constexpr int slot_count = int(recompinput::num_bindings_per_input);

    struct Rect {
        float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
        float cx() const { return x + w / 2.0f; }
        float cy() const { return y + h / 2.0f; }
        float right() const { return x + w; }
        float bottom() const { return y + h; }
    };

    // Where the pictures are in icons/controller_settings.svg.
    constexpr Rect title_art{ 0, 0, 1152, 120 };
    constexpr Rect pad_art{ 0, 140, 560, 470 };
    constexpr Rect star_art{ 600, 140, 72, 72 };
    constexpr Rect rumble_art{ 696, 146, 120, 76 };
    constexpr Rect stick_art{ 844, 140, 76, 84 };

    constexpr Color white{ 255, 255, 255, 255 };
    constexpr Color gold{ 255, 208, 56, 255 };
    constexpr Color line_colour{ 112, 232, 255, 255 };
    constexpr Color row_top{ 38, 74, 142, 255 }, row_bottom{ 18, 38, 90, 255 }, row_edge{ 96, 150, 222, 255 };
    constexpr Color cell_colour{ 9, 20, 54, 255 };
    constexpr Color clear_colour{ 0, 0, 0, 0 };

    struct Two { Color top, bottom, edge; };
    constexpr std::array<Two, player_count> player_colours{ {
        { { 66, 172, 255, 255 }, { 18, 92, 214, 255 }, { 12, 58, 148, 255 } },
        { { 255, 104, 96, 255 }, { 208, 28, 40, 255 }, { 138, 12, 24, 255 } },
        { { 78, 212, 96, 255 }, { 18, 142, 52, 255 }, { 8, 92, 32, 255 } },
        { { 255, 218, 72, 255 }, { 232, 158, 8, 255 }, { 158, 98, 0, 255 } },
    } };
    constexpr Two button_colours{ row_top, row_bottom, row_edge };
    constexpr Two lit_colours{ { 255, 178, 62, 255 }, { 226, 106, 14, 255 }, { 255, 224, 120, 255 } };
    constexpr Two back_colours{ { 255, 222, 84, 255 }, { 238, 158, 16, 255 }, { 150, 88, 0, 255 } };

    Color dimmed(Color c, float by) {
        return { uint8_t(c.r * by), uint8_t(c.g * by), uint8_t(c.b * by), c.a };
    }

    // One button of the drawing and its row. The rows go down in the order that keeps their lines from crossing.
    struct Part {
        GameInput input;
        const char* name;
        float x, y; // in pad_art
    };
    constexpr std::array<Part, 9> left_parts{ {
        { GameInput::L, "L Button", 104, 46 },
        { GameInput::DPAD_UP, "D-Pad Up", 98, 124 },
        { GameInput::DPAD_LEFT, "D-Pad Left", 70, 152 },
        { GameInput::DPAD_RIGHT, "D-Pad Right", 126, 152 },
        { GameInput::DPAD_DOWN, "D-Pad Down", 98, 180 },
        { GameInput::Y_AXIS_POS, "Stick Up", 280, 262 },
        { GameInput::X_AXIS_NEG, "Stick Left", 254, 288 },
        { GameInput::X_AXIS_POS, "Stick Right", 306, 288 },
        { GameInput::Y_AXIS_NEG, "Stick Down", 280, 314 },
    } };
    constexpr std::array<Part, 9> right_parts{ {
        { GameInput::R, "R Button", 456, 46 },
        { GameInput::C_UP, "C-Up", 462, 99 },
        { GameInput::C_RIGHT, "C-Right", 491, 128 },
        { GameInput::C_LEFT, "C-Left", 433, 128 },
        { GameInput::C_DOWN, "C-Down", 462, 157 },
        { GameInput::B, "B Button", 360, 170 },
        { GameInput::A, "A Button", 405, 207 },
        { GameInput::START, "Start Button", 280, 160 },
        { GameInput::Z, "Z Button", 350, 318 },
    } };
    struct Extra {
        GameInput input;
        const char* name;
    };
    constexpr Extra extras[] = {
        { GameInput::TOGGLE_MENU, "Open Menu" },
        { GameInput::ACCEPT_MENU, "Menu: Choose" },
        { GameInput::BACK_MENU, "Menu: Back" },
        { GameInput::APPLY_MENU, "Menu: Apply" },
        { GameInput::TAB_LEFT_MENU, "Tab Left" },
        { GameInput::TAB_RIGHT_MENU, "Tab Right" },
        { GameInput::FAST_FORWARD, "Fast-Forward" },
#ifdef RECOMPINPUT_REWIND // not on a page, whose build leaves Rewind out
        { GameInput::REWIND, "Rewind" },
        { GameInput::SAVE_STATE, "Save State" },
        { GameInput::LOAD_STATE, "Load State" },
#endif
    };

    void queue_art() {
        static bool queued = false;
        if (queued) {
            return;
        }
        queued = true;
        int width = 0, height = 0;
        stbi_uc* rgba = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(controller_settings_bytes),
            int(sizeof(controller_settings_bytes)), &width, &height, nullptr, 4);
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
            set_position(Position::Absolute);
            set_pointer_events(PointerEvents::None);
        }

    protected:
        std::string_view get_type_name() override { return "ControlsCut"; }
    };

    void place(Element* e, Rect r) {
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

    Label* words(Element* parent, const std::string& text, float size) {
        Label* label = get_current_context().create_element<Label>(parent, text, theme::Typography::LabelMD);
        label->set_font_size(size);
        label->set_line_height(size * 1.15f);
        label->set_letter_spacing(0.0f);
        label->set_font_weight(700);
        label->set_color(white);
        label->set_white_space(WhiteSpace::Nowrap);
        label->set_pointer_events(PointerEvents::None);
        return label;
    }

    // A gradient covers its own element's border, so the edge round one is an element on top of it.
    Element* edge_on(Element* parent, float width) {
        Element* e = box(parent);
        e->set_inset(0.0f);
        e->set_border_width(width);
        return e;
    }

    void paint(Element* e, Element* edge, const Two& colours, float by = 1.0f) {
        e->set_decorator_vertical_gradient(dimmed(colours.top, by), dimmed(colours.bottom, by));
        edge->set_border_color(dimmed(colours.edge, by));
    }

    // Something that can be chosen: by a click, or by A or Enter while it has the focus.
    class Spot : public Element {
    public:
        Rect at; // in dp, from the page's corner, for the way between them
        std::function<void()> chosen;
        std::function<void(bool)> looked; // the focus or the mouse came or went
        Element* edge = nullptr; // a button's, over its gradient
        Spot* first = nullptr;   // a slot's row's first slot

        Spot(ResourceId rid, Element* parent, uint32_t more = 0) : Element(rid, parent,
                Events(EventType::Click, EventType::Hover, EventType::Focus, EventType::Enable) | more) {
            set_position(Position::Absolute);
            set_display(Display::Flex);
            set_align_items(AlignItems::Center);
            set_justify_content(JustifyContent::Center);
            set_cursor(Cursor::Pointer);
            enable_focus();
            ring = box(this);
            ring->set_inset(-5.0f);
            ring->set_border_width(3.0f);
            ring->set_border_color(white);
            ring->display_hide();
        }

        void put(Rect r, float radius) {
            at = r;
            place(this, r);
            set_border_radius(radius);
            ring->set_border_radius(radius + 5.0f);
            if (edge != nullptr) {
                edge->set_border_radius(radius);
            }
        }

        bool focused() const { return has_focus; }
        bool noticed() const { return has_focus || has_mouse; }

    protected:
        void process_event(const Event& e) override {
            switch (e.type) {
                case EventType::Click:
                    if (is_enabled() && chosen) {
                        chosen();
                    }
                    break;
                case EventType::Hover:
                    has_mouse = std::get<EventHover>(e.variant).active && is_enabled();
                    notice();
                    break;
                case EventType::Focus:
                    has_focus = std::get<EventFocus>(e.variant).active;
                    notice();
                    break;
                case EventType::Enable: {
                    const bool on = std::get<EventEnable>(e.variant).active;
                    set_cursor(on ? Cursor::Pointer : Cursor::None);
                    set_focusable(on);
                    if (!on) {
                        has_mouse = has_focus = false;
                        notice();
                    }
                    break;
                }
                default:
                    break;
            }
        }
        std::string_view get_type_name() override { return "ControlsSpot"; }

    private:
        void notice() {
            show(ring, noticed());
            ring->set_border_color(has_focus ? white : Color{ 255, 255, 255, 120 });
            if (looked) {
                looked(noticed());
            }
        }

        Element* ring = nullptr;
        bool has_focus = false, has_mouse = false;
    };

    // A meter of coloured pieces up to a star, which goes along it by the mouse or by Left and Right.
    class Meter : public Spot {
    public:
        std::function<void(int)> changed;

        Meter(ResourceId rid, Element* parent, int most, int step)
            : Spot(rid, parent, Events(EventType::MouseButton, EventType::Drag, EventType::Navigate)), most(most), step(step) {
            set_drag(Drag::Drag);
            set_background_color(cell_colour);
            set_border_width(3.0f);
            set_border_color(row_edge);
            ContextId context = get_current_context();
            for (size_t i = 0; i < pieces.size(); i++) {
                pieces[i] = box(this);
                pieces[i]->set_background_color(piece_colours[i]);
            }
            star = context.create_element<Cut>(this, star_art);
        }

        void lay(Rect r) {
            put(r, r.h / 2.0f);
            inner = r.w - 6.0f;
            const float h = r.h - 14.0f, w = (inner - 2.0f * end) / float(pieces.size());
            for (size_t i = 0; i < pieces.size(); i++) {
                const bool first = i == 0, last = i + 1 == pieces.size();
                place(pieces[i], { end + w * float(i), 4.0f, w - 2.0f, h });
                const float outer = h / 2.0f, small = 3.0f;
                pieces[i]->set_border_top_left_radius(first ? outer : small);
                pieces[i]->set_border_bottom_left_radius(first ? outer : small);
                pieces[i]->set_border_top_right_radius(last ? outer : small);
                pieces[i]->set_border_bottom_right_radius(last ? outer : small);
            }
            draw();
        }

        void set(int to) {
            value = to;
            draw();
        }

    protected:
        void process_event(const Event& e) override {
            switch (e.type) {
                case EventType::MouseButton: {
                    const EventMouseButton& press = std::get<EventMouseButton>(e.variant);
                    if (press.button == MouseButton::Left && press.pressed) {
                        by_mouse(press.x);
                    }
                    break;
                }
                case EventType::Drag:
                    by_mouse(std::get<EventDrag>(e.variant).x);
                    break;
                case EventType::Navigate:
                    break;
                default:
                    Spot::process_event(e);
            }
        }
        std::string_view get_type_name() override { return "ControlsMeter"; }

    private:
        bool handle_navigation_event(Rml::Event& event) override {
            const int key = event.GetParameter<int>("key_identifier", Rml::Input::KI_UNKNOWN);
            if (key != Rml::Input::KI_LEFT && key != Rml::Input::KI_RIGHT) {
                return false;
            }
            event.StopPropagation();
            // From between two steps, to the next one.
            const int to = key == Rml::Input::KI_RIGHT ? (value / step + 1) * step : ((value + step - 1) / step - 1) * step;
            change(to);
            return true;
        }

        void by_mouse(float x) {
            const float dp = get_dp_to_pixel_ratio();
            const float along = ((x - get_absolute_left()) / dp - 3.0f - end) / (inner - 2.0f * end);
            change(int(std::lround(along * float(most) / float(step))) * step);
        }

        void change(int to) {
            to = std::clamp(to, 0, most);
            if (to != value) {
                set(to);
                if (changed) {
                    changed(to);
                }
            }
        }

        void draw() {
            const float along = float(value) / float(most);
            for (size_t i = 0; i < pieces.size(); i++) {
                pieces[i]->set_opacity(along * float(pieces.size()) > float(i) + 0.01f ? 1.0f : 0.22f);
            }
            const float size = at.h + 20.0f;
            place(star, { end + (inner - 2.0f * end) * along - size / 2.0f, (at.h - 6.0f - size) / 2.0f, size, size });
        }

        static constexpr float end = 5.0f;
        static constexpr std::array<Color, 12> piece_colours{ {
            { 52, 206, 244, 255 }, { 44, 214, 214, 255 }, { 48, 212, 160, 255 }, { 72, 208, 92, 255 },
            { 134, 216, 62, 255 }, { 200, 224, 48, 255 }, { 250, 214, 40, 255 }, { 255, 184, 36, 255 },
            { 255, 148, 36, 255 }, { 250, 108, 40, 255 }, { 240, 70, 46, 255 }, { 222, 38, 50, 255 },
        } };
        std::array<Element*, 12> pieces{};
        Cut* star = nullptr;
        const int most, step;
        float inner = 1.0f;
        int value = 0;
    };

    // One of the two slots of a row.
    struct Slot {
        Spot* spot = nullptr;
        Label* glyph = nullptr;
        std::string shown;
    };

    struct Row {
        GameInput input{};
        std::string name;
        bool extra = false;
        float part_x = 0.0f, part_y = 0.0f;
        bool on_left = false;
        Element* back = nullptr;
        Element* edge = nullptr;
        Label* label = nullptr;
        std::array<Slot, slot_count> slots;
        // Its line to the drawing: level from the row, then straight to the part.
        std::array<Element*, 2> line{};
        Element* dot = nullptr;
        int lit = -1;
    };

    void save() {
        profiles::save_controls_config(recomp::get_config_path() / (config::controls::id + ".json"));
    }

    class Page;
    Page* page = nullptr;
    // What the page opens on, kept while the program runs.
    int last_player = 0;
    // Map Inputs in Game Options opened it, until it is left.
    bool came_from_options = false;

    // The menu's own line of what the buttons do, which Modal has no getter of.
    struct Hints : Modal {
        static Element* of(Modal* menu) { return menu->*&Hints::menu_actions_wrapper; }
    };

    // Back to the screen this one was opened from.
    void go_back() {
        if (came_from_options) {
            game_options::opening(true);
            config::set_tab(game_options::id);
        } else {
            config::close();
        }
    }

    class Page : public Element {
    public:
        Page(ResourceId rid, Element* parent) : Element(rid, parent,
                Events(EventType::Update, EventType::Navigate)) {
            page = this;
            queue_art();
            set_position(Position::Absolute);
            set_inset(0.0f);
            player = last_player;
            device = first_device(player);

            own_tab = config::get_config_modal()->get_active_tab();
            TabbedModal* menu = config::get_config_modal();
            Element* behind = menu->set_full_window(true);
            village::behind(behind, 0);
            // Under the tabs at the top, whose words stand on the sky.
            Element* strip = box(behind);
            strip->set_left(0.0f);
            strip->set_top(0.0f);
            strip->set_width(100.0f, Unit::Percent);
            strip->set_height(76.0f);
            strip->set_background_color(Color{ 8, 16, 44, 214 });
            // Those at the bottom stand on the grass itself.
            village::outlined(Hints::of(menu));

            // While a button is waited for, B may be the one that is meant, on another pad than the one that sets it.
            menu->set_menu_action_callback(MenuAction::Back, [] {
                if (page != nullptr && !page->waiting) {
                    go_back();
                }
            }, "Back");

            make();
            layout();
            refresh();
            queue_update();
        }

        ~Page() override {
            if (page == this) {
                page = nullptr;
            }
        }

        // Another tab or no menu: nothing waits for a button any more, and the pad's Apply is the other tabs' again.
        void leave() {
            if (waiting) {
                binding::stop_scanning();
                waiting = false;
                refresh();
            }
            if (clear_offered) {
                config::get_config_modal()->remove_menu_action_callback(MenuAction::Apply);
                clear_offered = false;
            }
            came_from_options = false;
        }

    protected:
        void process_event(const Event& e) override {
            if (e.type == EventType::Update) {
                tick();
                queue_update();
            }
        }
        std::string_view get_type_name() override { return "ControlsPage"; }

    private:
        // ---- what it is made of

        Spot* spot(Element* parent) {
            Spot* s = get_current_context().create_element<Spot>(parent);
            spots.push_back(s);
            return s;
        }

        Spot* button(const std::string& text, std::function<void()> chosen) {
            Spot* s = spot(this);
            s->edge = edge_on(s, 3.0f);
            paint(s, s->edge, button_colours);
            words(s, text, 23.0f);
            s->chosen = std::move(chosen);
            return s;
        }

        void make() {
            ContextId context = get_current_context();
            title = context.create_element<Cut>(this, title_art);

            // The frame: wood between two dark edges, round a panel dark enough to read on.
            struct Edge { Color colour; float width; };
            const std::array<Edge, 3> edges{ { { { 96, 56, 22, 255 }, 3 }, { { 206, 150, 88, 255 }, 8 }, { { 120, 74, 34, 255 }, 3 } } };
            for (size_t i = 0; i < edges.size(); i++) {
                frame[i] = box(this);
                frame[i]->set_border_color(edges[i].colour);
                frame[i]->set_border_width(edges[i].width);
                inset[i] = i == 0 ? 0.0f : inset[i - 1] + edges[i - 1].width;
                frame[i]->set_border_radius(38.0f - inset[i]);
            }
            frame[2]->set_background_color(Color{ 11, 24, 62, 222 });

            for (int i = 0; i < player_count; i++) {
                Spot* tab = spot(this);
                tab->set_flex_direction(FlexDirection::Column);
                tab->edge = edge_on(tab, 4.0f);
                tab->set_overflow(Overflow::Visible);
                words(tab, "Player " + std::to_string(i + 1), 26.0f);
                held[i] = words(tab, "", 15.0f);
                tab->chosen = [this, i] { choose_player(i); };
                tabs[i] = tab;
            }
            tabs[player]->set_as_primary_focus(true);

            device_label = words(this, "Input Device:", 23.0f);
            device_label->set_position(Position::Absolute);
            devices[0] = button("Controller", [this] { choose_device(InputDevice::Controller); });
            devices[1] = button("Keyboard", [this] { choose_device(InputDevice::Keyboard); });
            assign = button("Assign Players", [this] {
                stop();
                if (!players::has_enough_players_assigned()) {
                    recompinput::playerassignment::start();
                }
                AssignPlayersModal::open();
            });
            clear = button("Clear Button", [this] { clear_picked(); });
            reset = button("Reset Controls", [this] { reset_player(); });

            pad = context.create_element<Cut>(this, pad_art);
            auto add_part = [this](const Part& part, bool on_left) {
                Row& row = add_row(part.input, part.name);
                row.on_left = on_left;
                row.part_x = part.x;
                row.part_y = part.y;
            };
            rows.reserve(left_parts.size() + right_parts.size() + std::size(extras));
            for (const Part& part : left_parts) {
                add_part(part, true);
            }
            for (const Part& part : right_parts) {
                add_part(part, false);
            }
            // The lines first and then the dots, so that no line goes over another's dot.
            for (Row& row : rows) {
                for (Element*& piece : row.line) {
                    piece = box(this);
                    piece->set_border_width(1.0f);
                    piece->set_border_color(Color{ 8, 28, 70, 200 });
                    piece->set_border_radius(2.5f);
                }
            }
            for (Row& row : rows) {
                row.dot = box(this);
                row.dot->set_border_width(2.0f);
                row.dot->set_border_color(Color{ 8, 28, 70, 230 });
            }
            for (const Extra& extra : extras) {
                if (!recompinput::get_game_input_disabled(extra.input)) {
                    add_row(extra.input, extra.name).extra = true;
                }
            }

            auto add_meter = [&](Element*& icon, Rect art, Label*& name, const char* text, Label*& number, int most, int step) {
                name = words(this, text, 23.0f);
                name->set_position(Position::Absolute);
                icon = context.create_element<Cut>(this, art);
                Meter* meter = context.create_element<Meter>(this, most, step);
                spots.push_back(meter);
                number = words(this, "", 26.0f);
                number->set_position(Position::Absolute);
                return meter;
            };
            rumble = add_meter(rumble_icon, rumble_art, rumble_name, "Rumble Strength:", rumble_number, 100, 5);
            rumble->changed = [this](int to) {
                profiles::set_player_rumble_strength(player, to);
                rumble_number->set_text(std::to_string(to) + "%");
            };
            // 99, as all of the way would leave the stick none (profiles::set_player_joystick_deadzone).
            deadzone = add_meter(deadzone_icon, stick_art, deadzone_name, "Joystick Deadzone:", deadzone_number, 99, 1);
            deadzone->changed = [this](int to) {
                profiles::set_player_joystick_deadzone(player, to);
                deadzone_number->set_text(std::to_string(to) + "%");
            };

            help = words(this, "", 21.0f);
            help->set_position(Position::Absolute);
            help->set_text_align(TextAlign::Center);
            help->set_overflow(Overflow::Hidden);

            back = spot(this);
            back->edge = edge_on(back, 4.0f);
            paint(back, back->edge, back_colours);
            words(back, "Back", 29.0f);
            back->chosen = [] { go_back(); };
        }

        Row& add_row(GameInput input, const char* name) {
            Row& row = rows.emplace_back();
            const size_t index = rows.size() - 1;
            row.input = input;
            row.name = name;
            row.back = box(this);
            row.back->set_border_radius(12.0f);
            row.edge = edge_on(row.back, 2.5f);
            row.edge->set_border_radius(12.0f);
            paint(row.back, row.edge, button_colours);
            row.label = words(row.back, name, 23.0f);
            row.label->set_position(Position::Absolute);
            for (int i = 0; i < slot_count; i++) {
                Slot& slot = row.slots[i];
                slot.spot = spot(this);
                slot.spot->first = row.slots[0].spot;
                slot.spot->set_border_width(2.0f);
                slot.spot->set_border_color(clear_colour);
                slot.spot->set_background_color(cell_colour);
                slot.spot->chosen = [this, index, i] { listen(index, i); };
                slot.spot->looked = [this, index, i](bool on) {
                    if (on && !waiting && rows[index].slots[i].spot->focused()) {
                        pick(int(index), i);
                    }
                    light(rows[index]);
                };
                slot.glyph = words(slot.spot, "", 28.0f);
                slot.glyph->set_font_family("promptfont");
                slot.glyph->set_font_style(FontStyle::Normal);
                slot.glyph->set_font_weight(400);
            }
            return row;
        }

        // ---- where it all goes

        void put(Row& row, Rect r, float size, float slot_width) {
            place(row.back, r);
            row.label->set_font_size(size);
            row.label->set_line_height(r.h);
            row.label->set_left(18.0f);
            row.label->set_top(0.0f);
            const float gap = 6.0f, margin = 5.0f;
            for (int i = 0; i < slot_count; i++) {
                const float x = r.right() - margin - (slot_width + gap) * float(slot_count - i) + gap;
                row.slots[i].spot->put({ x, r.y + margin, slot_width, r.h - 2.0f * margin }, 8.0f);
            }
        }

        // The size of the window is asked for every frame, so this only runs when it changes.
        void layout() {
            const float dp = get_dp_to_pixel_ratio();
            width = get_client_width() / dp;
            const float over = get_absolute_top() / dp; // the tabs above the page
            top = over;
            if (width <= 0.0f) {
                return;
            }
            const float mid = width / 2.0f;
            const float w = std::min(1760.0f, width - 64.0f);
            const float left = mid - w / 2.0f, right = mid + w / 2.0f;
            auto y = [over](float from_window) { return from_window - over; };

            place(title, { mid - 461.0f, y(68), 922, 96 });
            const Rect panel{ left, y(184), w, 804 };
            for (size_t i = 0; i < frame.size(); i++) {
                const float in = inset[i];
                place(frame[i], { panel.x + in, panel.y + in, panel.w - 2.0f * in, panel.h - 2.0f * in });
            }

            tab_width = std::min(290.0f, (w - 120.0f) / 4.0f - 12.0f);
            for (int i = 0; i < player_count; i++) {
                put_tab(i);
            }

            const float in = 34.0f;
            const float tool_y = y(228), tool_h = 44.0f;
            device_label->set_left(left + in);
            device_label->set_top(tool_y + 8.0f);
            const float narrow = w < 1500.0f ? 0.88f : 1.0f;
            float x = left + in + 166.0f;
            for (Spot* s : devices) {
                s->put({ x, tool_y, 150.0f * narrow, tool_h }, 12.0f);
                x += 150.0f * narrow + 12.0f;
            }
            x = right - in;
            for (Spot* s : { reset, clear, assign }) {
                const float bw = (s == clear ? 172.0f : 196.0f) * (s == clear ? 1.0f : narrow * 1.04f);
                x -= bw;
                s->put({ x, tool_y, bw, tool_h }, 12.0f);
                x -= 12.0f;
            }

            const float row_w = std::min(430.0f, (w - 2.0f * in) * 0.285f), row_h = 45.0f, pitch = 51.0f, rows_y = y(286);
            const float slot_w = std::min(92.0f, (row_w - 170.0f) / 2.0f);
            const float row_size = row_w < 400.0f ? 21.0f : 23.0f;
            const float inside = w - 2.0f * (in + row_w);
            const float scale = std::min(0.985f, (inside - 100.0f) / pad_art.w);
            const Rect drawn{ mid - pad_art.w * scale / 2.0f, rows_y + (pitch * 9.0f - 6.0f - pad_art.h * scale) / 2.0f,
                pad_art.w * scale, pad_art.h * scale };
            place(pad, drawn);
            int on_left = 0, on_right = 0, extra = 0, extra_count = 0;
            for (const Row& row : rows) {
                extra_count += row.extra;
            }
            const int across = (extra_count + 1) / 2;
            const float extra_w = (w - 2.0f * in - 12.0f * float(across - 1)) / float(std::max(across, 1));
            for (Row& row : rows) {
                if (row.extra) {
                    const int column = extra % across, line = extra / across;
                    put(row, { left + in + (extra_w + 12.0f) * float(column), y(756) + 48.0f * float(line), extra_w, 42.0f },
                        extra_w < 290.0f ? 17.0f : 20.0f, extra_w < 290.0f ? 50.0f : 66.0f);
                    extra++;
                    continue;
                }
                int& n = row.on_left ? on_left : on_right;
                const Rect r{ row.on_left ? left + in : right - in - row_w, rows_y + pitch * float(n), row_w, row_h };
                put(row, r, row_size, slot_w);
                n++;
                draw_line(row, row.on_left ? r.right() : r.x, r.cy(), drawn.x + row.part_x * scale, drawn.y + row.part_y * scale);
            }

            const float meter_y = y(866), meter_h = 34.0f, half = (w - 2.0f * in) / 2.0f;
            auto put_meter = [&](float from, Label* name, float name_w, Element* icon, Rect art, Meter* meter, Label* number) {
                name->set_left(from);
                name->set_top(meter_y + 4.0f);
                const float icon_w = art.w * 0.78f, icon_h = art.h * 0.78f;
                place(icon, { from + name_w, meter_y + (meter_h - icon_h) / 2.0f, icon_w, icon_h });
                const float bar = from + name_w + icon_w + 22.0f, number_w = 74.0f;
                meter->lay({ bar, meter_y, from + half - 24.0f - number_w - bar, meter_h });
                number->set_left(from + half - 24.0f - number_w + 22.0f);
                number->set_top(meter_y + 2.0f);
            };
            put_meter(left + in, rumble_name, 194.0f, rumble_icon, rumble_art, rumble, rumble_number);
            put_meter(mid + 24.0f, deadzone_name, 220.0f, deadzone_icon, stick_art, deadzone, deadzone_number);

            help->set_left(left + in);
            help->set_width(w - 2.0f * in);
            help->set_top(y(918));
            back->put({ mid - 110.0f, y(955), 220, 56 }, 14.0f);
        }

        // The player shown has the taller tab.
        void put_tab(int i) {
            const float total = tab_width * 4.0f + 12.0f * 3.0f, raise = i == player ? 8.0f : 0.0f;
            tabs[i]->put({ width / 2.0f - total / 2.0f + (tab_width + 12.0f) * float(i), 164.0f - top - raise,
                tab_width, 56.0f + raise }, 14.0f);
        }

        void draw_line(Row& row, float x0, float y0, float x1, float y1) {
            const float level = row.on_left ? 26.0f : -26.0f, thick = 5.0f; // with its dark edges
            const float xm = x0 + level;
            place(row.line[0], { std::min(x0, xm), y0 - thick / 2.0f, std::abs(level), thick });
            const float dx = x1 - xm, dy = y1 - y0, length = std::hypot(dx, dy);
            place(row.line[1], { (xm + x1) / 2.0f - length / 2.0f, (y0 + y1) / 2.0f - thick / 2.0f, length, thick });
            row.line[1]->set_rotation(std::atan2(dy, dx) * 180.0f / 3.14159265f);
            const float size = 12.0f;
            place(row.dot, { x1 - size / 2.0f, y1 - size / 2.0f, size, size });
            row.dot->set_border_radius(size);
            row.lit = -1;
            light(row);
        }

        // ---- how it looks now

        // A row whose slot is looked at or picked has its line and its part in gold.
        void light(Row& row) {
            bool on = picked >= 0 && &rows[picked] == &row;
            for (const Slot& slot : row.slots) {
                on = on || slot.spot->noticed();
            }
            if (row.lit == int(on)) {
                return;
            }
            row.lit = on;
            row.edge->set_border_color(on ? gold : row_edge);
            if (row.dot != nullptr) {
                const Color colour = on ? gold : line_colour;
                for (Element* piece : row.line) {
                    piece->set_background_color(colour);
                    piece->set_opacity(on ? 1.0f : 0.85f);
                }
                row.dot->set_background_color(on ? gold : white);
                row.dot->set_scale_2D(on ? 1.7f : 1.0f, on ? 1.7f : 1.0f);
            }
        }

        // The menus' keys are the program's own and can't be changed, so on the keyboard they are only shown.
        bool fixed(const Row& row) const {
            return device == InputDevice::Keyboard && recompinput::get_game_input_is_menu(row.input);
        }

        int profile() const { return profiles::get_input_profile_for_player(player, device); }

        void refresh() {
            for (int i = 0; i < player_count; i++) {
                const bool on = i == player;
                paint(tabs[i], tabs[i]->edge, player_colours[i], on ? 1.0f : 0.62f);
                if (on) {
                    tabs[i]->edge->set_border_color(white);
                }
                put_tab(i);
                held[i]->set_text(holder(i));
                held[i]->set_color(on ? white : Color{ 255, 255, 255, 190 });
            }
            for (int i = 0; i < 2; i++) {
                paint(devices[i], devices[i]->edge, (device == InputDevice::Keyboard) == (i == 1) ? lit_colours : button_colours);
            }
            const int from = profile();
            for (Row& row : rows) {
                const bool is_fixed = fixed(row);
                row.back->set_opacity(is_fixed ? 0.55f : 1.0f);
                for (int i = 0; i < slot_count; i++) {
                    const InputField field = profiles::get_input_binding(from, row.input, size_t(i));
                    const bool blank = field.is_empty() || (field.input_type == recompinput::InputType::Keyboard &&
                        menu_action_mapping::is_sdl_input_fake_mapped(field.input_id));
                    Slot& slot = row.slots[i];
                    if (slot.spot->is_enabled() == is_fixed) {
                        slot.spot->set_enabled(!is_fixed);
                        slot.spot->set_opacity(is_fixed ? 0.55f : 1.0f);
                    }
                    set_glyph(slot, blank ? "" : field.to_string());
                }
                light(row);
            }
            draw_picked();
            const int strength = profiles::get_player_rumble_strength(player);
            rumble->set(strength);
            rumble_number->set_text(std::to_string(strength) + "%");
            const int dead = profiles::get_player_joystick_deadzone(player);
            deadzone->set(dead);
            deadzone_number->set_text(std::to_string(dead) + "%");
            say();
        }

        void set_glyph(Slot& slot, const std::string& text) {
            if (slot.shown == text) {
                return;
            }
            slot.shown = text;
            slot.glyph->set_text(text);
            // A key with a long name, in a narrow slot.
            slot.glyph->set_font_size(text.size() > 9 ? 17.0f : text.size() > 5 ? 22.0f : 28.0f);
        }

        void draw_picked() {
            for (size_t r = 0; r < rows.size(); r++) {
                for (int i = 0; i < slot_count; i++) {
                    const bool on = int(r) == picked && i == picked_slot;
                    Spot* s = rows[r].slots[i].spot;
                    s->set_border_color(on ? gold : clear_colour);
                    s->set_background_color(on && waiting ? Color{ 176, 108, 8, 255 } : cell_colour);
                }
                light(rows[r]);
            }
            const bool can = picked >= 0;
            if (clear->is_enabled() != can) {
                clear->set_enabled(can);
            }
            clear->set_opacity(can ? 1.0f : 0.5f);
        }

        void say(const std::string& instead = {}) {
            std::string text = instead;
            if (text.empty() && waiting) {
                text = "Press the " + std::string(device == InputDevice::Keyboard ? "key" : "button") + " for " +
                    rows[picked].name + ". Backspace leaves it empty, Escape keeps it as it was.";
            } else if (text.empty()) {
                text = "Select a button above, then press the input you want to bind. "
                    "Press Backspace to clear the highlighted one.";
            }
            help->set_text(text);
            help->set_color(waiting || !instead.empty() ? gold : white);
        }

        // Who plays as this player: what they were given, or until players are assigned what they play on.
        std::string holder(int i) {
            if (!players::is_single_player_mode() && players::get_player_is_assigned(i)) {
                const recompinput::Player& who = players::get_player(i);
                const char* name = who.controller != nullptr ? SDL_GameControllerName(who.controller) : nullptr;
                return who.controller == nullptr ? "Keyboard" : name != nullptr ? name : "Controller";
            }
            const std::string name = players::is_single_player_mode() ? recompinput::get_port_controller_name(i) : "";
            return !name.empty() ? name : i == 0 && players::is_single_player_mode() ? "Keyboard" : "Not Assigned";
        }

        InputDevice first_device(int i) {
            return holder(i) == "Keyboard" ? InputDevice::Keyboard : InputDevice::Controller;
        }

        // ---- what is done with it

        void stop() {
            if (waiting) {
                binding::stop_scanning();
                waiting = false;
            }
        }

        void choose_player(int i) {
            stop();
            player = last_player = i;
            device = first_device(i);
            picked = -1;
            for (int t = 0; t < player_count; t++) {
                tabs[t]->set_as_primary_focus(t == i);
            }
            refresh();
        }

        void choose_device(InputDevice to) {
            stop();
            device = to;
            picked = -1;
            refresh();
        }

        void pick(int row, int slot) {
            if (picked != row || picked_slot != slot) {
                picked = row;
                picked_slot = slot;
                draw_picked();
                say();
            }
        }

        void listen(size_t row, int slot) {
            stop();
            pick(int(row), slot);
            waiting = true;
            binding::start_scanning(player, rows[row].input, slot, device);
            set_glyph(rows[row].slots[slot], "...");
            draw_picked();
            say();
        }

        // A slot was set or cleared. The menus' main buttons can't all go, or nobody could open or leave them.
        void changed(const Row& row) {
            std::string note;
            if (!recompinput::get_game_input_clearable(row.input)) {
                bool any = false;
                for (int i = 0; i < slot_count; i++) {
                    any = any || !profiles::get_input_binding(profile(), row.input, size_t(i)).is_empty();
                }
                if (!any) {
                    profiles::reset_input_binding(profile(), device, row.input);
                    note = row.name + " always needs a button, so it has its default again.";
                }
            }
            if (device == InputDevice::Controller) {
                profiles::set_player_bindings_edited(player);
            }
            refresh();
            if (recompinput::get_game_input_is_menu(row.input)) {
                config::get_config_modal()->render_menu_actions();
            }
            if (!note.empty()) {
                say(note);
            }
            save();
        }

        void clear_picked() {
            stop();
            if (picked < 0 || fixed(rows[picked])) {
                return;
            }
            profiles::set_input_binding(profile(), rows[picked].input, size_t(picked_slot), InputField{});
            changed(rows[picked]);
        }

        void reset_player() {
            stop();
            profiles::reset_profile_bindings(profile(), device);
            if (device == InputDevice::Controller) {
                profiles::set_player_bindings_edited(player);
            }
            profiles::reset_player_strengths(player);
            refresh();
            config::get_config_modal()->render_menu_actions();
            say("Player " + std::to_string(player + 1) + "'s " +
                (device == InputDevice::Keyboard ? "keyboard" : "controller") + " controls are the defaults again.");
            save();
        }

        void tick() {
            // Not once another tab is chosen, which is a moment before this page goes.
            if (!clear_offered && config::get_config_modal()->get_active_tab() == own_tab) {
                clear_offered = true;
                config::get_config_modal()->set_menu_action_callback(MenuAction::Apply, [] {
                    if (page != nullptr && !page->waiting) {
                        page->clear_picked();
                    }
                }, "Clear Button");
            }
            // Escape is the keys' only way back, so it goes where Back does. A pad has a button for each, and its other one
            // closes the menu.
            if (const int now = came_from_options && !get_cont_active(); now != escape_goes_back) {
                escape_goes_back = now;
                config::get_config_modal()->set_menu_action_callback(MenuAction::Toggle, [] {
                    if (page != nullptr && page->escape_goes_back == 1) {
                        go_back();
                    } else {
                        config::close();
                    }
                }, now ? "Back" : "Close");
            }
            const float dp = get_dp_to_pixel_ratio();
            if (std::abs(get_client_width() / dp - width) > 0.5f || std::abs(get_absolute_top() / dp - top) > 0.5f) {
                layout();
            }
            const bool cleared = binding::take_clear_pressed();
            if (waiting && !binding::is_binding()) {
                waiting = false;
                changed(rows[picked]);
            } else if (cleared && !waiting && !recompinput::playerassignment::is_active()) {
                clear_picked();
            }
            // Pads come and go, and players are assigned over the page.
            if (++frames % 20 == 0) {
                std::string now;
                for (int i = 0; i < player_count; i++) {
                    now += holder(i) + "\n";
                }
                if (now != holders) {
                    const bool first = holders.empty();
                    holders = now;
                    if (!first && !waiting) {
                        refresh();
                    }
                }
            }
        }

        // ---- the way through it

        bool handle_navigation_event(Rml::Event& event) override {
            int dx = 0, dy = 0;
            switch (event.GetParameter<int>("key_identifier", Rml::Input::KI_UNKNOWN)) {
                case Rml::Input::KI_LEFT: dx = -1; break;
                case Rml::Input::KI_RIGHT: dx = 1; break;
                case Rml::Input::KI_UP: dy = -1; break;
                case Rml::Input::KI_DOWN: dy = 1; break;
                default: return false;
            }
            event.StopPropagation();
            goes(dx, dy);
            return true;
        }

        // To the nearest in that direction: along its own line for Left and Right, and for Up and Down on the next line
        // that way, what is nearest to where the last step sideways ended.
        void goes(int dx, int dy) {
            Spot* from = nullptr;
            for (Spot* s : spots) {
                if (s->focused()) {
                    from = s;
                }
            }
            if (from == nullptr) {
                tabs[player]->focus();
                return;
            }
            if (from != came_to) {
                along = from->at.cx();
            }
            Spot* to = nullptr;
            float best = 0.0f;
            // The two meters are side by side, where Left and Right move the star.
            if (dy == 1 && from == rumble) {
                to = deadzone;
            } else if (dy == -1 && from == deadzone) {
                to = rumble;
            } else if (dy == -1 && from == back) {
                to = deadzone;
            } else {
                for (Spot* s : spots) {
                    if (s == from || !s->is_enabled()) {
                        continue;
                    }
                    const float x = s->at.cx() - from->at.cx(), y = s->at.cy() - from->at.cy();
                    float cost;
                    if (dx != 0) {
                        if (x * float(dx) <= 1.0f || std::abs(y) > 20.0f) {
                            continue;
                        }
                        cost = std::abs(x);
                    } else {
                        if (y * float(dy) <= 20.0f) {
                            continue;
                        }
                        cost = std::abs(y) * 100.0f + std::abs(s->at.cx() - along);
                    }
                    if (to == nullptr || cost < best) {
                        to = s;
                        best = cost;
                    }
                }
                if (dy == 1 && (to == rumble || to == deadzone)) {
                    to = rumble;
                }
            }
            if (to == nullptr) {
                if (dy != 0) { // over the first line, and round from under the last
                    config::get_config_modal()->get_active_tab()->focus();
                }
                return;
            }
            // Into the rows by their first slot, whatever was above or below it.
            if (dy != 0 && from->first == nullptr && to->first != nullptr) {
                to = to->first;
                along = to->at.cx();
            }
            if (dx != 0) {
                along = to->at.cx();
            }
            came_to = to;
            to->focus();
        }

        int player = 0;
        InputDevice device = InputDevice::Controller;
        int picked = -1, picked_slot = 0; // the highlighted slot, which Clear Button and Backspace empty
        bool waiting = false;             // for its button
        bool clear_offered = false;
        int escape_goes_back = -1;        // or closes the menu; -1 before either was said
        Element* own_tab = nullptr;
        std::string holders;
        unsigned frames = 0;

        float width = 0.0f, top = 0.0f, tab_width = 0.0f, along = 0.0f;
        Spot* came_to = nullptr;
        std::vector<Spot*> spots;

        Element* title = nullptr;
        std::array<Element*, 3> frame{};
        std::array<float, 3> inset{};
        std::array<Spot*, player_count> tabs{};
        std::array<Label*, player_count> held{};
        Label* device_label = nullptr;
        std::array<Spot*, 2> devices{};
        Spot *assign = nullptr, *clear = nullptr, *reset = nullptr, *back = nullptr;
        Element* pad = nullptr;
        std::vector<Row> rows;
        Element *rumble_icon = nullptr, *deadzone_icon = nullptr;
        Label *rumble_name = nullptr, *deadzone_name = nullptr, *rumble_number = nullptr, *deadzone_number = nullptr;
        Meter *rumble = nullptr, *deadzone = nullptr;
        Label* help = nullptr;
    };
}

void controls_page::from_options() {
    came_from_options = true;
}

void combined_create_controls_tab() {
    profiles::set_per_player(true);
    config::create_tab(
        config::controls::tab_name,
        config::controls::id,
        [](ContextId context, Element* parent) { context.create_element<Page>(parent); },
        nullptr,
        [](TabCloseContext) {
            if (page != nullptr) {
                page->leave();
            }
            save();
        });
}
