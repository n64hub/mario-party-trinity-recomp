// What this program's own screens in the settings' menu are made of (src/game_options.cpp, src/install_page.cpp): boxes
// placed by hand, their gradients and edges, words, the buttons' names, and places that can be chosen. All in dp, of which
// the window's height is always 1080.
#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

// stb_image, as src/village.cpp has it.
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb/stb_image.h"

#include "recompui/recompui.h"
#include "elements/ui_element.h"
#include "elements/ui_image.h"
#include "elements/ui_label.h"
#include "recompinput/input_state.h"
#include "recompinput/players.h"
#include "recompinput/profiles.h"
#include "recompinput/promptfont.h"
#include "recompinput/recompinput.h"

namespace page_parts {
using namespace recompui;
using recompinput::GameInput;
namespace profiles = recompinput::profiles;
namespace players = recompinput::players;

struct Rect { float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f; };
struct Two { Color top, bottom, edge; };
inline constexpr Color white{ 255, 255, 255, 255 };

// A PNG the program has in it, drawn at twice the size it is shown at. A name starting with '?' reaches RecompFrontend's
// queued images as it is.
inline constexpr float art_scale = 2.0f; // the picture's pixels to a dp
inline void queue_picture(const std::string& name, const void* png, size_t size) {
    static std::unordered_set<std::string> queued;
    if (!queued.insert(name).second) {
        return;
    }
    int width = 0, height = 0;
    stbi_uc* rgba = stbi_load_from_memory(static_cast<const stbi_uc*>(png), int(size), &width, &height, nullptr, 4);
    if (rgba == nullptr) {
        return;
    }
    const char* bytes = reinterpret_cast<const char*>(rgba);
    queue_image_from_bytes_rgba32(name, std::vector<char>(bytes, bytes + size_t(width) * size_t(height) * 4),
        uint32_t(width), uint32_t(height));
    stbi_image_free(rgba);
}

// A part of such a picture.
class Picture : public Image {
public:
    Picture(ResourceId rid, Element* parent, const std::string& name, Rect cut) : Image(rid, parent, name) {
        set_part(cut);
        set_flex_shrink(0.0f);
        set_pointer_events(PointerEvents::None);
    }

    void set_part(Rect cut) {
        set_attribute("rect", std::to_string(cut.x * art_scale) + " " + std::to_string(cut.y * art_scale) + " " +
            std::to_string(cut.w * art_scale) + " " + std::to_string(cut.h * art_scale));
    }

protected:
    std::string_view get_type_name() override { return "PagePicture"; }
};

inline void place(Element* e, Rect r) {
    e->set_position(Position::Absolute);
    e->set_left(r.x);
    e->set_top(r.y);
    e->set_width(r.w);
    e->set_height(r.h);
}

inline void show(Element* e, bool shown) {
    if (shown) {
        e->display_show();
    } else {
        e->display_hide();
    }
}

inline Element* box(Element* parent) {
    Element* e = get_current_context().create_element<Element>(parent, 0, "div", false);
    e->set_position(Position::Absolute);
    e->set_pointer_events(PointerEvents::None);
    return e;
}

// One after the other in its parent, its own children in a row.
inline Element* row(Element* parent, float gap) {
    Element* e = get_current_context().create_element<Element>(parent, 0, "div", false);
    e->set_display(Display::Flex);
    e->set_flex_direction(FlexDirection::Row);
    e->set_align_items(AlignItems::Center);
    e->set_gap(gap);
    e->set_flex_shrink(0.0f);
    return e;
}

inline Label* words(Element* parent, const std::string& text, float size, const Color& color = white) {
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
inline Element* edge_on(Element* parent, float width, float radius) {
    Element* e = box(parent);
    e->set_inset(0.0f);
    e->set_border_width(width);
    e->set_border_radius(radius);
    return e;
}

inline void paint(Element* e, Element* edge, const Two& colours) {
    e->set_decorator_vertical_gradient(colours.top, colours.bottom);
    edge->set_border_color(colours.edge);
}

inline Element* painted(Element* e, const Two& colours, float width, float radius) {
    e->set_border_radius(radius);
    Element* edge = edge_on(e, width, radius);
    paint(e, edge, colours);
    return edge;
}

// ---- the pad's and the keys' names, as the village's bar has them (src/village.cpp)

inline int pad_profile() {
    return players::is_single_player_mode() ? profiles::get_sp_controller_profile_index()
        : profiles::get_input_profile_for_player(0, recompinput::InputDevice::Controller);
}

inline std::string pad_button(int profile, GameInput input, bool start = false) {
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
inline void prompt(Element* parent, bool pad, const std::vector<std::string>& buttons, const char* does, float size) {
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
    std::string_view get_type_name() override { return "PageSpot"; }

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
        // Dark round the white, which a light picture behind it would hide.
        around = edge_on(this, 2.0f, 20.0f);
        around->set_inset(-7.0f);
        around->set_border_color(Color{ 12, 20, 60, 210 });
        around->display_hide();
        if (!text.empty()) {
            label = words(this, text, size, ink);
        }
    }

    void press(bool) override {
        if (chosen && able) {
            chosen();
        }
    }

    // One that can't be used now stays in its place, faint.
    void set_able(bool now) {
        if (now != able) {
            able = now;
            set_opacity(able ? 1.0f : 0.5f);
        }
    }

protected:
    void notice() override {
        show(ring, noticed());
        show(around, has_focus);
        ring->set_border_color(has_focus ? white : Color{ 255, 255, 255, 130 });
    }
    std::string_view get_type_name() override { return "PageButton"; }

private:
    Element *ring = nullptr, *around = nullptr;
    bool able = true;
};

// Behind a popup: what is there gets no mouse, and a click closes the popup.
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
    std::string_view get_type_name() override { return "PageShade"; }
};
}
