// The launcher as a village (#856): seven places are its menu, each with a sign, and the one that is chosen lights up.
//
//   icons/village.jpg        the village without its signs, 16:9 in the middle (2688x1512) and forest half as wide
//                            again on both sides, for a window up to 32:9
//   icons/village_sky.jpg    the sky that goes on above it, down to a 4:3 window
//   icons/village_signs.png  the title and the signs, cut out: each at rest, with a soft edge that lies over the
//                            village without a seam, and lit
//   icons/village_new.png    the badge on Online Play's sign, while it is new: twelve pictures, a light sweeping over it
//   icons/village_motion.png what moves in it (#927), which the pictures above are without: the sun's rays, what stands
//                            before them (the stars, a cloud, the trees and the hills), the lights in the observatory's
//                            globe, unrolled, the ring before the globe, and two soft lights for the sparkles and bulbs
//
// The sun's rays turn all the time, and slowly. All else moves only while its place is the chosen one, and hardly shows:
// the sparkles round the well, the lights on the cottage and the globe by the observatory.
//
// The 16:9 middle is never stretched, and all of it is seen but its last rows, which fade into a haze and hang below the
// window. In a window wider than that it is as high as the window and the forest fills the sides (past 32:9 mirrored);
// in a narrower one it is as wide as the window, at its foot, with the sky above. The places are laid out from the
// middle's own pixels, so they stay on their buildings in any window.
//
// The places are the launcher's own options (recompui's GameOption), without their text and put over the buildings, so
// a pad, the keys and the mouse work as in every other menu. Only the way between them is this file's: Left and Right
// go through them from left to right, and Up and Down to what is above and below.
#include "village.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// stb_image, as the engine's launcher_background.cpp has it: RT64's copy, with static linkage.
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb/stb_image.h"

#include "base/ui_game_option.h"
#include "elements/ui_image.h"
#include "elements/ui_label.h"
#include "librecomp/game.hpp"
#include "recompinput/input_mapping.h"
#include "recompinput/players.h"
#include "recompinput/profiles.h"
#include "recompinput/promptfont.h"
#include "recompui/config.h"
#include "RmlUi/Core/ElementInstancer.h"
#include "RmlUi/Core/Factory.h"
#include "RmlUi/Core/Geometry.h"
#include "RmlUi/Core/Mesh.h"
#include "RmlUi/Core/RenderManager.h"
#include "RmlUi/Core/StyleSheetSpecification.h"
#include "RmlUi/Core/Texture.h"
#include "ultramodern/ultramodern.hpp"

#if __has_include("SDL.h")
#include "SDL.h"
#else
#include "SDL2/SDL.h"
#endif

#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/ui_ticker.h"

#include "village_bytes.h"
#include "village_motion_bytes.h"
#include "village_new_bytes.h"
#include "village_signs_bytes.h"
#include "village_sky_bytes.h"

void combined_online_tab_shown(); // src/launcher.cpp

namespace {
    using namespace recompui;
    using namespace village;

    // A name starting with '?' reaches RecompFrontend's queued images as it is.
    const std::string land_name = "?/trinity/village";
    const std::string sky_name = "?/trinity/village_sky";
    const std::string signs_name = "?/trinity/village_signs";
    const std::string new_name = "?/trinity/village_new";
    const std::string motion_name = "?/trinity/village_motion";

    constexpr float core_w = 2688.0f; // the village's 16:9 middle
    constexpr float core_h = 1512.0f;
    constexpr float seen_h = 1428.0f; // of it: the rows below are the haze
    constexpr float land_w = 5376.0f; // with the forest
    constexpr float sky_h = 504.0f;
    constexpr Color sky_top{ 16, 100, 230, 255 }; // above the sky's picture, in a window narrower than 4:3
    constexpr float bar_height = 58.0f;           // dp

    struct Rect {
        float x, y, w, h;
    };

    // Where a sign is in village_signs.png, and where it goes in the middle.
    struct Sign {
        Rect cut;
        float x, y;
    };

    constexpr Sign title{ { 2, 2, 1726, 289 }, 491, 83 };
    constexpr Sign news_badge{ { 1866, 664, 71, 69 }, 1082, 995 };

    // The badge on Online Play: its pictures, four in a row, and where its middle goes, over the observatory's dome.
    constexpr Rect new_cut{ 0, 0, 320, 200 };
    constexpr int new_pictures = 12;
    constexpr float new_x = 548.0f, new_y = 632.0f, new_scale = 0.62f;

    struct Spot {
        Sign rest, lit;
        Rect area; // of the middle, for the mouse
    };

    // What moves, in village_motion.png and in the middle.
    constexpr float motion_w = 1536.0f, motion_h = 1596.0f;
    constexpr Rect rays_cut{ 0, 0, 1024, 1024 };
    constexpr float sun_x = 1348.0f, sun_y = 222.0f, rays_reach = 760.0f;
    constexpr float rays_foot = 555.0f; // behind the hills everywhere
    constexpr Rect before_cut{ 0, 1032, 1520, 562 }; // the rays
    constexpr float before_x = 588.0f, before_y = 0.0f;
    constexpr Rect globe_cut{ 1026, 0, 384, 192 };
    constexpr float globe_x = 881.8f, globe_y = 834.8f, globe_r = 43.6f;
    constexpr Rect ring_cut{ 1026, 196, 132, 118 };
    constexpr float ring_x = 824.0f, ring_y = 776.0f;
    constexpr Rect soft_cut{ 1162, 196, 128, 128 }, star_cut{ 1292, 196, 128, 128 };

    constexpr float rays_speed = 1.25f; // degrees a second
    constexpr float globe_speed = 3.0f;

