// The Install Game / Mods screen (#863), which the lookout tower opens: a card for each of the three games with whether
// its ROM is in and a button to give it one, and under them the mods, with a switch for each, over the village. It is the
// Mods tab of the settings' menu. The ROMs are src/launcher.cpp's (roms.h). The mods are RecompFrontend's ModMenu's, which
// is in here too: it installs, scans and keeps their order, and a mod's Details show it in a popup, with what the mod says
// of itself and its own options.
//
//   icons/install_mods.svg  the pictures, drawn for this program: the title, the cards, the spheres, the buttons' face
//   icons/install_mods.png  the same, rendered at twice the size: what the program has in it
//
// A page in a browser has no mods folder and no recompiler to run a mod's code with: there the mods' half is left out, and
// the games have the screen.
//
// Everything is placed here, in dp (the window's height is 1080 of them, whatever its size). A narrower window has smaller
// cards, and the mods get the height that leaves.
#include "install_page.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "recompui/recompui.h"
#include "recompui/config.h"
#include "composites/ui_mod_menu.h"
#include "elements/ui_label.h"
#include "elements/ui_modal.h"
#include "librecomp/game.hpp"
#include "librecomp/mods.hpp"
#include "ultramodern/ultramodern.hpp"

#include "page_parts.h"
#include "roms.h"
#include "village.h"

#include "install_mods_bytes.h"

namespace {
    using namespace recompui;
    using namespace page_parts;
    using page_parts::Button; // not RecompFrontend's
    using combined_roms::Game;
    using combined_roms::GameCount;

#ifdef __EMSCRIPTEN__
    constexpr bool has_mods = false;
#else
    constexpr bool has_mods = true;
#endif

    // Where the pictures are in icons/install_mods.svg. Without the mods, the title is its first two words.
    constexpr Rect title_art = has_mods ? Rect{ 0, 0, 1152, 120 } : Rect{ 138, 0, 560, 120 };
    constexpr float card_width = 540.0f, card_height = 370.0f;
    constexpr std::array<Rect, GameCount> card_art{ { { 0, 130, card_width, card_height },
        { 550, 130, card_width, card_height }, { 1100, 130, card_width, card_height } } };
    constexpr float sphere_size = 160.0f;
    constexpr std::array<Rect, GameCount> sphere_art{ { { 0, 508, sphere_size, sphere_size },
        { 170, 508, sphere_size, sphere_size }, { 340, 508, sphere_size, sphere_size } } };
    constexpr Rect grey_sphere_art{ 510, 508, sphere_size, sphere_size };
    constexpr Rect ready_art{ 684, 510, 140, 48 }, no_rom_art{ 690, 568, 124, 38 };
    constexpr Rect mods_art{ 866, 508, 308, 72 };
    constexpr Rect rainbow_art{ 1210, 512, 380, 62 };
    constexpr Rect pad_art{ 700, 620, 48, 48 }, save_art{ 756, 620, 48, 48 }, folder_art{ 812, 620, 48, 48 },
        again_art{ 868, 620, 48, 48 };
    constexpr Rect star_art{ 868, 520, 42, 42 };
    constexpr Rect drop_art{ 0, 684, 720, 60 };

    // A part of the picture.
    const std::string art_name = "?/trinity/install_mods";
    class Cut : public Picture {
    public:
        Cut(ResourceId rid, Element* parent, Rect cut) : Picture(rid, parent, art_name, cut) {}
    };