    // The sparkles round the well and the bulbs on the cottage that no letter of their signs covers.
    struct Sparkle {
        float x, y, r;
    };
    constexpr Sparkle sparkles[] = {
        { 1199, 423, 5 }, { 1219, 415, 4 }, { 1224, 444, 5 }, { 1276, 458, 13 }, { 1215, 472, 8 },
        { 1241, 469, 5 }, { 1343, 459, 6 }, { 1396, 457, 17 }, { 1455, 413, 10 }, { 1485, 445, 8 },
        { 1446, 456, 5 }, { 1534, 443, 7 }, { 1514, 477, 3 }, { 1526, 487, 3 }, { 1303, 492, 6 },
        { 1444, 493, 7 }, { 1465, 508, 14 }, { 1353, 499, 4 }, { 1397, 510, 12 }, { 1495, 503, 4 },
        { 1240, 506, 6 }, { 1340, 508, 6 }, { 1277, 513, 4 }, { 1202, 514, 2 }, { 1337, 525, 3 },
        { 1402, 649, 7 }, { 1381, 648, 6 }, { 1453, 649, 6 }, { 1286, 653, 5 }, { 1301, 653, 5 },
        { 1210, 653, 3 }, { 1221, 660, 6 }, { 1202, 662, 7 }, { 1261, 662, 8 }, { 1383, 662, 6 },
        { 1460, 660, 4 }, { 1249, 667, 4 }, { 1434, 671, 3 }, { 1473, 676, 9 }, { 1172, 686, 18 },
        { 1208, 673, 5 }, { 1487, 675, 5 }, { 1235, 675, 3 }, { 1218, 683, 8 }, { 1249, 683, 4 },
        { 1505, 704, 20 }, { 1198, 706, 3 }, { 1195, 728, 9 }, { 1478, 749, 4 }, { 1200, 769, 8 },
        { 1491, 769, 7 }, { 1207, 785, 5 }, { 1326, 647, 7 }, { 1344, 648, 6 }
    };
    constexpr struct {
        float x, y;
    } bulbs[] = {
        { 2036, 872 }, { 2065, 874 }, { 2117, 872 }, { 2178, 842 }, { 2209, 824 }, { 2242, 806 }, { 2243, 840 },
        { 2264, 829 }, { 2297, 856 }, { 2333, 880 }, { 2364, 899 }, { 2407, 907 }, { 2449, 916 }, { 2490, 922 },
        { 2529, 931 }, { 2570, 940 }
    };

    // In Place's order.
    constexpr Spot spots[PlaceCount] = {
        { { { 611, 664, 313, 123 }, 269, 955 }, { { 648, 295, 356, 166 }, 247, 933 }, { 81, 900, 613, 352 } },
        { { { 360, 664, 247, 134 }, 589, 668 }, { { 354, 295, 290, 177 }, 567, 646 }, { 449, 517, 495, 383 } },
        { { { 1551, 664, 311, 105 }, 801, 978 }, { { 2, 664, 354, 148 }, 779, 956 }, { 800, 905, 340, 311 } },
        { { { 346, 496, 694, 162 }, 996, 506 }, { { 1008, 295, 697, 165 }, 994, 504 }, { 990, 500, 700, 543 } },
        { { { 928, 664, 299, 123 }, 1218, 1200 }, { { 2, 496, 340, 164 }, 1197, 1179 }, { 1140, 1096, 650, 335 } },
#ifdef __EMSCRIPTEN__
        // A page has no mods: the sign without its second row, in the middle of where the two were.
        { { { 2, 816, 316, 117 }, 1714, 551 }, { { 322, 816, 359, 160 }, 1692, 529 }, { 1710, 412, 325, 440 } },
#else
        { { { 1231, 664, 316, 117 }, 1714, 533 }, { { 1044, 496, 359, 160 }, 1692, 511 }, { 1710, 412, 325, 440 } },
#endif
        { { { 1407, 496, 305, 154 }, 2086, 848 }, { { 2, 295, 348, 197 }, 2064, 826 }, { 2040, 663, 517, 600 } },
    };

    // Where Up and Down go from each place, the first of the two that is there; PlaceCount for nowhere.
    struct Ways {
        Place up[2], down[2];
    };
    constexpr Ways ways[PlaceCount] = {
        { { Online, Start }, { News, Exit } },               // Controls
        { { PlaceCount, PlaceCount }, { Controls, News } },  // Online
        { { Online, Start }, { Exit, PlaceCount } },         // News
        { { PlaceCount, PlaceCount }, { Exit, PlaceCount } }, // Start
        { { Start, PlaceCount }, { PlaceCount, PlaceCount } }, // Exit
        { { PlaceCount, PlaceCount }, { Options, Exit } },   // Tower
        { { Tower, Start }, { Exit, PlaceCount } },          // Options
    };

    void queue(const std::string& name, const char* data, size_t size) {
        int width = 0, height = 0;
        stbi_uc* rgba = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(data), int(size), &width, &height, nullptr, 4);
        if (rgba == nullptr) {
            return;
        }
        const char* bytes = reinterpret_cast<const char*>(rgba);
        queue_image_from_bytes_rgba32(name, std::vector<char>(bytes, bytes + size_t(width) * size_t(height) * 4),
            uint32_t(width), uint32_t(height));
        stbi_image_free(rgba);
    }

    void place(Element* e, float x, float y, float w, float h) {
        e->set_left(std::round(x), Unit::Px);
        e->set_top(std::round(y), Unit::Px);
        e->set_width(std::round(w), Unit::Px);
        e->set_height(std::round(h), Unit::Px);
    }

    void show(Element* e, bool shown) {
        if (shown) {
            e->display_show();
        } else {
            e->display_hide();
        }
    }

    // A part of one of the pictures.
    class Cut : public Image {
    public:
        Cut(ResourceId rid, Element* parent, std::string_view src, Rect cut) : Image(rid, parent, src) {
            take(cut);
            set_position(Position::Absolute);
            set_pointer_events(PointerEvents::None);
        }

        void take(Rect cut) {
            set_attribute("rect", std::to_string(cut.x) + " " + std::to_string(cut.y) + " " + std::to_string(cut.w) +
                " " + std::to_string(cut.h));
        }

    protected:
        std::string_view get_type_name() override { return "VillageCut"; }
    };

    // Where the village's middle is in a window, in its pixels.
    struct Frame {
        float x, y, scale;
    };

    Frame frame_of(float width, float height) {
        const float scale = std::min(width / core_w, height / seen_h);
        return { (width - core_w * scale) / 2.0f, height - seen_h * scale, scale };
    }

    // Triangles of village_motion.png over the whole of an element, made anew as they move. RmlUi's images are
    // rectangles on whole pixels, which can neither turn nor move this slowly.
    class Canvas : public Rml::Element {
    public:
        inline static Canvas* made = nullptr; // the last one, for the Painting that asked for it

        explicit Canvas(const Rml::String& tag) : Rml::Element(tag) { made = this; }

        Rml::Mesh& begin() {
            mesh.vertices.clear();
            mesh.indices.clear();
            dirty = true;
            return mesh;
        }

    protected:
        void OnRender() override {
            Rml::RenderManager* manager = GetRenderManager();
            if (manager == nullptr) {
                return;
            }
            if (!texture) {
                texture = manager->LoadTexture(motion_name);
            }
            if (dirty) {
                geometry = mesh ? manager->MakeGeometry(Rml::Mesh(mesh)) : Rml::Geometry();
                dirty = false;
            }
            if (geometry) {
                geometry.Render(GetAbsoluteOffset(Rml::BoxArea::Content).Round(), texture);
            }
        }

    private:
        Rml::Mesh mesh;
        Rml::Geometry geometry;
        Rml::Texture texture;
        bool dirty = false;
    };

    constexpr const char* canvas_tag = "trinity-canvas";

    // From the middle's pixels to a window's, exactly as its land is laid out there.
    struct Onto {
        float x = 0.0f, y = 0.0f, sx = 0.0f, sy = 0.0f;
        Rml::Vector2f operator()(float mx, float my) const { return { x + mx * sx, y + my * sy }; }
    };

    class Painting : public Element {
    public:
        Painting(ResourceId rid, Element* parent) : Element(rid, parent, 0, canvas_tag), canvas(Canvas::made) {
            set_position(Position::Absolute);
            set_inset(0.0f);
            set_pointer_events(PointerEvents::None);
        }

        void begin(const Onto& where) {
            onto = where;
            mesh = &canvas->begin();
        }

        // A corner: where it goes in the middle, and what is there in the picture.
        int corner(float x, float y, float u, float v, float alpha = 1.0f, Color color = { 255, 255, 255, 255 }) {
            const auto a = Rml::byte(std::clamp(alpha, 0.0f, 1.0f) * 255.0f + 0.5f);
            mesh->vertices.push_back({ onto(x, y), Rml::Colourb(color.r, color.g, color.b, a).ToPremultiplied(),
                { u / motion_w, v / motion_h } });
            return int(mesh->vertices.size()) - 1;
        }

        void triangle(int a, int b, int c) {
            mesh->indices.insert(mesh->indices.end(), { a, b, c });
        }

        void cut(const Rect& c, float x, float y, float w, float h, float alpha = 1.0f,
            Color color = { 255, 255, 255, 255 }) {
            const int a = corner(x, y, c.x, c.y, alpha, color);
            corner(x + w, y, c.x + c.w, c.y, alpha, color);
            corner(x + w, y + h, c.x + c.w, c.y + c.h, alpha, color);
            corner(x, y + h, c.x, c.y + c.h, alpha, color);
            triangle(a, a + 1, a + 2);
            triangle(a, a + 2, a + 3);
        }

        // A light around a point.
        void light(const Rect& c, float x, float y, float r, float alpha, Color color) {
            cut(c, x - r, y - r, r * 2.0f, r * 2.0f, alpha, color);
        }

    protected:
        std::string_view get_type_name() override { return "VillagePainting"; }

    private:
        Canvas* canvas;
        Rml::Mesh* mesh = nullptr;
        Onto onto;
    };

    constexpr float turn = 6.2831853f;

    // One clock for every copy of the village, so it goes on as it was behind a menu that opens over it.
    double seconds_open() {
        static const auto start = std::chrono::steady_clock::now();
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    }

    float globe_turned = 0.0f; // so far, in turns

    void paint_rays(Painting& p) {
        const float angle = float(std::fmod(seconds_open() * rays_speed / 360.0, 1.0)) * turn;
        constexpr int steps = 96;
        const float cu = rays_cut.x + rays_cut.w / 2.0f, cv = rays_cut.y + rays_cut.h / 2.0f;
        const int middle = p.corner(sun_x, sun_y, cu, cv);
        for (int i = 0; i < steps; i++) {
            const float a = turn * i / steps;
            const float down = std::sin(a);
            const float r = down > 0.0f ? std::min(rays_reach, (rays_foot - sun_y) / down) : rays_reach;
            const float reach = r / rays_reach * rays_cut.w / 2.0f;
            p.corner(sun_x + r * std::cos(a), sun_y + r * down, cu + reach * std::cos(a - angle),
                cv + reach * std::sin(a - angle));
            p.triangle(middle, middle + 1 + i, middle + 1 + (i + 1) % steps);
        }
        p.cut(before_cut, before_x, before_y, before_cut.w, before_cut.h);
    }

    // The lights in the globe, on a ball that turns about its ring's axis. The ball itself is the land's.
    void paint_globe(Painting& p) {
        struct Axis {
            float x, y, z; // right, up, and towards us
        };
        constexpr Axis up{ -0.2183f, 0.9454f, 0.2419f }, side{ 0.9744f, 0.2250f, 0.0f }, front{ 0.0544f, -0.2357f, 0.9703f };
        constexpr int across = 32, high = 16;
        std::array<int, (across + 1) * (high + 1)> at;
        std::array<float, (across + 1) * (high + 1)> z;
        for (int j = 0; j <= high; j++) {
            const float lat = turn * (0.25f - 0.5f * j / high);
            for (int i = 0; i <= across; i++) {
                const float lon = turn * (float(i) / across - 0.5f + globe_turned);
                const float u = std::sin(lat), s = std::cos(lat) * std::sin(lon), f = std::cos(lat) * std::cos(lon);
                const int n = j * (across + 1) + i;
                z[n] = u * up.z + s * side.z + f * front.z;
                at[n] = p.corner(globe_x + globe_r * (u * up.x + s * side.x + f * front.x),
                    globe_y - globe_r * (u * up.y + s * side.y + f * front.y), globe_cut.x + globe_cut.w * i / across,
                    globe_cut.y + globe_cut.h * j / high, (z[n] - 0.05f) / 0.3f);
            }
        }
        for (int j = 0; j < high; j++) {
            for (int i = 0; i < across; i++) {
                const int a = j * (across + 1) + i, b = a + 1, c = b + across + 1, d = c - 1;
                if (std::min({ z[a], z[b], z[c], z[d] }) > 0.0f) {
                    p.triangle(at[a], at[b], at[c]);
                    p.triangle(at[a], at[c], at[d]);
                }
            }
        }
        p.cut(ring_cut, ring_x, ring_y, ring_cut.w, ring_cut.h);
    }

    // The village without its signs, over the whole of an element.
    struct Scenery {
        Element* holder = nullptr;
        Image* land = nullptr;
        Image* sides[2] = {}; // the land mirrored, on its left and right
        Image* sky = nullptr;
        Painting* motion = nullptr; // the sun's rays and the globe
        Onto onto;
        float width = 0.0f, height = 0.0f;

        void make(ContextId context, Element* parent) {
            holder = context.create_element<Element>(parent, 0, "div", false);
            holder->set_position(Position::Absolute);
            holder->set_inset(0.0f);
            holder->set_overflow(Overflow::Hidden);
            holder->set_background_color(sky_top);
            holder->set_pointer_events(PointerEvents::None);
            sky = context.create_element<Cut>(holder, sky_name, Rect{ 0, 0, core_w, sky_h });
            for (Image*& side : sides) {
                side = context.create_element<Cut>(holder, land_name, Rect{ land_w, 0, -land_w, core_h });
            }
            land = context.create_element<Cut>(holder, land_name, Rect{ 0, 0, land_w, core_h });
            motion = context.create_element<Painting>(holder);
        }

        // Every frame. True when the window's size has changed.
        bool draw() {
            const bool changed = fit();
            if (width > 0.0f) {
                motion->begin(onto);
                paint_rays(*motion);
                paint_globe(*motion);
            }
            return changed;
        }

    private:
        bool fit() {
            const float w = holder->get_client_width(), h = holder->get_client_height();
            if (w <= 0.0f || h <= 0.0f || (w == width && h == height)) {
                return false;
            }
            width = w;
            height = h;
            const Frame f = frame_of(w, h);
            const float lw = land_w * f.scale, lh = core_h * f.scale, lx = (w - lw) / 2.0f;
            // One pixel under its neighbour, so no line shows between them.
            place(land, lx, f.y, lw, lh + 1.0f);
            onto.sx = std::round(lw) / land_w;
            onto.sy = std::round(lh + 1.0f) / core_h;
            onto.x = std::round(lx) + (land_w - core_w) / 2.0f * onto.sx;
            onto.y = std::round(f.y);
            place(sides[0], lx - lw + 1.0f, f.y, lw, lh + 1.0f);
            place(sides[1], lx + lw - 1.0f, f.y, lw, lh + 1.0f);
            const bool past = lw < w;
            show(sides[0], past);
            show(sides[1], past);
            const float sh = sky_h * f.scale;
            place(sky, f.x, f.y - sh + 1.0f, core_w * f.scale, sh);
            show(sky, f.y > 0.0f);
            return true;
        }
    };

    bool goes_to(NavDirection direction);
    void back();

    // The places' parent: takes the arrows and B, which reach it from the place that has the focus.
    class Hub : public Element {
    public:
        Hub(ResourceId rid, Element* parent) : Element(rid, parent, Events(EventType::Navigate, EventType::MenuAction)) {
            set_position(Position::Absolute);
            set_inset(0.0f);
        }

    protected:
        void process_event(const Event& e) override {
            if (e.type == EventType::MenuAction) {
                const MenuAction action = std::get<EventMenuAction>(e.variant).action;
                if (action == MenuAction::Back || action == MenuAction::Toggle) {
                    back();
                }
            }
        }
        std::string_view get_type_name() override { return "VillageHub"; }

    private:
        bool handle_navigation_event(Rml::Event& event) override {
            NavDirection direction;
            switch (event.GetParameter<int>("key_identifier", Rml::Input::KI_UNKNOWN)) {
                case Rml::Input::KI_LEFT: direction = NavDirection::Left; break;
                case Rml::Input::KI_RIGHT: direction = NavDirection::Right; break;
                case Rml::Input::KI_UP: direction = NavDirection::Up; break;
                case Rml::Input::KI_DOWN: direction = NavDirection::Down; break;
                default: return false;
            }
            event.StopPropagation();
            goes_to(direction);
            return true;
        }
    };

    // What the bar's prompts are drawn for.
    struct Buttons {
        bool pad = false;
        std::string way, accept, back, news; // the glyphs, in the prompts' font on a pad and words on the keys
        bool operator==(const Buttons&) const = default;
    };

    struct Village {
        LauncherMenu* menu = nullptr;
        GameOptionsMenu* options = nullptr;
        ContextId context = ContextId::null();
        Scenery scenery;
        Hub* hub = nullptr;
        Image* title = nullptr;
        Image* rest[PlaceCount] = {};
        Image* lit[PlaceCount] = {};
        Image* badge = nullptr;
        Painting* glints = nullptr; // on the sparkles and the bulbs
        float moving[PlaceCount] = {}; // how far what moves at a place has come in, 0 to 1
        GameOption* places[PlaceCount] = {};
        Label* offer = nullptr;
        Label* experimental = nullptr; // under Online's sign
        Cut* fresh = nullptr;          // the badge over it
        int fresh_picture = 0;
        std::function<void()> news;

        Element* bar = nullptr;
        Label* status = nullptr;
        Label* tick = nullptr;
        Element* prompts = nullptr;
        bool drawn = false; // the prompts, for `buttons`
        Buttons buttons;

        Place chosen = Start;
        Place left = Start; // the chosen one as the last frame had it, to come back to from another menu
        std::chrono::steady_clock::time_point since; // it was chosen
        bool all = true;       // every ROM is in
        std::chrono::steady_clock::time_point last; // the last frame
        std::chrono::steady_clock::time_point shown; // it came up, at the start or back from another menu

        Scenery config; // behind the settings' menus
    };

    Village& v() {
        static Village one;
        return one;
    }

    void choose(Place place) {
        if (v().chosen != place) {
            v().chosen = place;
            v().since = std::chrono::steady_clock::now();
        }
    }

    bool there(Place place) {
        return place != PlaceCount && v().places[place] != nullptr;
    }

    bool goes_to(NavDirection direction) {
        const Place from = v().chosen;
        if (direction == NavDirection::Left || direction == NavDirection::Right) {
            const int step = direction == NavDirection::Right ? 1 : PlaceCount - 1;
            int at = from;
            do {
                at = (at + step) % PlaceCount;
            } while (!there(Place(at)) && at != from);
            go(Place(at));
            return at != from;
        }
        for (Place to : direction == NavDirection::Up ? ways[from].up : ways[from].down) {
            if (there(to)) {
                go(to);
                return true;
            }
        }
        return false;
    }

    // B goes to the bridge out, where A leaves: one press too many in a menu does not end the program.
    void back() {
        go(Exit);
    }

    // The pad's button for something, as RecompFrontend's menus name it, empty when it has none.
    std::string pad_button(int profile, recompinput::GameInput input) {
        for (size_t i = 0; i < recompinput::num_bindings_per_input; i++) {
            const recompinput::InputField& field = recompinput::profiles::get_input_binding(profile, input, i);
            if (!field.is_empty()) {
                return field.to_string();
            }
        }
        return {};
    }

    int pad_profile() {
        using namespace recompinput;
        return players::is_single_player_mode() ? profiles::get_sp_controller_profile_index()
            : profiles::get_input_profile_for_player(0, InputDevice::Controller);
    }

    // What's New is a pad's Y: no default of the menus' buttons has it, while X is Back in the controls a player saved
    // before Back was B (default_controls.cpp). A player can still give Y one of their buttons.
    bool y_is_taken(int profile) {
        using recompinput::GameInput;
        const recompinput::InputField y = recompinput::InputField::controller_digital(SDL_CONTROLLER_BUTTON_Y);
        for (GameInput input : { GameInput::ACCEPT_MENU, GameInput::BACK_MENU, GameInput::TOGGLE_MENU }) {
            for (size_t i = 0; i < recompinput::num_bindings_per_input; i++) {
                if (recompinput::profiles::get_input_binding(profile, input, i) == y) {
                    return true;
                }
            }
        }
        return false;
    }

    Buttons buttons_now() {
        using recompinput::GameInput;
        const int profile = get_cont_active() ? pad_profile() : -1;
        if (profile < 0) {
            return { false, "\u2190 \u2192", "Enter", "Esc", "Y" };
        }
        return { true, PF_DPAD_LEFT_RIGHT, pad_button(profile, GameInput::ACCEPT_MENU),
            pad_button(profile, GameInput::BACK_MENU), y_is_taken(profile) ? std::string() : std::string(PF_GAMEPAD_Y) };
    }

    // Y since the last frame, on the keys or any pad. Taken from SDL as it is pressed, for RecompFrontend passes on only
    // the buttons its menus use, and a tap between two slow frames is no longer held when the next one looks. The key is the one marked Y, wherever the keyboard's layout has it.
    std::atomic<bool> y_key = false;
    std::atomic<bool> y_pad = false;

    int watch_y(void*, SDL_Event* event) {
        if (event->type == SDL_KEYDOWN && event->key.keysym.sym == SDLK_y && event->key.repeat == 0) {
            y_key = true;
        } else if (event->type == SDL_CONTROLLERBUTTONDOWN && event->cbutton.button == SDL_CONTROLLER_BUTTON_Y) {
            y_pad = true;
        }
        return 1;
    }

    bool y_pressed() {
        const bool key = y_key.exchange(false);
        const bool pad = y_pad.exchange(false);
        const int profile = pad ? pad_profile() : -1;
        return key || (pad && (profile < 0 || !y_is_taken(profile)));
    }

    // One of the bar's prompts: the button, then what it does. A pad's face buttons are the round ones of the village's
    // signs, in their colours; any other is its glyph, and a key is a key's cap.
    // RecompFrontend's Style has no setter for RmlUi's font effects, which the words in an element inherit.
    struct Edge : Style {
        explicit Edge(const char* effect) {
            Rml::PropertyDictionary properties;
            Rml::StyleSheetSpecification::ParsePropertyDeclaration(properties, "font-effect", effect);
            for (const auto& [id, property] : properties.GetProperties()) {
                set_property(id, property);
            }
        }
    };

    void edge(Element* words, Edge& style) {
        constexpr std::string_view name = "trinity_edge";
        words->add_style(&style, name);
        words->set_style_enabled(name, true);
    }

    void prompt(const std::string& button, const Color& color, const char* does) {
        Village& g = v();
        if (button.empty()) {
            return;
        }
        ContextId context = g.context;
        if (g.drawn) {
            Label* dot = context.create_element<Label>(g.prompts, std::string("\u2022"), theme::Typography::LabelSM);
            dot->set_color(Color{ 150, 170, 210, 255 });
        }
        g.drawn = true;
        Element* pair = context.create_element<Element>(g.prompts, 0, "div", false);
        pair->set_display(Display::Flex);
        pair->set_flex_direction(FlexDirection::Row);
        pair->set_align_items(AlignItems::Center);
        pair->set_gap(8.0f);
        pair->set_flex_shrink(0.0f);

        const char* letter = !g.buttons.pad ? nullptr : button == PF_GAMEPAD_A ? "A" : button == PF_GAMEPAD_B ? "B"
            : button == PF_GAMEPAD_X ? "X" : button == PF_GAMEPAD_Y ? "Y" : nullptr;
        if (letter == nullptr && g.buttons.pad) {
            Label* glyph = context.create_element<Label>(pair, button, theme::Typography::LabelMD);
            glyph->set_font_family("promptfont");
            glyph->set_font_style(FontStyle::Normal);
            glyph->set_font_weight(400);
            glyph->set_color(color);
        } else {
            Element* face = context.create_element<Element>(pair, 0, "div", false);
            face->set_display(Display::Flex);
            face->set_align_items(AlignItems::Center);
            face->set_justify_content(JustifyContent::Center);
            face->set_height(32.0f);
            face->set_min_width(32.0f);
            if (letter != nullptr) {
                face->set_width(32.0f);
                face->set_border_radius(16.0f);
                face->set_background_color(color);
                static Edge none("none"); // the letter has the disc behind it
                edge(face, none);
            } else {
                face->set_padding_left(10.0f);
                face->set_padding_right(10.0f);
                face->set_border_radius(6.0f);
                face->set_border_width(1.0f);
                face->set_border_color(color);
                face->set_background_color(Color{ 255, 255, 255, 28 });
            }
            Label* name = context.create_element<Label>(face, letter != nullptr ? std::string(letter) : button,
                theme::Typography::LabelXS);
            name->set_color(Color{ 255, 255, 255, 255 });
        }
        Label* words = context.create_element<Label>(pair, std::string(does), theme::Typography::LabelSM);
        words->set_color(Color{ 255, 255, 255, 255 });
        words->set_white_space(WhiteSpace::Nowrap);
    }

    void draw_prompts() {
        Village& g = v();
        const Buttons now = buttons_now();
        if (g.drawn && now == g.buttons) {
            return;
        }
        g.buttons = now;
        g.drawn = false;
        g.prompts->clear_children();
        prompt(now.way, Color{ 255, 205, 40, 255 }, "Select Location");
        prompt(now.accept, Color{ 46, 160, 67, 255 }, "Enter");
        if (there(Exit)) { // where it goes, and a page has none
            prompt(now.back, Color{ 205, 48, 48, 255 }, "Back");
        }
        prompt(now.news, Color{ 226, 146, 8, 255 }, "What's New");
        show(g.badge, !now.news.empty()); // beside the board's sign, only while the button opens it
        g.drawn = true;
    }

    void put(Image* image, const Sign& sign, const Frame& f) {
        place(image, f.x + sign.x * f.scale, f.y + sign.y * f.scale, sign.cut.w * f.scale, sign.cut.h * f.scale);
    }

    void lay_out() {
        Village& g = v();
        const Frame f = frame_of(g.scenery.width, g.scenery.height);
        put(g.title, title, f);
        put(g.badge, news_badge, f);
        for (int p = 0; p < PlaceCount; p++) {
            put(g.rest[p], spots[p].rest, f);
            put(g.lit[p], spots[p].lit, f);
            if (g.places[p] != nullptr) {
                const Rect& a = spots[p].area;
                place(g.places[p], f.x + a.x * f.scale, f.y + a.y * f.scale, a.w * f.scale, a.h * f.scale);
            }
        }
        // Over the board's sign, which ends the offer's plate.
        const Sign& board = spots[News].rest;
        g.offer->set_left(std::round(f.x + (board.x + board.cut.w / 2.0f) * f.scale), Unit::Px);
        g.offer->set_top(std::round(f.y + (board.y - 6.0f) * f.scale), Unit::Px);

        // Under Online's sign, lit or not, and as large as the signs are.
        const Rect& online = spots[Online].lit.cut;
        const float to_dp = f.scale / std::max(g.menu->get_dp_to_pixel_ratio(), 0.01f);
        g.experimental->set_left(std::round(f.x + (spots[Online].lit.x + online.w / 2.0f) * f.scale), Unit::Px);
        g.experimental->set_top(std::round(f.y + (spots[Online].lit.y + online.h - 4.0f) * f.scale), Unit::Px);
        g.experimental->set_font_size(30.0f * to_dp);
        g.experimental->set_padding(8.0f * to_dp);
        const float w = new_cut.w * new_scale, h = new_cut.h * new_scale;
        place(g.fresh, f.x + (new_x - w / 2.0f) * f.scale, f.y + (new_y - h / 2.0f) * f.scale, w * f.scale, h * f.scale);

        // The bar is in dp, which follow the window's height: in the middle where the ROMs' words leave room, else at
        // the right, and all of it smaller in a window narrower than 4:3.
        const float dp = g.menu->get_dp_to_pixel_ratio();
        const float width = g.scenery.width / (dp > 0.0f ? dp : 1.0f);
        const float small = std::min(1.0f, width / 1440.0f);
        if (width >= 1800.0f) {
            g.prompts->unset_right();
            g.prompts->set_left(50.0f, Unit::Percent);
            g.prompts->set_translate_2D(-50.0f, 0.0f, Unit::Percent);
            g.prompts->set_scale_2D(1.0f, 1.0f);
        } else {
            g.prompts->unset_left();
            g.prompts->set_right(24.0f * small - g.prompts->get_client_width() / dp * (1.0f - small) / 2.0f);
            g.prompts->set_translate_2D(0.0f, 0.0f, Unit::Percent);
            g.prompts->set_scale_2D(small, small);
        }
        g.status->set_font_size(20.0f * small);
        g.tick->set_font_size(20.0f * small);
    }

    void draw_signs() {
        Village& g = v();
        using seconds = std::chrono::duration<float>;
        const float t = seconds(std::chrono::steady_clock::now() - g.since).count();
        for (int p = 0; p < PlaceCount; p++) {
            const bool on = there(Place(p)) && p == g.chosen;
            // Start waits in the dark for the ROMs.
            const bool dark = p == Start && !g.all;
            show(g.lit[p], on || dark);
            if (dark) {
                g.lit[p]->set_image_color(on ? Color{ 200, 200, 210, 255 } : Color{ 118, 118, 132, 255 });
            } else if (p == Start) {
                g.lit[p]->set_image_color(Color{ 255, 255, 255, 255 });
            }
            // It comes forward as it is chosen, and then breathes.
            const float in = std::min(t / 0.12f, 1.0f);
            const float scale = on ? 1.0f + 0.045f * in * (2.0f - in) + 0.012f * std::sin(t * 3.0f) * in : 1.0f;
            g.lit[p]->set_scale_2D(scale, scale);
        }
    }

    // What moves only at the place that is chosen comes in and goes out softly, and leaves the picture as it was.
    void draw_motion(float passed) {
        Village& g = v();
        const auto come = [&](Place p, bool on) {
            float& in = g.moving[p];
            in = std::clamp(in + (on ? passed : -passed) / 1.2f, 0.0f, 1.0f);
            return in * in * (3.0f - 2.0f * in);
        };
        const auto chosen = [&](Place p) { return there(p) && g.chosen == p; };
        const float well = come(Start, chosen(Start) && g.all);
        const float lights = come(Options, chosen(Options));
        const float globe = come(Online, chosen(Online));
        globe_turned = std::fmod(globe_turned + passed * globe * globe_speed / 360.0f, 1.0f);

        const double now = seconds_open();
        const auto wave = [&](float seconds, float offset) { // -1 to 1
            return std::sin(float(std::fmod(now / seconds + offset, 1.0)) * turn);
        };
        g.glints->begin(g.scenery.onto);
        if (well > 0.0f) {
            int i = 0;
            for (const Sparkle& s : sparkles) {
                // Each in its own time, and never two neighbours together.
                const float glow = 0.5f + 0.5f * wave(6.5f + 0.7f * (i * 3 % 5), 0.382f * i);
                g.glints->light(star_cut, s.x + 0.5f, s.y + 0.5f, 8.0f + s.r * 1.9f, 0.55f * well * glow, Color{ 255, 250, 205, 255 });
                i++;
            }
        }
        if (lights > 0.0f) {
            int i = 0;
            for (const auto& b : bulbs) {
                // Every other one brightens as the ones between them dim.
                const float bright = wave(9.0f, 0.5f * (i % 2) + 0.04f * i) * lights;
                if (bright > 0.0f) {
                    g.glints->light(soft_cut, b.x + 0.5f, b.y + 0.5f, 26.0f, 0.6f * bright, Color{ 255, 226, 130, 255 });
                } else {
                    g.glints->light(soft_cut, b.x + 0.5f, b.y + 0.5f, 14.0f, -0.5f * bright, Color{ 120, 66, 14, 255 });
                }
                i++;
            }
        }
    }

    // Every few seconds the badge jumps up and a light sweeps over it.
    void draw_fresh() {
        Village& g = v();
        static const auto start = std::chrono::steady_clock::now();
        const float t = std::fmod(std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count(), 2.4f);
        const int picture = std::min(int(t / 0.07f), new_pictures) % new_pictures;
        if (picture != g.fresh_picture) {
            g.fresh_picture = picture;
            g.fresh->take({ new_cut.w * (picture % 4), new_cut.h * (picture / 4), new_cut.w, new_cut.h });
        }
        const float jump = t < 0.84f ? std::sin(t / 0.84f * 3.14159f) : 0.0f;
        const float scale = 1.0f + 0.14f * jump + 0.015f * std::sin(t / 2.4f * 6.28318f * 2.0f);
        g.fresh->set_scale_2D(scale, scale);
    }

    // The settings' menus are made after the launcher, so their village is put in once they are there.
    void behind_the_settings() {
        Village& g = v();
        if (g.config.holder != nullptr) {
            return;
        }
        ContextId context = config::get_config_context_id();
        ContextId previous = try_close_current_context();
        const bool opened = context.open_if_not_already();
        Element* root = context.create_element<Element>(context.get_root_element(), 0, "div", false);
        root->set_position(Position::Absolute);
        root->set_inset(0.0f);
        root->set_pointer_events(PointerEvents::None);
        // Under the menu, which was there first.
        struct Under : Style {
            Under() {
                Rml::PropertyDictionary properties;
                Rml::StyleSheetSpecification::ParsePropertyDeclaration(properties, "z-index", "-1");
                for (const auto& [id, property] : properties.GetProperties()) {
                    set_property(id, property);
                }
            }
        };
        static Under under;
        root->add_style(&under, "village_under");
        root->set_style_enabled("village_under", true);
        g.config.make(context, root);
        auto* ticker = context.create_element<mp_netplay_menu::Ticker>(root);
        ticker->tick = [root] {
            // In a game the menu stands over the game.
            const bool out = !ultramodern::is_game_started();
            show(root, out);
            combined_online_tab_shown();
            if (out) {
                v().config.draw();
            }
        };
        ticker->queue_update();
        if (opened) {
            context.close();
        }
        if (previous != ContextId::null()) {
            previous.open();
        }
    }
}