    constexpr Color dark{ 58, 32, 0, 255 };
    constexpr Color gold_ink{ 255, 214, 74, 255 };
    constexpr Color soft{ 198, 210, 238, 255 };
    constexpr Two gold{ { 255, 222, 84, 255 }, { 240, 160, 16, 255 }, { 255, 244, 178, 255 } };
    constexpr Two navy{ { 16, 28, 70, 226 }, { 8, 15, 42, 232 }, { 122, 146, 190, 255 } };
    constexpr Two solid_navy{ { 22, 38, 92, 255 }, { 10, 18, 50, 255 }, { 122, 146, 190, 255 } };
    constexpr Two blue{ { 66, 132, 226, 255 }, { 30, 78, 172, 255 }, { 150, 196, 255, 255 } };
    constexpr Two green{ { 86, 208, 98, 255 }, { 22, 136, 52, 255 }, { 176, 246, 178, 255 } };
    constexpr Two grey{ { 104, 112, 136, 255 }, { 66, 73, 96, 255 }, { 148, 158, 186, 255 } };
    constexpr Two clear{ { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } };

    // From left to right, as a person reads them.
    constexpr std::array<Game, GameCount> games{ combined_roms::MP1, combined_roms::MP2, combined_roms::MP3 };

    // The folder the save files are in, in the system's file manager. It is made at the first save: here, if that is still
    // to come.
    void open_saves() {
        const std::filesystem::path folder = recomp::get_config_path() / "saves";
        std::error_code ec;
        std::filesystem::create_directories(folder, ec);
        const std::u8string path = folder.u8string();
        if (SDL_OpenURL(reinterpret_cast<const char*>(path.c_str())) != 0) {
            fprintf(stderr, "The save folder could not be opened: %s\n", SDL_GetError());
        }
    }

    // ---- a mod's switch

    bool is_on(const std::string& id) {
        return recomp::mods::is_mod_enabled(id) || recomp::mods::is_mod_auto_enabled(id);
    }

    // Why a mod's switch can't be used, or nothing where it can.
    std::string held(const recomp::mods::ModDetails& mod) {
        if (recomp::mods::is_mod_deprecated(mod.mod_id, mod.version)) {
            return "Outdated: see Details";
        }
        if (recomp::mods::is_mod_auto_enabled(mod.mod_id)) {
            return "Needed by another mod that is on";
        }
        if (ultramodern::is_game_started() && !mod.runtime_toggleable) {
            return "Can only be switched before the game starts";
        }
        return {};
    }

    class Switch : public Spot {
    public:
        const recomp::mods::ModDetails mod;
        std::function<void()> changed;

        Switch(ResourceId rid, Element* parent, const recomp::mods::ModDetails& mod) : Spot(rid, parent), mod(mod) {
            edge = painted(this, grey, 2.0f, height / 2.0f);
            label = words(this, "", 17.0f);
            label->set_position(Position::Absolute);
            label->set_top((height - 17.0f * 1.12f) / 2.0f);
            label->set_width(width - height);
            label->set_text_align(TextAlign::Center);
            knob = box(this);
            knob->set_background_color(white);
            ring = edge_on(this, 3.0f, height / 2.0f + 4.0f);
            ring->set_inset(-5.0f);
            ring->display_hide();
            refresh();
        }

        static constexpr float width = 88.0f, height = 36.0f;

        void press(bool) override {
            if (held(mod).empty()) {
                recomp::mods::enable_mod(mod.mod_id, !is_on(mod.mod_id));
                if (changed) {
                    changed(); // another mod may be on by this one now
                }
            }
        }

        void refresh() override {
            const bool on = is_on(mod.mod_id);
            paint(this, edge, on ? green : grey);
            label->set_text(on ? "On" : "Off");
            label->set_left(on ? 4.0f : height - 4.0f);
            place(knob, { on ? width - height + 5.0f : 5.0f, 5.0f, height - 10.0f, height - 10.0f });
            knob->set_border_radius((height - 10.0f) / 2.0f);
            set_opacity(held(mod).empty() ? 1.0f : 0.55f);
        }

    protected:
        void notice() override {
            show(ring, noticed());
            ring->set_border_color(has_focus ? white : Color{ 255, 255, 255, 130 });
        }
        std::string_view get_type_name() override { return "InstallSwitch"; }

    private:
        Element *edge = nullptr, *ring = nullptr, *knob = nullptr;
        Label* label = nullptr;
    };