void village::build(LauncherMenu* menu, GameOptionsMenu* options) {
    Village& g = v();
    g.menu = menu;
    g.options = options;
    g.context = get_current_context();
    queue(land_name, reinterpret_cast<const char*>(village_bytes), sizeof(village_bytes));
    queue(sky_name, reinterpret_cast<const char*>(village_sky_bytes), sizeof(village_sky_bytes));
    queue(signs_name, reinterpret_cast<const char*>(village_signs_bytes), sizeof(village_signs_bytes));
    queue(new_name, reinterpret_cast<const char*>(village_new_bytes), sizeof(village_new_bytes));
    queue(motion_name, reinterpret_cast<const char*>(village_motion_bytes), sizeof(village_motion_bytes));
    static Rml::ElementInstancerGeneric<Canvas> canvases;
    Rml::Factory::RegisterElementInstancer(canvas_tag, &canvases);

    SDL_AddEventWatch(watch_y, nullptr);

    menu->remove_default_title();
    g.scenery.make(g.context, menu->get_background_wrapper());

    // The options' own list is a column in the window's middle: here it is the whole window, and what is in it is put
    // where it belongs. Still the options' element, so it goes and comes back with them (the Mods' game modes).
    menu->get_menu_container()->set_inset(0.0f);
    options->unset_bottom();
    options->unset_transform();
    options->set_top(0.0f);
    options->set_left(0.0f);
    options->set_width(100.0f, Unit::Percent);
    options->set_height(100.0f, Unit::Percent);
    g.hub = g.context.create_element<Hub>(options);
    g.title = g.context.create_element<Cut>(g.hub, signs_name, ::title.cut);
    for (int p = 0; p < PlaceCount; p++) {
        g.rest[p] = g.context.create_element<Cut>(g.hub, signs_name, spots[p].rest.cut);
        g.rest[p]->display_hide();
    }
}