    // ---- the screen

    constexpr float strip_height = 76.0f; // the menu's tabs, on every one of its screens
    constexpr float cards_top = has_mods ? 176.0f : 300.0f, cards_most = has_mods ? 350.0f : 440.0f;
    constexpr float panel_bottom = 962.0f, back_top = 976.0f;
    constexpr float row_height = 62.0f, row_gap = 6.0f;

    class Page;
    Page* page = nullptr;
    // As src/game_options.cpp has them: the menu opens on this screen, not a tab gone to, where the focus stays.
    std::atomic<bool> take_focus = false;
    std::atomic<unsigned> open_frames = 0;

    class Page : public Element {
        struct Card {
            Cut *back = nullptr, *sphere = nullptr, *word = nullptr;
            Button* button = nullptr;
            Label* label = nullptr;
            bool in = false;
        };
        struct ModRow {
            Element* line = nullptr;
            Element* names = nullptr;
            Label *name = nullptr, *under = nullptr;
            Switch* toggle = nullptr;
            Button* details = nullptr;
        };

    public:
        Page(ResourceId rid, Element* parent) : Element(rid, parent, Events(EventType::Update, EventType::Navigate)) {
            page = this;
            queue_picture(art_name, install_mods_bytes, sizeof(install_mods_bytes));
            set_position(Position::Absolute);
            set_inset(0.0f);

            TabbedModal* menu = config::get_config_modal();
            Element* behind = menu->set_full_window(true, false);
            village::behind(behind, 0);
            // Under the menu's tabs, whose words stand on the sky, as on Game Options.
            Element* strip = box(behind);
            strip->set_left(0.0f);
            strip->set_top(0.0f);
            strip->set_width(100.0f, Unit::Percent);
            strip->set_height(strip_height);
            strip->set_background_color(Color{ 8, 16, 44, 214 });
            menu->set_menu_action_callback(MenuAction::Back, [] { if (page) page->back(); });
            menu->set_menu_action_callback(MenuAction::Toggle, [] { if (page) page->back(); });

            make();
            refresh_games();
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
            show(shade, false);
            show(popup, false);
        }

    protected:
        void process_event(const Event& e) override {
            if (e.type == EventType::Update) {
                tick();
                queue_update();
            }
        }
        std::string_view get_type_name() override { return "InstallPage"; }

    private:
        // ---- what it is made of

        // A button's words with its icon before them, over a face that is a picture or the button's own.
        Label* face_words(Button* button, const Rect& icon, const std::string& text, float size, const Color& ink) {
            Element* face = row(button, 8.0f);
            face->set_position(Position::Relative); // over what is placed in the button
            face->set_pointer_events(PointerEvents::None);
            Cut* cut = get_current_context().create_element<Cut>(face, icon);
            cut->set_width(size * 1.5f);
            cut->set_height(size * 1.5f);
            return words(face, text, size, ink);
        }

        Button* rainbow(const Rect& icon, const std::string& text, std::function<void()> chosen) {
            ContextId context = get_current_context();
            Button* button = context.create_element<Button>(panel, clear, "", 22.0f, white);
            button->chosen = std::move(chosen);
            place(context.create_element<Cut>(button, rainbow_art), { 0, 0, button_width, button_height });
            face_words(button, icon, text, 22.0f, white);
            return button;
        }