void village::add(Place place, GameOption* option) {
    Village& g = v();
    g.places[place] = option;
    option->set_parent(g.hub);
    option->get_label()->set_display(Display::None);
    option->set_position(Position::Absolute);
    option->set_padding(0.0f);
    // The sign's light says it is chosen, not the option's own plate.
    option->set_event_callback([place](const Event& e) {
        if (e.type == EventType::Focus) {
            if (std::get<EventFocus>(e.variant).active) {
                choose(place);
            }
            return true;
        }
        if (e.type == EventType::Hover) {
            if (std::get<EventHover>(e.variant).active && get_cursor_visible()) {
                choose(place);
            }
            return true;
        }
        return e.type == EventType::Update;
    });
    g.rest[place]->display_show();
}

void village::finish(std::function<void()> news) {
    Village& g = v();
    ContextId context = g.context;
    g.news = std::move(news);
    g.since = std::chrono::steady_clock::now();
    for (int p = 0; p < PlaceCount; p++) {
        g.lit[p] = context.create_element<Cut>(g.hub, signs_name, spots[p].lit.cut);
        g.lit[p]->display_hide();
    }
    g.glints = context.create_element<Painting>(g.hub);
    g.badge = context.create_element<Cut>(g.hub, signs_name, news_badge.cut);

    g.offer = context.create_element<Label>(g.hub, std::string(), theme::Typography::LabelXS);
    g.offer->set_position(Position::Absolute);
    g.offer->set_translate_2D(-50.0f, -100.0f, Unit::Percent);
    g.offer->set_pointer_events(PointerEvents::None);
    g.offer->set_white_space(WhiteSpace::Nowrap);
    g.offer->set_padding(8.0f);
    g.offer->set_border_radius(8.0f);
    g.offer->set_border_width(2.0f);
    g.offer->set_border_color(Color{ 255, 255, 255, 255 });
    g.offer->set_background_color(Color{ 24, 78, 200, 255 });
    g.offer->set_color(Color{ 255, 255, 255, 255 });
    g.offer->display_hide();

    // Online play says Experimental until it is well tested, as its own screen does.
    g.experimental = context.create_element<Label>(g.hub, std::string("EXPERIMENTAL"), theme::Typography::LabelXS);
    g.experimental->set_position(Position::Absolute);
    g.experimental->set_translate_2D(-50.0f, 0.0f, Unit::Percent);
    g.experimental->set_pointer_events(PointerEvents::None);
    g.experimental->set_white_space(WhiteSpace::Nowrap);
    g.experimental->set_border_radius(8.0f);
    g.experimental->set_border_width(2.0f);
    g.experimental->set_border_color(Color{ 255, 255, 255, 255 });
    g.experimental->set_background_color(Color{ 208, 28, 40, 255 });
    g.experimental->set_color(Color{ 255, 255, 255, 255 });
    show(g.experimental, there(Online));
    // And that it is new. This badge goes in a later release, when it no longer is.
    g.fresh = context.create_element<Cut>(g.hub, new_name, new_cut);
    show(g.fresh, there(Online));

    g.bar = context.create_element<Element>(g.options, 0, "div", false);
    g.bar->set_position(Position::Absolute);
    g.bar->set_left(0.0f);
    g.bar->set_bottom(0.0f);
    g.bar->set_width(100.0f, Unit::Percent);
    g.bar->set_height(bar_height);
    outlined(g.bar);

    Element* left = context.create_element<Element>(g.bar, 0, "div", false);
    g.prompts = context.create_element<Element>(g.bar, 0, "div", false);
    for (Element* row : { left, g.prompts }) {
        row->set_position(Position::Absolute);
        row->set_top(0.0f);
        row->set_height(100.0f, Unit::Percent);
        row->set_display(Display::Flex);
        row->set_flex_direction(FlexDirection::Row);
        row->set_align_items(AlignItems::Center);
    }
    left->set_left(24.0f);
    left->set_gap(8.0f);
    g.prompts->set_gap(16.0f);
    g.status = context.create_element<Label>(left, std::string(), theme::Typography::LabelSM);
    g.status->set_white_space(WhiteSpace::Nowrap);
    g.tick = context.create_element<Label>(left, std::string("\u2714"), theme::Typography::LabelSM);
    g.tick->set_color(Color{ 70, 215, 90, 255 });
    draw_prompts();
}