        void make() {
            ContextId context = get_current_context();
            title = context.create_element<Cut>(this, title_art);
            for (size_t i = 0; i < cards.size(); i++) {
                Card& c = cards[i];
                c.back = context.create_element<Cut>(this, card_art[i]);
                c.sphere = context.create_element<Cut>(this, grey_sphere_art);
                c.word = context.create_element<Cut>(this, no_rom_art);
                c.button = context.create_element<Button>(this, gold, "", 21.0f, dark);
                c.label = face_words(c.button, pad_art, "Select ROM", 21.0f, dark);
                c.button->chosen = [] { combined_roms::ask(); };
            }
            status_box = box(this);
            status_box->set_display(Display::Flex);
            status_box->set_align_items(AlignItems::Center);
            status_box->set_justify_content(JustifyContent::Center);
            Element* status_ground = row(status_box, 0.0f);
            status_ground->set_max_width(100.0f, Unit::Percent);
            status_ground->set_padding(5.0f);
            status_ground->set_padding_left(20.0f);
            status_ground->set_padding_right(20.0f);
            status_ground->set_border_radius(18.0f);
            status_ground->set_background_color(Color{ 8, 15, 42, 200 });
            status = words(status_ground, "", 21.0f);
            status->set_white_space(WhiteSpace::Normal);
            status->set_text_align(TextAlign::Center);

            panel = context.create_element<Element>(this, 0, "div", false);
            painted(panel, navy, 3.0f, 18.0f);
            heading = context.create_element<Cut>(panel, mods_art);
            saves = rainbow(save_art, "Open Save Folder", open_saves);
            folder = rainbow(folder_art, "Open Mods Folder", [this] { mod_menu->open_folder(); });
            again = context.create_element<Button>(panel, blue, "", 20.0f, white);
            Cut* arrow = context.create_element<Cut>(again, again_art);
            arrow->set_position(Position::Relative);
            arrow->set_width(28.0f);
            arrow->set_height(28.0f);
            again->chosen = [this] {
                mod_menu->set_mods_dirty(true);
                mod_menu->queue_update();
            };

            none = box(panel);
            none->set_display(Display::Flex);
            none->set_flex_direction(FlexDirection::Column);
            none->set_align_items(AlignItems::Center);
            none->set_justify_content(JustifyContent::Center);
            none->set_gap(10.0f);
            words(none, "No Mods Installed", 28.0f, gold_ink);
            // The folder is read for .nrm and .rtz files only; a .zip is unpacked as it is dropped on the window.
            for (const char* line : { "Drop mod files (.zip, .nrm or .rtz) on this window to customize your game,",
                    "or put .nrm and .rtz files in the mods folder and press the round arrow." }) {
                words(none, line, 17.0f, soft);
            }
            Element* zone = context.create_element<Element>(none, 0, "div", false);
            zone->set_position(Position::Relative);
            zone->set_width(drop_art.w);
            zone->set_height(drop_art.h);
            zone->set_margin_top(4.0f);
            zone->set_flex_shrink(0.0f);
            zone->set_display(Display::Flex);
            zone->set_align_items(AlignItems::Center);
            zone->set_justify_content(JustifyContent::Center);
            place(context.create_element<Cut>(zone, drop_art), { 0, 0, drop_art.w, drop_art.h });
            words(zone, "Drop mod files here to add mods.", 17.0f, soft)->set_position(Position::Relative);

            // Its scroll bar is styled by this name (runtime-patches/controls.patch).
            list = context.create_element<Element>(panel, 0, "scrollpanel", false);
            list->set_display(Display::Block);
            list->set_overflow_x(Overflow::Hidden);
            list->set_overflow_y(Overflow::Auto);
            hint = words(panel, "Drop mod files here to add more.", 15.0f, soft);
            hint->set_text_align(TextAlign::Center);

            back_button = context.create_element<Button>(this, gold, "Back", 25.0f, dark);
            back_button->chosen = [this] { back(); };

            shade = context.create_element<Shade>(this);
            shade->set_background_color(Color{ 4, 8, 24, 170 });
            shade->chosen = [this] { close_popup(); };
            shade->display_hide();
            popup = context.create_element<Element>(this, 0, "div", false);
            painted(popup, solid_navy, 3.0f, 18.0f);
            popup_body = context.create_element<Element>(popup, 0, "div", false);
            popup_body->set_display(Display::Flex);
            popup_body->set_overflow(Overflow::Hidden);
            mod_menu = context.create_element<ModMenu>(popup_body);
            mod_menu->hide_footer();
            popup_close = context.create_element<Button>(popup, gold, "Close", 21.0f, dark);
            popup_close->chosen = [this] { close_popup(); };
            popup->display_hide();
            show(panel, has_mods);
        }

        void make_mods() {
            // The focus is on one of these, or on its way there: it goes to the same mod again, or to the button over them.
            std::string had;
            bool had_details = false, had_focus = false;
            for (const ModRow& r : mods) {
                const bool details = r.details->focused() || next_focus == r.details;
                if (details || r.toggle->focused() || next_focus == r.toggle) {
                    had = r.toggle->mod.mod_id;
                    had_details = details;
                    had_focus = true;
                }
            }
            if (had_focus) {
                next_focus = nullptr;
            }
            ContextId context = get_current_context();
            list->clear_children();
            mods.clear();
            for (const recomp::mods::ModDetails& mod : mod_menu->get_mods()) {
                ModRow r;
                r.line = context.create_element<Element>(list, 0, "div", false);
                r.line->set_position(Position::Relative);
                r.line->set_width(100.0f, Unit::Percent);
                r.line->set_height(row_height);
                r.line->set_margin_bottom(row_gap);
                r.line->set_border_radius(10.0f);
                r.line->set_background_color(Color{ 255, 255, 255, 24 });
                const Rect picture{ 8.0f, 7.0f, row_height - 14.0f, row_height - 14.0f };
                if (recomp::mods::get_mod_thumbnail(mod.mod_id).empty()) {
                    place(context.create_element<Cut>(r.line, star_art), picture);
                } else {
                    Image* thumbnail = context.create_element<Image>(r.line, ModMenu::get_thumbnail_src(mod.mod_id));
                    thumbnail->set_pointer_events(PointerEvents::None);
                    place(thumbnail, picture);
                }
                r.names = box(r.line);
                r.name = words(r.names, mod.display_name, 20.0f);
                r.under = words(r.names, "", 15.0f, soft);
                // Each cuts its own: what is placed by hand is no overflow of the box round it.
                r.name->set_overflow(Overflow::Hidden);
                r.under->set_overflow(Overflow::Hidden);
                r.details = context.create_element<Button>(r.line, blue, "Details", 16.0f, white);
                r.details->chosen = [this, id = mod.mod_id] { open_popup(id); };
                r.toggle = context.create_element<Switch>(r.line, mod);
                r.toggle->changed = [this] { refresh_mods(); };
                mods.push_back(r);
                if (had_focus && mod.mod_id == had) {
                    next_focus = had_details ? static_cast<Spot*>(r.details) : r.toggle;
                }
            }
            if (had_focus && next_focus == nullptr) {
                next_focus = saves;
            }
            show(none, mods.empty());
            show(list, !mods.empty());
            show(hint, !mods.empty() && !started);
            refresh_mods();
            if (mods.empty() && popup_open) {
                close_popup();
            }
        }

        void refresh_mods() {
            for (ModRow& r : mods) {
                r.toggle->refresh();
                const recomp::mods::ModDetails& mod = r.toggle->mod;
                std::string under = held(mod);
                if (under.empty()) {
                    under = "v" + mod.version.to_string();
                    for (size_t i = 0; i < mod.authors.size(); i++) {
                        under += (i == 0 ? " by " : ", ") + mod.authors[i];
                    }
                }
                r.under->set_text(under);
            }
        }