void village::behind_settings() {
    behind_the_settings();
}

void village::tick() {
    Village& g = v();
    const bool resized = g.scenery.draw();
    const bool pad = g.buttons.pad;
    const std::string news = g.buttons.news;
    draw_prompts();
    // The frame after, too: the prompts' width is known once they are laid out.
    static int again = 0;
    again = resized || pad != g.buttons.pad || news != g.buttons.news ? 3 : again;
    if (again > 0) {
        again--;
        lay_out();
    }

    const auto now = std::chrono::steady_clock::now();
    const float passed = std::min(std::chrono::duration<float>(now - g.last).count(), 0.1f);
    const bool fresh = now - g.last > std::chrono::milliseconds(250); // back from another menu
    g.last = now;
    // The launcher shows itself again on the place it started with, not on the one that was left.
    if (fresh) {
        g.shown = now;
        choose(g.left);
    }
    const bool away = g.options->get_display() == Display::None;
    // The lit place has the focus, always: RecompFrontend drops it as the mouse moves, and a pad's next press would then
    // only find one again, the first place in the list. This also gives it back after the Mods' game modes.
    if (!away && !is_prompt_open() && there(g.chosen) &&
        g.context.get_focused_element() != g.places[g.chosen]) {
        g.places[g.chosen]->focus();
    }
    draw_signs();
    draw_fresh();
    draw_motion(passed);

    // Asked every frame: a press from while another menu was open is dropped, not kept.
    const bool y = y_pressed();
    if (y && !fresh && !away && !is_prompt_open() && g.news) {
        choose(News);
        g.left = News;
        g.news();
        return;
    }
    g.left = g.chosen;
}