        void refresh_games() {
            started = ultramodern::is_game_started();
            combined_roms::Tone tone;
            const std::string text = combined_roms::status(tone);
            status->set_text(!started ? text : has_mods
                ? "ROMs and new mods are installed from the village, before the game starts."
                : "ROMs are picked in the village, before the game starts.");
            // A short one stays on its line: its box is as wide as its words, and at some window sizes a hair less.
            status->set_white_space(started || text.size() <= 40 ? WhiteSpace::Nowrap : WhiteSpace::Normal);
            status->set_font_size(text.size() > 100 ? 17.0f : 21.0f);
            status->set_line_height(text.size() > 100 ? 20.0f : 24.0f);
            status->set_color(started || tone == combined_roms::Tone::Good ? white
                : tone == combined_roms::Tone::Missing ? gold_ink : Color{ 255, 156, 146, 255 });
            for (size_t i = 0; i < cards.size(); i++) {
                Card& c = cards[i];
                c.in = combined_roms::is_in(games[i]);
                c.sphere->set_part(c.in ? sphere_art[i] : grey_sphere_art);
                c.word->set_part(c.in ? ready_art : no_rom_art);
                c.label->set_text(c.in ? "Change" : "Select ROM");
                c.button->set_able(!started);
            }
            show(hint, !mods.empty() && !started);
            again->set_able(!started);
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
            const float wide = std::min(width - 40.0f, has_mods ? 860.0f : 540.0f), high = wide * title_art.h / title_art.w;
            place(title, { mid - wide / 2.0f, 80.0f - top + (92.0f - high) / 2.0f, wide, high });

            const float gap = width >= 1700.0f ? 32.0f : 16.0f, margin = width >= 1700.0f ? 48.0f : 20.0f;
            const float s = std::min(cards_most / card_height, (width - 2.0f * margin - 2.0f * gap) / (3.0f * card_width));
            const float cw = card_width * s, ch = card_height * s;
            for (size_t i = 0; i < cards.size(); i++) {
                Card& c = cards[i];
                const float x = mid + (float(i) - 1.0f) * (cw + gap) - cw / 2.0f, y = cards_top - top;
                place(c.back, { x, y, cw, ch });
                const float ball = sphere_size * s, middle = y + 190.0f * s;
                place(c.sphere, { x + (cw - ball) / 2.0f, middle - ball / 2.0f, ball, ball });
                const Rect& word = c.in ? ready_art : no_rom_art;
                place(c.word, { x + (cw - word.w * s) / 2.0f, middle - word.h * s / 2.0f, word.w * s, word.h * s });
                const float bw = std::max(196.0f * s, 164.0f), bh = std::max(54.0f * s, 44.0f);
                place(c.button, { x + (cw - bw) / 2.0f, y + 341.0f * s - bh, bw, bh });
            }
            const float status_top = cards_top + ch + 8.0f;
            place(status_box, { 20.0f, status_top - top, width - 40.0f, 42.0f });

            // The mods, down to Back.
            const float panel_top = status_top + 50.0f, pw = std::min(width - 40.0f, 900.0f), ph = panel_bottom - panel_top;
            place(panel, { mid - pw / 2.0f, panel_top - top, pw, ph });
            place(heading, { (pw - mods_art.w * 0.8f) / 2.0f, 8.0f, mods_art.w * 0.8f, mods_art.h * 0.8f });
            const float buttons_top = 74.0f, side = 70.0f;
            const float shrink = std::min((pw - 2.0f * side - 24.0f) / (2.0f * button_width), 1.0f);
            const float bw = button_width * shrink;
            place(saves, { pw / 2.0f - 12.0f - bw, buttons_top, bw, button_height });
            place(folder, { pw / 2.0f + 12.0f, buttons_top, bw, button_height });
            place(again, { pw - 16.0f - 48.0f, buttons_top + (button_height - 48.0f) / 2.0f, 48.0f, 48.0f });
            const float rest = buttons_top + button_height + 14.0f;
            place(none, { 10.0f, rest - 4.0f, pw - 20.0f, ph - rest - 4.0f });
            place(hint, { 0.0f, ph - 27.0f, pw, 20.0f });
            const float lw = pw - 36.0f;
            place(list, { 18.0f, rest, lw, ph - rest - 34.0f });
            for (ModRow& r : mods) {
                const float inner = lw - 14.0f; // beside the scroll bar
                place(r.toggle, { inner - Switch::width - 10.0f, (row_height - Switch::height) / 2.0f, Switch::width, Switch::height });
                place(r.details, { inner - Switch::width - 24.0f - 104.0f, (row_height - 40.0f) / 2.0f, 104.0f, 40.0f });
                const float nw = inner - Switch::width - 24.0f - 104.0f - row_height - 18.0f;
                place(r.names, { row_height + 6.0f, 0.0f, nw, row_height });
                place(r.name, { 0.0f, 7.0f, nw, 24.0f });
                place(r.under, { 0.0f, 33.0f, nw, 20.0f });
            }
            place(back_button, { mid - 95.0f, back_top - top, 190.0f, 58.0f });

            place(shade, { -20.0f, -top - 20.0f, width + 40.0f, 1120.0f });
            const float popup_width = std::min(width - 40.0f, 1360.0f), popup_height = 800.0f;
            place(popup, { mid - popup_width / 2.0f, 150.0f - top, popup_width, popup_height });
            place(popup_body, { 14.0f, 14.0f, popup_width - 28.0f, popup_height - 100.0f });
            place(popup_close, { popup_width / 2.0f - 90.0f, popup_height - 70.0f, 180.0f, 54.0f });
        }

        // ---- what it does

        void back() {
            if (popup_open) {
                close_popup();
            } else {
                config::close();
            }
        }

        void open_popup(const std::string& id) {
            popup_open = true;
            popup_mod = id;
            show(shade, true);
            show(popup, true);
            popup_frames = 0;
        }

        void close_popup() {
            popup_open = false;
            show(shade, false);
            show(popup, false);
            refresh_mods();
            next_focus = saves;
            for (const ModRow& r : mods) {
                if (r.toggle->mod.mod_id == popup_mod) {
                    next_focus = r.details;
                }
            }
        }

        // What to use first: the first game that is not in, and otherwise the first button under them.
        Spot* first() {
            if (started) {
                return mods.empty() ? static_cast<Spot*>(back_button) : mods[0].toggle;
            }
            for (const Card& c : cards) {
                if (!c.in) {
                    return c.button;
                }
            }
            return has_mods ? saves : back_button;
        }

        void tick() {
            const float dp = get_dp_to_pixel_ratio();
            bool again_laid = std::abs(get_client_width() / dp - width) > 0.5f || std::abs(get_absolute_top() / dp - top) > 0.5f;
            frames++;
            combined_roms::take_waiting();
            if (games_revision != combined_roms::revision() || started != ultramodern::is_game_started()) {
                games_revision = combined_roms::revision();
                bool had_all = true, all = true;
                for (const Card& c : cards) {
                    had_all = had_all && c.in;
                }
                refresh_games();
                for (const Card& c : cards) {
                    all = all && c.in;
                }
                if (all && !had_all && frames > 1) {
                    next_focus = back_button; // nothing more to give it: on to the village
                }
                again_laid = true;
            }
            if (mods_revision != mod_menu->get_revision()) {
                mods_revision = mod_menu->get_revision();
                make_mods();
                again_laid = true;
            }
            if (again_laid) {
                layout();
            }
            // Another mod's switch, or its own options, may change these from the popup.
            if (frames % 10 == 0) {
                refresh_mods();
            }
            if (take_focus && config::get_config_modal()->is_open_now() && ++open_frames > 3) {
                take_focus = false;
                next_focus = first();
            } else if (next_focus != nullptr && !popup_open) {
                go_to(next_focus);
                next_focus = nullptr;
            }
            // Its list is laid out the frame after it is shown.
            if (popup_open && popup_frames < 3 && ++popup_frames == 3) {
                if (Element* entry = mod_menu->select_mod(popup_mod)) {
                    entry->focus();
                }
            }
        }

        // ---- the way through it