bool village::settled() {
    // As long as a double-click. A click can also come before the first frame back.
    const auto now = std::chrono::steady_clock::now();
    return now - v().last < std::chrono::milliseconds(250) && now - v().shown > std::chrono::milliseconds(500);
}

void village::go(Place place) {
    if (there(place)) {
        choose(place);
        v().left = place;
        v().places[place]->focus();
    }
}

void village::first(Place place) {
    Village& g = v();
    if (there(place)) {
        g.chosen = g.left = place;
        g.context.set_autofocus_element(g.places[place]);
    }
}

void village::ready(int games, int of) {
    Village& g = v();
    g.all = games == of;
    const std::string version = "v" + recomp::get_project_version().to_string() + " \u2022 ";
    g.status->set_text(version + (g.all ? "All Games Ready"
        : "Missing ROMs (" + std::to_string(games) + "/" + std::to_string(of) + " Ready)"));
    g.status->set_color(g.all ? Color{ 255, 255, 255, 255 } : Color{ 255, 205, 40, 255 });
    show(g.tick, g.all);
}

void village::offer(const std::string& text) {
    v().offer->set_text(text);
    v().offer->display_show();
}

void village::outlined(Element* words) {
    static Edge outline("outline(2dp #081024d8)");
    edge(words, outline);
}

void village::behind(Element* parent, int dim) {
    ContextId context = get_current_context();
    auto scenery = std::make_shared<Scenery>(); // as long as the ticker below, which goes with the parent
    scenery->make(context, parent);
    Element* shade = context.create_element<Element>(scenery->holder, 0, "div", false);
    shade->set_position(Position::Absolute);
    shade->set_inset(0.0f);
    shade->set_background_color(Color{ 6, 12, 34, uint8_t(dim) });
    auto* ticker = context.create_element<mp_netplay_menu::Ticker>(scenery->holder);
    ticker->tick = [scenery] { scenery->draw(); };
    ticker->queue_update();
}