        bool handle_navigation_event(Rml::Event& event) override {
            if (popup_open) {
                return false; // the ModMenu's own way
            }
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

        static float middle_of(Spot* s) {
            return s->get_absolute_left() + s->get_client_width() / 2.0f;
        }

        void goes(int dx, int dy) {
            std::vector<std::vector<Spot*>> lines{ { cards[0].button, cards[1].button, cards[2].button } };
            if (has_mods) {
                lines.push_back({ saves, folder, again });
            }
            const size_t first_mod = lines.size();
            for (const ModRow& r : mods) {
                lines.push_back({ r.details, r.toggle });
            }
            const size_t last_mod = lines.size() - 1;
            lines.push_back({ back_button });
            const auto is_mod = [&](size_t line) { return line >= first_mod && line <= last_mod && !mods.empty(); };
            for (size_t l = 0; l < lines.size(); l++) {
                for (size_t i = 0; i < lines[l].size(); i++) {
                    if (!lines[l][i]->focused()) {
                        continue;
                    }
                    if (dx != 0) {
                        go_to(lines[l][size_t(std::clamp(int(i) + dx, 0, int(lines[l].size()) - 1))]);
                        return;
                    }
                    // Over the first line, and round from under the last.
                    if ((dy < 0 && l == 0) || (dy > 0 && l == lines.size() - 1)) {
                        config::get_config_modal()->get_active_tab()->focus();
                        return;
                    }
                    const size_t to = std::min(l + size_t(dy + 1) - 1, lines.size() - 1);
                    if (is_mod(to)) {
                        go_to(lines[to][is_mod(l) ? i : 1]); // on its switch, from elsewhere
                        return;
                    }
                    // The one nearest over or under it.
                    const float from = middle_of(lines[l][i]);
                    go_to(*std::min_element(lines[to].begin(), lines[to].end(), [&](Spot* a, Spot* b) {
                        return std::abs(middle_of(a) - from) < std::abs(middle_of(b) - from);
                    }));
                    return;
                }
            }
            go_to(first());
        }

        void go_to(Spot* s) {
            s->focus();
            Element* seen = s;
            for (const ModRow& r : mods) {
                if (s == r.details || s == r.toggle) {
                    seen = r.line; // all of its row
                }
            }
            seen->scroll_into_view(false);
        }

        static constexpr float button_width = 340.0f, button_height = 56.0f;

        float width = 0.0f, top = 0.0f;
        unsigned frames = 0;
        bool started = false; // a game runs: its ROMs and mods are taken
        unsigned games_revision = 0;
        uint32_t mods_revision = 0;
        Spot* next_focus = nullptr;

        Cut* title = nullptr;
        std::array<Card, GameCount> cards{};
        Element* status_box = nullptr;
        Label* status = nullptr;

        Element *panel = nullptr, *none = nullptr, *list = nullptr;
        Cut* heading = nullptr;
        Button *saves = nullptr, *folder = nullptr, *again = nullptr, *back_button = nullptr;
        Label* hint = nullptr;
        std::vector<ModRow> mods;

        Shade* shade = nullptr;
        Element *popup = nullptr, *popup_body = nullptr;
        ModMenu* mod_menu = nullptr;
        Button* popup_close = nullptr;
        bool popup_open = false;
        std::string popup_mod;
        int popup_frames = 0;
    };
}

void install_page::opening() {
    if (!config::get_config_modal()->is_open_now()) {
        take_focus = true;
        open_frames = 0;
    }
}

void combined_create_install_tab() {
    config::create_tab(
        has_mods ? "Install Game / Mods" : "Install Game",
        config::mods::id,
        [](ContextId context, Element* parent) { context.create_element<Page>(parent); },
        nullptr,
        [](TabCloseContext to) {
            if (page != nullptr) {
                page->leave();
            }
            if (to == TabCloseContext::ModalClose) {
                combined_roms::forget_last();
                take_focus = true;
                open_frames = 0;
            } else if (open_frames > 0 || !config::get_config_modal()->is_open_now()) {
                take_focus = false;
            } // else the menu opens: it leaves the tab it is on for that same tab
        });
    update_mod_list(false);
}
