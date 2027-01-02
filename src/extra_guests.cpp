#include "extra_guests.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <thread>

#include "flat_icons.h"
#include "extra_parts.h"
#include "../lib/mario-party-3-recomp/src/game/model_file.h"
#include "models.h"

namespace {
    using extra_guests::Bytes;

    struct Look {
        mp3_extra::Body body;
        std::vector<mp3::Joint> joints;
        Bytes blinks, speaks, head, tiny_head, box;
        extra_guests::Icon icon;
    };
    std::vector<Look> looks;

    // MP2's Mario has his joints as MP3's does; MP1's has his legs first.
    const mp3::Build MP1_MARIO{ .body = 0, .head = 1, .right_arm = { 8, 9 }, .left_arm = { 11, 12 },
        .right_leg = { 2, 3, 4 }, .left_leg = { 5, 6, 7 }, .hook = 10 };

    // A model's names (its STRG chunk: a u16 count, a byte the length of each, the names one after another).
    std::vector<std::string> names_of(const Bytes& model) {
        const auto u32 = [&](size_t at) {
            return (uint32_t)model[at] << 24 | model[at + 1] << 16 | model[at + 2] << 8 | model[at + 3];
        };
        std::vector<std::string> names;
        for (size_t at = 12; at + 8 <= model.size();) {
            const size_t size = u32(at + 4), end = at + 8 + size;
            if (end > model.size()) {
                break;
            }
            if (std::equal(&model[at], &model[at] + 4, "STRG") && size >= 2) {
                const size_t count = (size_t)model[at + 8] << 8 | model[at + 9];
                size_t name = at + 10 + count;
                for (size_t i = 0; i < count && at + 10 + i < end; i++) {
                    const size_t length = model[at + 10 + i];
                    if (name + length > end) {
                        break;
                    }
                    names.emplace_back((const char*)&model[name], length);
                    name += length;
                }
                break;
            }
            at = end + (size & 1);
        }
        return names;
    }

    void put16(Bytes& b, uint32_t v) {
        b.push_back((uint8_t)(v >> 8));
        b.push_back((uint8_t)v);
    }
    void put32(Bytes& b, uint32_t v) {
        put16(b, v >> 16);
        put16(b, v);
    }
    void put_float(Bytes& b, float f) {
        uint32_t v;
        memcpy(&v, &f, 4);
        put32(b, v);
    }
    void set32(Bytes& b, size_t at, uint32_t v) {
        for (int i = 0; i < 4; i++) {
            b[at + i] = (uint8_t)(v >> (24 - 8 * i));
        }
    }
    float float_at(std::span<const uint8_t> b, size_t at) {
        const uint32_t v = mp3::get32(b, at);
        float f;
        memcpy(&f, &v, 4);
        return f;
    }

    // A movement: for a joint (its place in the model's joints) and one of the three axes of its place, turn or scale,
    // what it is at some times. A key's slope is the same on both its sides, as a model's own movement has it.
    struct Key { uint32_t at; float value, before, after; };
    struct Track { uint32_t joint; uint8_t kind, axis; std::vector<Key> keys; };
    struct Movement { uint32_t frames = 0; std::vector<Track> tracks; };
    constexpr uint8_t MOVE = 0x17, SCALE = 0x1B, TURN = 0x4C;

    // The numbers of a model's joints, in their order.
    std::vector<uint32_t> joint_numbers(std::span<const uint8_t> model) {
        const std::span<const uint8_t> objects = mp3::chunk(model, "OBJ1");
        std::vector<uint32_t> numbers;
        for (uint32_t i = 0, at = 5; i < mp3::get16(objects, 0) && at + 4 <= objects.size(); i++) {
            if (mp3::get8(objects, at + 1) == mp3::JOINT) {
                numbers.push_back(mp3::get16(objects, at + 2));
            }
            at += 2 + mp3::get8(objects, at);
        }
        return numbers;
    }

    // A model's own movement. MTN1, one a joint: the joint's number, a byte how many tracks, how many frames (u16), then
    // the tracks: a size (u16, of what is after it), 0x0D, the kind, the frames (u32), the axis (from 'E'), 0x2354 and a
    // byte how many keys, each a time (u16), a value and the slopes before and after it (floats).
    Movement own_movement(std::span<const uint8_t> model) {
        const std::vector<uint32_t> numbers = joint_numbers(model);
        Movement m;
        for (const mp3::Chunk& c : mp3::chunks(model, "MTN1")) {
            const std::span<const uint8_t> b = model.subspan(c.at, c.size);
            const auto joint = std::find(numbers.begin(), numbers.end(), mp3::get16(b, 0));
            if (joint == numbers.end()) {
                return {};
            }
            m.frames = mp3::get16(b, 3);
            size_t at = 5;
            for (uint32_t t = 0; t < mp3::get8(b, 2); t++) {
                Track track{ (uint32_t)(joint - numbers.begin()), (uint8_t)mp3::get8(b, at + 3),
                    (uint8_t)mp3::get8(b, at + 8), {} };
                const uint32_t size = mp3::get16(b, at), keys = mp3::get8(b, at + 11);
                if (size != 10 + 14 * keys || at + 2 + size > b.size()) {
                    return {};
                }
                for (uint32_t k = 0; k < keys; k++) {
                    const size_t key = at + 12 + 14 * k;
                    track.keys.push_back({ mp3::get16(b, key), float_at(b, key + 2), float_at(b, key + 6),
                        float_at(b, key + 10) });
                }
                m.tracks.push_back(std::move(track));
                at += 2 + size;
            }
        }
        return m;
    }

    // A movement as a file of its own (MTNX, which mp3::retarget takes and gives), and back.
    Bytes movement_file(const Movement& m) {
        const uint32_t count = (uint32_t)m.tracks.size();
        Bytes times, values, tracks, kinds(count, 0x0D);
        for (const Track& t : m.tracks) {
            tracks.insert(tracks.end(), { t.kind, t.axis, 0x23, 0 });
            put32(tracks, m.frames);
            put16(tracks, 0x8000 | t.joint);
            put16(tracks, (uint32_t)times.size() / 2);
            put16(tracks, (uint32_t)values.size() / 4);
            put16(tracks, (uint32_t)t.keys.size());
            for (size_t k = 0; k < t.keys.size(); k++) {
                put16(times, t.keys[k].at);
                put_float(values, t.keys[k].value);
                put_float(values, t.keys[k].after);
                put_float(values, k + 1 < t.keys.size() ? t.keys[k + 1].before : 0);
            }
        }
        Bytes file{ 'M', 'T', 'N', 'X', 0, 0, 0, 0 };
        put16(file, count);
        put16(file, m.frames);
        file.resize(24 + 4 * count);
        auto add = [&](const Bytes& part, size_t to) {
            file.resize((file.size() + 3) & ~(size_t)3);
            set32(file, to, (uint32_t)file.size());
            file.insert(file.end(), part.begin(), part.end());
        };
        add(kinds, 12);
        add(times, 16);
        add(values, 20);
        file.resize((file.size() + 3) & ~(size_t)3);
        for (uint32_t i = 0; i < count; i++) {
            set32(file, 24 + 4 * i, (uint32_t)file.size() + 16 * i);
        }
        file.insert(file.end(), tracks.begin(), tracks.end());
        set32(file, 4, (uint32_t)file.size());
        return file;
    }
    Movement movement_of(std::span<const uint8_t> file) {
        Movement m{ mp3::get16(file, 10), {} };
        const size_t times = mp3::get32(file, 16), values = mp3::get32(file, 20);
        for (uint32_t i = 0; i < mp3::get16(file, 8); i++) {
            const size_t at = mp3::get32(file, 24 + 4 * i);
            Track track{ mp3::get16(file, at + 8) & 0x7FFF, (uint8_t)mp3::get8(file, at), (uint8_t)mp3::get8(file, at + 1), {} };
            const uint32_t time = mp3::get16(file, at + 10), value = mp3::get16(file, at + 12);
            float before = 0;
            for (uint32_t k = 0; k < mp3::get16(file, at + 14); k++) {
                const size_t v = values + 4 * ((size_t)value + 3 * k);
                track.keys.push_back({ mp3::get16(file, times + 2 * (time + k)), float_at(file, v), before,
                    float_at(file, v + 4) });
                before = float_at(file, v + 8);
            }
            if (track.keys.size() == 1 && m.frames > 1) { // a model's own movement has two at the least
                track.keys.push_back(track.keys[0]);
                track.keys[1].at = m.frames - 1;
            }
            m.tracks.push_back(std::move(track));
        }
        return m;
    }

    // A model with a movement as its own, in the place of the one it has.
    Bytes with_movement(std::span<const uint8_t> model, const Movement& m) {
        const std::vector<uint32_t> numbers = joint_numbers(model);
        std::map<uint32_t, std::vector<const Track*>> joints;
        for (const Track& t : m.tracks) {
            if (t.joint >= numbers.size() || t.keys.empty() || t.keys.size() > 0xFF) {
                return {};
            }
            joints[t.joint].push_back(&t);
        }
        Bytes own;
        for (const auto& [joint, tracks] : joints) {
            Bytes b;
            put16(b, numbers[joint]);
            b.push_back((uint8_t)tracks.size());
            put16(b, m.frames);
            for (const Track* t : tracks) {
                put16(b, 10 + 14 * (uint32_t)t->keys.size());
                b.insert(b.end(), { 0x0D, t->kind });
                put32(b, m.frames);
                b.insert(b.end(), { t->axis, 0x23, 0x54, (uint8_t)t->keys.size() });
                for (const Key& k : t->keys) {
                    put16(b, k.at);
                    put_float(b, k.value);
                    put_float(b, k.before);
                    put_float(b, k.after);
                }
            }
            own.insert(own.end(), { 'M', 'T', 'N', '1' });
            put32(own, (uint32_t)b.size());
            own.insert(own.end(), b.begin(), b.end());
            own.resize((own.size() + 1) & ~(size_t)1);
        }
        Bytes out(model.begin(), model.begin() + mp3::MODEL_HEADER);
        for (const mp3::Chunk& c : mp3::chunks(model, "")) {
            const uint8_t* const start = &model[c.at - 8];
            if (memcmp(start, "MTN1", 4) == 0) {
                continue;
            }
            if (memcmp(start, "STRG", 4) == 0) {
                out.insert(out.end(), own.begin(), own.end());
            }
            out.insert(out.end(), start, std::min(start + 8 + c.size + (c.size & 1), model.data() + model.size()));
        }
        set32(out, 4, (uint32_t)out.size() - 8);
        return out;
    }

    // `p`, of any size, as an icon of SIDE a side in at most `most` colours: the average of what each pixel covers, and
    // the two nearest colours made one, weighed by the fewer of their pixels, till they are so few.
    extra_guests::Icon icon_of(const mp3::Picture& p, size_t most) {
        constexpr int SIDE = 32;
        struct Colour { double r, g, b; int n; std::vector<int> at; };
        std::vector<Colour> colours;
        for (int i = 0; i < SIDE * SIDE; i++) {
            const int x0 = i % SIDE * p.w / SIDE, x1 = (i % SIDE + 1) * p.w / SIDE;
            const int y0 = i / SIDE * p.h / SIDE, y1 = (i / SIDE + 1) * p.h / SIDE;
            double sum[4]{};
            for (int y = y0; y < y1; y++) {
                for (int x = x0; x < x1; x++) {
                    const uint32_t c = p.rgba[(size_t)y * p.w + x], a = c & 0xFF;
                    sum[0] += (double)(c >> 24) * a;
                    sum[1] += (double)(c >> 16 & 0xFF) * a;
                    sum[2] += (double)(c >> 8 & 0xFF) * a;
                    sum[3] += a;
                }
            }
            if (sum[3] < 128.0 * (x1 - x0) * (y1 - y0) || sum[3] == 0) {
                continue;
            }
            colours.push_back({ sum[0] / sum[3], sum[1] / sum[3], sum[2] / sum[3], 1, { i } });
        }
        while (colours.size() > most) {
            size_t a = 0, b = 1;
            double best = -1;
            for (size_t i = 0; i < colours.size(); i++) {
                for (size_t j = i + 1; j < colours.size(); j++) {
                    const Colour &c = colours[i], &d = colours[j];
                    const double apart = ((c.r - d.r) * (c.r - d.r) + (c.g - d.g) * (c.g - d.g) + (c.b - d.b) * (c.b - d.b))
                        * std::min(c.n, d.n);
                    if (best < 0 || apart < best) {
                        best = apart;
                        a = i;
                        b = j;
                    }
                }
            }
            Colour& c = colours[a];
            const Colour& d = colours[b];
            const int n = c.n + d.n;
            c.r = (c.r * c.n + d.r * d.n) / n;
            c.g = (c.g * c.n + d.g * d.n) / n;
            c.b = (c.b * c.n + d.b * d.n) / n;
            c.n = n;
            c.at.insert(c.at.end(), d.at.begin(), d.at.end());
            colours.erase(colours.begin() + b);
        }
        extra_guests::Icon icon{ { 0 }, Bytes(SIDE * SIDE, 0) };
        for (const Colour& c : colours) {
            auto five = [](double v) { return (uint16_t)std::clamp(std::lround(v * 31 / 255), 0L, 31L); };
            for (int i : c.at) {
                icon.pixels[i] = (uint8_t)icon.colours.size();
            }
            icon.colours.push_back(five(c.r) << 11 | five(c.g) << 6 | five(c.b) << 1 | 1);
        }
        return icon;
    }

    // A joint that isn't moved is as the movement's own model has it, which is not how the one it is made over from does.
    void complete(Movement& movement, const std::vector<mp3::Joint>& start) {
        for (uint32_t j = 0; j < start.size(); j++) {
            for (uint8_t kind : { MOVE, TURN }) {
                for (int axis = 0; axis < 3; axis++) {
                    if (std::none_of(movement.tracks.begin(), movement.tracks.end(),
                            [&](const Track& t) { return t.joint == j && t.kind == kind && t.axis == 'E' + axis; })) {
                        const float value = kind == MOVE ? start[j].move[axis] : start[j].turn[axis];
                        movement.tracks.push_back({ j, kind, (uint8_t)('E' + axis), { { 0, value, 0, 0 } } });
                    }
                }
            }
        }
    }

    // The movement `moving` has in it, made over for the look (extra_guests::moving_model). Empty if it can't be.
    Bytes own_made_over(extra_guests::Game game, const Bytes& standing, const Bytes& moving, int look) {
        const std::vector<mp3::Joint> from = mp3::read_joints(standing), start = mp3::read_joints(moving);
        Movement movement = own_movement(moving);
        if (looks.empty() || from.empty() || from.size() != start.size() || movement.tracks.empty()) {
            return {};
        }
        complete(movement, start);
        const Look& l = looks[look];
        return mp3::retarget(movement_file(movement), from,
            game == extra_guests::Game::MP1 ? MP1_MARIO : mp3_extra::mario_build(), l.joints, l.body.build);
    }

    // The model standing still with its joints as `joints` are, of as many; without a movement of its own.
    Bytes standing_as(const Bytes& model, const std::vector<mp3::Joint>& joints) {
        Bytes out = with_movement(model, {});
        const std::vector<mp3::Chunk> objects = mp3::chunks(out, "OBJ1");
        size_t next = 0;
        for (size_t i = 0, at = objects.empty() ? out.size() : objects[0].at + 4; at + 7 < out.size() && next < joints.size()
            && i < mp3::get16(out, objects[0].at); i++) {
            if (mp3::get8(out, at + 2) == mp3::JOINT) {
                const size_t place = at + 7 + 2 * mp3::get16(out, at + 5);
                if (place + 36 > out.size()) {
                    return {};
                }
                const mp3::Joint& joint = joints[next++];
                for (const auto& [to, of] : { std::pair{ 0, &joint.move }, { 12, &joint.turn }, { 24, &joint.scale } }) {
                    for (int axis = 0; axis < 3; axis++) {
                        uint32_t v;
                        memcpy(&v, &(*of)[axis], 4);
                        set32(out, place + to + 4 * axis, v);
                    }
                }
            }
            at += 2 + mp3::get16(out, at);
        }
        return next == joints.size() ? out : Bytes{};
    }

    // Which joints of a piece of Mario are what, by where they are: a minigame names them as it likes. The first is the
    // body; of those on it the one in the middle is the head, the others are arms, or legs where they are below.
    mp3::Build parts_of(const std::vector<mp3::Joint>& joints) {
        mp3::Build build;
        for (int i = 1; i < (int)joints.size(); i++) {
            if (joints[i].parent != 0) {
                continue;
            }
            const std::array<float, 3>& at = joints[i].move;
            if (std::abs(at[0]) < 2) {
                build.head = i;
                continue;
            }
            std::vector<int>& limb = at[1] > 0 ? at[0] < 0 ? build.right_arm : build.left_arm
                : at[0] < 0 ? build.right_leg : build.left_leg;
            limb = { i };
            for (int j = i + 1; j < (int)joints.size(); j++) {
                if (joints[j].parent == limb.back()) {
                    limb.push_back(j);
                }
            }
        }
        return build;
    }

    // How high the lowest and the highest point of a model standing as `joints` are, its first joint at the ground and of
    // its own size.
    std::pair<float, float> reach(std::vector<mp3::Joint> joints) {
        joints[0].move = {};
        const std::vector<mp3::Placed> places = mp3::place(joints);
        float low = 1e9f, high = -1e9f;
        for (size_t i = 0; i < joints.size(); i++) {
            for (const std::array<float, 3>& p : joints[i].points) {
                const auto& t = places[i].turn;
                const float y = p[0] * t[0][1] + p[1] * t[1][1] + p[2] * t[2][1] + places[i].at[1];
                low = std::min(low, y);
                high = std::max(high, y);
            }
        }
        return { low, high };
    }

    // MP2's movements in a barrel (0x82 to 0x85: Sneak 'n' Snore's, which its explanation shows too): the body is half as
    // big, to be inside, and the head and the feet that stick out and the hook the barrel hangs on are as big as ever.
    // mp3::retarget leaves scales, and keeps the hook in the hand: the barrel would hang beside them.
    bool in_barrel(const Movement& m, const mp3::Build& his) {
        auto scaled = [&](int joint) {
            return std::any_of(m.tracks.begin(), m.tracks.end(),
                [&](const Track& t) { return (int)t.joint == joint && t.kind == SCALE; });
        };
        return scaled(his.body) && scaled(his.head) && scaled(his.hook) && scaled(his.right_leg.back())
            && scaled(his.left_leg.back());
    }

    // How low and how high the points of a joint are from it, turned so.
    std::pair<float, float> span_of(mp3::Joint joint, const std::array<float, 3>& turn) {
        joint.parent = -1;
        joint.turn = turn;
        return reach({ joint });
    }

    // One of them made over: the head and the feet go as his do, the chin at the rim and the soles at the ground where his
    // are, and the barrel is around the body as his is. The arms and the rest of the body are still. The head is `head_size`
    // of its own.
    Bytes barrel_movement(Movement m, const std::vector<mp3::Joint>& from, const mp3::Build& his,
        const std::vector<mp3::Joint>& to, const mp3::Build& theirs, float head_size) {
        if (theirs.head < 0 || theirs.hook < 0 || theirs.right_leg.empty() || theirs.left_leg.empty()
                || theirs.right_arm.empty() || to[theirs.head].parent != theirs.body
                || to[theirs.right_leg.back()].parent != theirs.body || to[theirs.left_leg.back()].parent != theirs.body) {
            return {};
        }
        complete(m, from);
        // Where his joints are on his body at the start. Between it and them nothing turns, nor is scaled; so theirs, on the
        // body itself, turn as his do.
        std::vector<mp3::Joint> start = mp3::moved(movement_file(m), from, 0);
        start[his.body].move = start[his.body].turn = {};
        const std::vector<mp3::Placed> at = mp3::place(start);
        auto first = [&](int joint, uint8_t kind, int axis) {
            for (const Track& t : m.tracks) {
                if ((int)t.joint == joint && t.kind == kind && t.axis == 'E' + axis) {
                    return t.keys[0].value;
                }
            }
            return 1.0f;
        };
        auto value_near = [&](int joint, uint8_t kind, int axis, uint32_t time) { // of the last key till then
            float value = first(joint, kind, axis);
            for (const Track& t : m.tracks) {
                for (const Key& k : t.keys) {
                    if ((int)t.joint == joint && t.kind == kind && t.axis == 'E' + axis && k.at <= time) {
                        value = k.value;
                    }
                }
            }
            return value;
        };

        std::vector<mp3::Joint> still = to; // what isn't moved below
        Movement out{ m.frames, {} };
        auto follow = [&](int joint, int source, float size, float hidden_size, float sunk) {
            const float rest = first(source, MOVE, 1);
            const float low = std::min(rest, value_near(source, MOVE, 1, m.frames));
            const float his_low = span_of(from[source], start[source].turn).first;
            const float their_low = span_of(to[joint], start[source].turn).first;
            auto size_at = [&](uint32_t time) { // smaller the deeper it is in the barrel
                const float down = rest - low < 20 ? 0
                    : std::clamp((rest - value_near(source, MOVE, 1, time)) / (rest - low), 0.0f, 1.0f);
                return size + (hidden_size - size) * down;
            };
            for (Track t : m.tracks) {
                if ((int)t.joint != source) {
                    continue;
                }
                const int axis = t.axis - 'E';
                const float by = t.kind != MOVE || source == his.body ? 0 : at[source].at[axis] - t.keys[0].value;
                for (Key& k : t.keys) {
                    const float times = t.kind == SCALE ? size_at(k.at) : 1;
                    const float up = t.kind != MOVE || axis != 1 || source == his.body ? 0 // their lowest point where his is
                        : value_near(source, SCALE, 1, k.at) * (his_low - size_at(k.at) * (their_low + sunk));
                    k.value = k.value * times + by + up;
                    k.before *= times;
                    k.after *= times;
                }
                t.joint = (uint32_t)joint;
                out.tracks.push_back(std::move(t));
            }
        };
        // The barrel is 90 wide and 80 high, and a head in it is 0.7 as big (Mario's movement).
        const auto [chin, top] = span_of(to[theirs.head], {});
        float wide = 0;
        for (const std::array<float, 3>& p : to[theirs.head].points) {
            wide = std::max(wide, 2 * std::abs(p[0]));
        }
        const float hidden = std::min({ head_size, 75 / (0.7f * wide), 50 / (0.7f * (top - chin)) });
        // A head higher than his is a bit deeper in it, and so is a chin that ends in a point, up to where it is wide: the
        // opening shows beneath them.
        const auto [his_chin, his_top] = span_of(from[his.head], {});
        float point = top;
        for (const std::array<float, 3>& p : to[theirs.head].points) {
            if (std::abs(p[0]) * head_size >= 9) {
                point = std::min(point, p[1]);
            }
        }
        const float sunk = std::max(0.0f, (top - chin) - (his_top - his_chin) / head_size) * 0.2f + point - chin;
        follow(theirs.body, his.body, 1, 1, 0);
        follow(theirs.head, his.head, head_size, hidden, sunk);
        follow(theirs.right_leg.back(), his.right_leg.back(), 1, 1, 0);
        follow(theirs.left_leg.back(), his.left_leg.back(), 1, 1, 0);

        // The arms small, so no hand comes through the barrel, and the hook out of its hand.
        constexpr float ARMS = 0.4f;
        std::array<float, 3> hand{};
        float size = 1;
        for (const std::vector<int>* arm : { &theirs.left_arm, &theirs.right_arm }) {
            hand = {};
            for (size_t i = 0; i < arm->size(); i++) {
                mp3::Joint& joint = still[(*arm)[i]];
                joint.turn = {};
                for (int axis = 0; axis < 3; axis++) {
                    hand[axis] += joint.move[axis] * (i == 0 ? 1 : ARMS);
                }
            }
            for (int axis = 0; axis < 3 && !arm->empty(); axis++) {
                out.tracks.push_back({ (uint32_t)arm->front(), SCALE, (uint8_t)('E' + axis), { { 0, ARMS, 0, 0 } } });
            }
            size = ARMS;
        }
        mp3::Joint& hook = still[theirs.hook];
        for (int axis = 0; axis < 3; axis++) {
            hook.move[axis] = (at[his.hook].at[axis] - hand[axis]) / size;
            hook.turn[axis] = first(his.hook, TURN, axis);
            out.tracks.push_back({ (uint32_t)theirs.hook, SCALE, (uint8_t)('E' + axis),
                { { 0, first(his.hook, SCALE, axis) / size, 0, 0 } } });
        }
        complete(out, still);
        return movement_file(out);
    }
}

namespace {
    // Baby Bowser's model with his head closed at the neck. His shell covers the neck, so the model has it open: a head
    // on its own, on a minigame's seat or car, showed its empty inside from behind. The neck is the largest of the open
    // edges of the head's mesh; a fan of triangles over it, facing out, takes his skin from the mesh's first face, which
    // is nothing but skin. The model as it is if it is not as expected.
    Bytes with_closed_neck(const Bytes& model, const std::string& head) {
        using Point = std::array<int16_t, 3>;
        const std::span<const uint8_t> objects = mp3::chunk(model, "OBJ1"), faces = mp3::chunk(model, "FAC1");
        const std::span<const uint8_t> points = mp3::chunk(model, "VTX1");
        const std::vector<std::string> names = names_of(model);
        const std::vector<uint32_t> starts = mp3::faces_of(faces);
        uint32_t first = 0, count = 0;
        for (uint32_t i = 0, at = 4; i < mp3::get16(objects, 0) && at + 10 <= objects.size(); i++) {
            const uint32_t name = mp3::get16(objects, at + 3);
            if (mp3::get8(objects, at + 2) == mp3::MESH && name < names.size() && names[name] == head) {
                first = mp3::get16(objects, at + 6), count = mp3::get16(objects, at + 8);
                break;
            }
            at += 2 + mp3::get16(objects, at);
        }
        if (count == 0 || first + count > starts.size() || mp3::get8(faces, starts[first]) != mp3::TRIANGLE) {
            return model;
        }
        auto point = [&](size_t corner) {
            Point p;
            for (int a = 0; a < 3; a++) {
                p[a] = (int16_t)mp3::get16(points, 8 + 9 * mp3::get16(faces, corner) + 2 * a);
            }
            return p;
        };
        // Each edge as its face goes round it, by where its ends are, and the corner it starts at. One no other face has
        // the other way is open.
        std::map<std::pair<Point, Point>, size_t> edges;
        for (uint32_t i = first; i < first + count; i++) {
            const uint32_t corners = mp3::corners_of(mp3::get8(faces, starts[i]));
            for (uint32_t c = 0; c < corners; c++) {
                const size_t a = starts[i] + 1 + mp3::CORNER * c, b = starts[i] + 1 + mp3::CORNER * ((c + 1) % corners);
                edges[{ point(a), point(b) }] = a;
            }
        }
        std::map<Point, std::pair<Point, size_t>> open;
        for (const auto& [edge, corner] : edges) {
            if (edge.first != edge.second && !edges.count({ edge.second, edge.first })) {
                open[edge.first] = { edge.second, corner };
            }
        }
        std::vector<size_t> neck; // the corners round it
        double largest = 0;
        while (!open.empty()) {
            const Point start = open.begin()->first;
            std::vector<size_t> loop;
            std::array<double, 3> area{};
            Point p = start;
            for (auto next = open.find(p); next != open.end(); next = open.find(p)) {
                const Point q = next->second.first;
                loop.push_back(next->second.second);
                for (int a = 0; a < 3; a++) {
                    area[a] += (double)p[(a + 1) % 3] * q[(a + 2) % 3] - (double)p[(a + 2) % 3] * q[(a + 1) % 3];
                }
                open.erase(next);
                p = q;
            }
            const double size = area[0] * area[0] + area[1] * area[1] + area[2] * area[2];
            if (p == start && loop.size() >= 3 && size > largest) {
                largest = size, neck = loop;
            }
        }
        if (neck.empty()) {
            return model;
        }
        const size_t skin = starts[first], after = first + 1 < starts.size() ? starts[first + 1] : faces.size();
        std::array<float, 2> spot{};
        for (int c = 0; c < 3; c++) {
            for (int a = 0; a < 2; a++) {
                spot[a] += float_at(faces, skin + 1 + mp3::CORNER * c + 4 + 4 * a) / 3;
            }
        }
        Bytes lid;
        const uint32_t added = (uint32_t)neck.size() - 2;
        for (uint32_t i = 0; i < added; i++) {
            lid.push_back(mp3::TRIANGLE);
            for (const size_t corner : { neck[0], neck[i + 2], neck[i + 1] }) { // against the edges of the faces it meets
                lid.insert(lid.end(), faces.begin() + corner, faces.begin() + corner + 4);
                put_float(lid, spot[0]);
                put_float(lid, spot[1]);
            }
            lid.insert(lid.end(), faces.begin() + skin + 1 + 3 * mp3::CORNER, faces.begin() + after); // its material and texture
        }
        Bytes new_faces(faces.begin(), faces.end()), new_objects(objects.begin(), objects.end());
        new_faces.insert(new_faces.begin() + after, lid.begin(), lid.end());
        auto add = [&](Bytes& b, size_t at) {
            const uint32_t v = mp3::get16(b, at) + added;
            b[at] = (uint8_t)(v >> 8), b[at + 1] = (uint8_t)v;
        };
        add(new_faces, 0);
        for (uint32_t i = 0, at = 4; i < mp3::get16(objects, 0) && at + 10 <= objects.size(); i++) {
            if (mp3::get8(objects, at + 2) == mp3::MESH && mp3::get16(objects, at + 8) > 0) {
                if (mp3::get16(objects, at + 6) == first) {
                    add(new_objects, at + 8);
                } else if (mp3::get16(objects, at + 6) > first) {
                    add(new_objects, at + 6);
                }
            }
            at += 2 + mp3::get16(objects, at);
        }
        Bytes out(model.begin(), model.begin() + mp3::MODEL_HEADER);
        for (const mp3::Chunk& c : mp3::chunks(model, "")) {
            const bool is_faces = model.data() + c.at == faces.data(), is_objects = model.data() + c.at == objects.data();
            const std::span<const uint8_t> bytes = is_faces ? std::span<const uint8_t>(new_faces)
                : is_objects ? std::span<const uint8_t>(new_objects) : std::span(model).subspan(c.at, c.size);
            out.insert(out.end(), model.begin() + c.at - 8, model.begin() + c.at - 4);
            put32(out, (uint32_t)bytes.size());
            out.insert(out.end(), bytes.begin(), bytes.end());
            out.resize(out.size() + (bytes.size() & 1));
        }
        set32(out, 4, (uint32_t)(out.size() - 8));
        return out;
    }
}

namespace extra_guests {
    void take(std::span<const uint8_t> mp3_rom) {
        if (!looks.empty()) {
            return;
        }
        looks.resize(LOOKS);
        for (int i = 0; i < LOOKS; i++) {
            Look& look = looks[i];
            look.body = mp3_extra::body(mp3_rom, i);
            if (body_of(i) == 1) {
                look.body.model = with_closed_neck(look.body.model, mp3::mesh_name(look.body.model, look.body.build.head));
            }
            look.joints = mp3::read_joints(look.body.model);
            look.blinks = mp3_extra::face(mp3_rom, i, false);
            look.speaks = mp3_extra::face(mp3_rom, i, true);
            // MP3's pictures of one it is played as (Mario, 0) with it in his place.
            mp3_extra::Plays plays;
            plays.fill(-1);
            plays[0] = i;
            look.head = mp3_extra::make(mp3_rom, plays, 33, 8);
            look.tiny_head = mp3_extra::make(mp3_rom, plays, 33, 0);
            look.box = mp3_extra::make(mp3_rom, plays, 19, 263);
            look.icon = icon_of(mp3_extra::portrait(mp3_rom, i, true), 12);
            if (look.joints.empty()) {
                fprintf(stderr, "[combined] no body for %s in MP3's ROM (not the US one?)\n", name(i));
                looks.clear();
                return;
            }
            flat_icons::take(mp3_rom, flat_icons::GUESTS + i, look.body.model, look.body.build.head);
        }
        for (int i = 0; i < flat_icons::GUESTS; i++) {
            flat_icons::take(mp3_rom, i);
        }
    }

    static_assert(LOOKS == mp3_extra::Count);

    bool taken() { return !looks.empty(); }

    int body_of(int look) {
        return look == mp3_extra::Belltop ? 2
            : look == mp3_extra::ToadBlue || look == mp3_extra::ToadYellow || look == mp3_extra::BattleT ? 0 : 1;
    }

    const char* name(int look) { return mp3_extra::name(look); }

    namespace {
        // A movement of one at a drum with its shoulders out to its sides and up: Toad's arms are too short to reach past
        // the drum, which hides his body, and so the gap.
        Bytes shoulders_out(const Bytes& motion, const std::vector<mp3::Joint>& joints, const mp3::Build& build) {
            constexpr float OUT = 14, UP = 8;
            Movement m = movement_of(motion);
            for (int joint : { build.right_arm.front(), build.left_arm.front() }) {
                std::erase_if(m.tracks, [&](const Track& t) { return t.joint == (uint32_t)joint && t.kind == MOVE; });
                std::array<float, 3> at = joints[joint].move;
                at[0] += at[0] < 0 ? -OUT : OUT;
                at[1] += UP;
                for (int axis = 0; axis < 3; axis++) {
                    m.tracks.push_back({ (uint32_t)joint, MOVE, (uint8_t)('E' + axis), { { 0, at[axis], 0, 0 } } });
                }
            }
            return movement_file(m);
        }
    }

    std::vector<Bytes> movements(Game game, const Bytes& mario, const std::vector<Bytes>& motions, int body,
        bool drums) {
        const int look = body == 0 ? mp3_extra::ToadBlue : body == 1 ? mp3_extra::BabyBowserPurple : mp3_extra::Belltop;
        const std::vector<mp3::Joint> from = mp3::read_joints(mario);
        const mp3::Build& build = game == Game::MP1 ? MP1_MARIO : mp3_extra::mario_build();
        // Baby Bowser's head is most of him: over the barrel, with the rest of him inside it, it looked as big as the barrel.
        static constexpr float HEAD_IN_BARREL[BODIES] = { 1, 0.58f, 1 };
        std::vector<Bytes> made(motions.size());
        if (looks.empty() || from.empty()) {
            return made;
        }
        mp3::Build to = looks[look].body.build;
        if (drums && body != 1) { // Baby Bowser's reach as far as Mario's
            to.out = 25;
            to.up = body == 0 ? 50.0f : 40.0f;
        }
        std::atomic<size_t> next{ 0 };
        auto work = [&] {
            for (size_t i; (i = next++) < motions.size();) {
                const Look& l = looks[look];
                if (const Movement m = motions[i].size() < 24 ? Movement{} : movement_of(motions[i]); in_barrel(m, build)) {
                    made[i] = barrel_movement(m, from, build, l.joints, l.body.build, HEAD_IN_BARREL[body]);
                }
                else {
                    made[i] = mp3::retarget(motions[i], from, build, l.joints, to);
                    if (drums && body == 0 && made[i].size() >= 24) {
                        made[i] = shoulders_out(made[i], l.joints, to);
                    }
                }
            }
        };
        std::vector<std::thread> threads;
        for (unsigned i = 1; i < std::clamp(std::thread::hardware_concurrency(), 1u, 8u); i++) {
            threads.emplace_back(work);
        }
        work();
        for (std::thread& t : threads) {
            t.join();
        }
        return made;
    }

    namespace {
        // Where a model's left hand holds something in a moment of a movement of its, and how that arm is turned: where the
        // hook is in its right one, the other way round.
        mp3::Placed left_grip(std::span<const uint8_t> motion, const std::vector<mp3::Joint>& joints, const mp3::Build& build,
            float at) {
            const auto on = std::find(build.right_arm.begin(), build.right_arm.end(), joints[build.hook].parent);
            mp3::Placed grip = mp3::place(mp3::moved(motion, joints, at))[build.left_arm[on - build.right_arm.begin()]];
            std::array<float, 3> held = joints[build.hook].move;
            held[0] = -held[0];
            for (int a = 0; a < 3; a++) {
                for (int i = 0; i < 3; i++) {
                    grip.at[a] += held[i] * grip.turn[i][a];
                }
            }
            return grip;
        }
        bool has_left_grip(const std::vector<mp3::Joint>& joints, const mp3::Build& build) {
            return build.hook >= 0 && (size_t)build.hook < joints.size() && build.left_arm.size() == build.right_arm.size()
                && std::find(build.right_arm.begin(), build.right_arm.end(), joints[build.hook].parent) != build.right_arm.end();
        }
    }

    namespace {
        // `thing`, kept in Mario's left hand while he moves as `his`, in the left one of a model of the joints `joints`
        // moving as `theirs`, as much turned as that hand is from the one in `level`; `size` as big, and `away` as far
        // from the hand as from his.
        Bytes held_by(Game game, const Bytes& mario, const Bytes& his, const Bytes& thing, const std::vector<mp3::Joint>& joints,
            const mp3::Build& build, const Bytes& theirs, const Bytes& level, float size, float away) {
            const bool model = mp3::chunks(thing, "OBJ1").size() == 1; // one with a movement of its own
            Movement held = model ? own_movement(thing) : thing.size() < 24 ? Movement{} : movement_of(thing);
            const mp3::Build& from = game == Game::MP1 ? MP1_MARIO : mp3_extra::mario_build();
            const std::vector<mp3::Joint> mine = mp3::read_joints(mario);
            if (his.size() < 24 || theirs.size() < 24 || level.size() < 24 || held.frames == 0 || !has_left_grip(mine, from)
                || !has_left_grip(joints, build)) {
                return {};
            }
            const Bytes moves = movement_file(held);
            uint32_t last = 0;
            for (const Track& t : held.tracks) {
                last = std::max(last, t.keys.empty() ? 0 : t.keys.back().at);
            }
            last = std::max(last, held.frames - 1);
            std::vector<std::array<float, 6>> places; // each moment's place and turn
            for (uint32_t t = 0; t <= last; t++) {
                const mp3::Joint own = mp3::moved(moves, { mp3::Joint{} }, (float)t)[0];
                const mp3::Placed his_hand = left_grip(his, mine, from, (float)t), hand = left_grip(theirs, joints, build, (float)t);
                const std::array<float, 3> turn = mp3::turned(own.turn, left_grip(level, joints, build, (float)t).turn, hand.turn);
                std::array<float, 6> p;
                for (int a = 0; a < 3; a++) {
                    p[a] = hand.at[a] + away * (own.move[a] - his_hand.at[a]);
                    p[3 + a] = turn[a];
                }
                places.push_back(p);
            }
            held.tracks.clear();
            for (int i = 0; i < 6; i++) {
                Track track{ 0, i < 3 ? MOVE : TURN, (uint8_t)('E' + i % 3), {} };
                for (uint32_t t = 0; t <= last; t++) {
                    const uint32_t before = t > 0 ? t - 1 : 0, after = std::min(t + 1, last);
                    const float slope = after > before ? (places[after][i] - places[before][i]) / (float)(after - before) : 0;
                    track.keys.push_back({ t, places[t][i], slope, slope });
                }
                held.tracks.push_back(std::move(track));
            }
            if (!model) {
                return movement_file(held);
            }
            std::vector<mp3::Joint> stands = mp3::read_joints(thing);
            if (stands.size() != 1) {
                return {};
            }
            // Where it is until its movement is first played, as the violin is until the first note.
            for (int a = 0; a < 3; a++) {
                stands[0].move[a] = places[0][a];
                stands[0].turn[a] = places[0][3 + a];
            }
            stands[0].scale = { size, size, size };
            const Bytes made = standing_as(thing, stands);
            return made.empty() ? made : with_movement(made, held);
        }

        // Where MP3's own two have their arms and their hook (docs/characters.md).
        const mp3::Build WALUIGI{ .body = 0, .head = 12, .right_arm = { 3, 4 }, .left_arm = { 1, 2 }, .hook = 5 };
        const mp3::Build DAISY{ .body = 0, .head = 13, .right_arm = { 10, 11 }, .left_arm = { 8, 9 }, .hook = 12 };
    }

    Bytes in_left_hand(Game game, const Bytes& mario, const Bytes& his, const Bytes& thing, int body, Hold hold) {
        const Look& l = looks[body == 0 ? mp3_extra::ToadBlue : body == 1 ? mp3_extra::BabyBowserPurple : mp3_extra::Belltop];
        // A stick is right in the hand. A violin is between it and the chin, and smaller for the small, who would have it in
        // the ground; Baby Bowser has it as it is.
        const float size = hold == Hold::Violin && body != 1 ? 0.8f : 1.0f;
        return held_by(game, mario, his, thing, l.joints, l.body.build, movements(game, mario, { his }, body,
            hold == Hold::Drumstick)[0], movements(game, mario, { his }, body)[0], size, hold == Hold::Violin ? size : 0.0f);
    }

    Bytes in_guests_left_hand(Game game, const Bytes& mario, const Bytes& his, const Bytes& thing, int character,
        const Bytes& model, const Bytes& motion, Hold hold) {
        return held_by(game, mario, his, thing, mp3::read_joints(model), character == 6 ? WALUIGI : DAISY, motion, motion, 1,
            hold == Hold::Violin ? 1.0f : 0.0f);
    }

    Bytes model(int look, const std::string& head, const std::string& body, const std::string& face) {
        const Look& l = looks[look];
        Bytes made = l.body.model;
        for (const std::string& from : names_of(made)) { // c160n_1_DEF, or of a look MP3 dyes another letter for the c
            if (from.empty() || (from[0] != 'c' && !(from[0] >= 'A' && from[0] <= 'Z')) || !from.ends_with("_DEF")) {
                continue;
            }
            std::string to = from;
            to[0] = (char)('A' + look);
            if (from.ends_with("_0_DEF") && face.size() == from.size()) {
                to = face;
            }
            made = mp3::with_name(made, from, to);
        }
        if (!head.empty()) {
            made = mp3::with_mesh_name(made, l.body.build.head, head);
        }
        if (!body.empty()) {
            made = mp3::with_mesh_name(made, l.body.build.body, body);
        }
        return made;
    }

    const Bytes& face(int look, bool speaks) { return speaks ? looks[look].speaks : looks[look].blinks; }

    std::string hand(int look, bool right) {
        const Look& l = looks[look];
        const std::vector<int>& arm = right ? l.body.build.right_arm : l.body.build.left_arm;
        return arm.empty() ? std::string() : mp3::mesh_name(l.body.model, arm.back());
    }

    int hand_number(int look, bool right) {
        const std::string mesh = hand(look, right);
        const Bytes& model = looks[look].body.model;
        const std::span<const uint8_t> objects = mp3::chunk(model, "OBJ1");
        const std::vector<std::string> names = names_of(model);
        constexpr uint32_t MESH = 0x3A;
        int number = 0;
        for (uint32_t i = 0, at = 5; i < mp3::get16(objects, 0) && at + 4 <= objects.size(); i++) {
            if (mp3::get8(objects, at + 1) == MESH) {
                const uint32_t name = mp3::get16(objects, at + 2);
                if (!mesh.empty() && name < names.size() && names[name] == mesh) {
                    return number;
                }
                number++;
            }
            at += 2 + mp3::get8(objects, at);
        }
        return -1;
    }

    Bytes moving_model(Game game, const Bytes& standing, const Bytes& moving, int look) {
        const Bytes made = own_made_over(game, standing, moving, look);
        return made.empty() ? Bytes{} : with_movement(model(look, "", "", ""), movement_of(made));
    }

    Bytes standing_model(Game game, const Bytes& mario, int look, const std::string& head, const std::string& body,
        const std::string& face) {
        const Bytes theirs = model(look, head, body, face);
        if (!own_movement(theirs).tracks.empty()) {
            return theirs;
        }
        const Bytes made = own_made_over(game, mario, mario, look);
        return made.empty() ? theirs : with_movement(theirs, movement_of(made));
    }

    Piece piece(const Bytes& his, const std::vector<Bytes>& motions, int look, bool seated, const std::array<float, 3>& lift,
        float head) {
        std::vector<mp3::Joint> from = mp3::read_joints(his);
        if (looks.empty() || from.empty()) {
            return {};
        }
        const Look& l = looks[look];
        const mp3::Build& build = l.body.build;
        const std::vector<mp3::Joint> start = from;
        for (mp3::Joint& joint : from) { // Mario's parts hang straight down where they aren't turned
            joint.turn = {};
        }
        const mp3::Build his_build = parts_of(from);
        auto made_over = [&](Movement movement) {
            complete(movement, start);
            const Bytes made = mp3::retarget(movement_file(movement), from, his_build, l.joints, build);
            if (made.empty()) {
                return Movement{};
            }
            Movement theirs = movement_of(made);
            if (seated) {
                auto of_the_seat = [](const Track& t) { return t.joint == 0 && t.kind == MOVE; };
                std::erase_if(theirs.tracks, of_the_seat);
                for (Track t : movement.tracks) {
                    if (of_the_seat(t)) {
                        for (Key& key : t.keys) {
                            key.value += lift[t.axis - 'E'];
                        }
                        theirs.tracks.push_back(std::move(t));
                    }
                }
            }
            return theirs;
        };

        Movement own = own_movement(his);
        const bool moves = !own.tracks.empty();
        own.frames = std::max(own.frames, 2u);
        own = made_over(own);
        if (own.tracks.empty()) {
            return {};
        }
        std::vector<mp3::Joint> joints = mp3::moved(movement_file(own), l.joints, 0);
        // What isn't there in his: a scale of nothing hides the joint and all on it.
        auto hide = [&](int joint) {
            if (joint >= 0) {
                joints[joint].scale = {};
            }
        };
        hide(build.hook);
        for (float& scale : joints[build.head].scale) {
            scale *= head;
        }
        if (seated) {
            for (const auto& [theirs, had] : { std::pair{ &build.right_leg, &his_build.right_leg },
                    { &build.left_leg, &his_build.left_leg }, { &build.right_arm, &his_build.right_arm },
                    { &build.left_arm, &his_build.left_arm } }) {
                hide(had->empty() && !theirs->empty() ? theirs->front() : -1);
            }
        }
        Piece out{ standing_as(model(look, "", "", ""), joints), {} };
        if (moves && !out.model.empty()) {
            out.model = with_movement(out.model, own);
        }
        for (const Bytes& motion : motions) {
            // One that moves nothing is anyone's.
            out.motions.push_back(motion.size() < 24 ? motion : movement_file(made_over(movement_of(motion))));
        }
        return out;
    }

    Bytes doll(const Bytes& his, int look) {
        const std::vector<mp3::Joint> mario = mp3::read_joints(his);
        if (looks.empty() || mario.empty()) {
            return {};
        }
        const Look& l = looks[look];
        const mp3::Build& build = l.body.build;
        // Its arms out to those who would grab it, its legs out before it: for each body, how a leg and an arm is turned,
        // and how far from where it stands a leg is.
        struct Sits { std::array<float, 3> leg, arm, leg_by; };
        static constexpr Sits SITS[BODIES] = {
            { { -75, 15, 0 }, { 0, 35, 0 }, { 2, -8, 15 } },
            { { -65, 0, 0 }, { 0, 50, 0 }, { 0, -4, 12 } },
            { { -80, 0, 0 }, { 0, 55, 0 }, { 0, -3, 5 } },
        };
        const Sits& sits = SITS[body_of(look)];
        std::vector<mp3::Joint> joints = l.joints;
        joints[0].turn = {};
        auto pose = [&](const std::vector<int>& limb, const std::array<float, 3>& turn, const std::array<float, 3>& by, bool right) {
            if (limb.empty()) {
                return;
            }
            mp3::Joint& joint = joints[limb.front()];
            const float side = right ? -1.0f : 1.0f;
            joint.turn = { turn[0], -side * turn[1], side * turn[2] };
            joint.move = { joint.move[0] + side * by[0], joint.move[1] + by[1], joint.move[2] + by[2] };
        };
        for (const bool right : { true, false }) {
            pose(right ? build.right_leg : build.left_leg, sits.leg, sits.leg_by, right);
            pose(right ? build.right_arm : build.left_arm, sits.arm, {}, right);
        }
        if (build.hook >= 0) {
            joints[build.hook].scale = {};
            joints[build.hook].points.clear();
        }
        // As big as Mario's, and with its seat where his is.
        const auto [his_low, his_high] = reach(mario);
        const auto [low, high] = reach(joints);
        const float size = (his_high - his_low) / (high - low);
        joints[0].scale = { size, size, size };
        joints[0].move = { 0, his_low + mario[0].move[1] - low * size, 0 };

        // It sways, as they do: up and down, from side to side, and its arms and legs.
        constexpr uint32_t FRAMES = 39;
        Movement sway{ FRAMES, {} };
        auto track = [&](int joint, uint8_t kind, int axis, float by, int times) {
            const float middle = (kind == MOVE ? joints[joint].move : joints[joint].turn)[axis];
            Track t{ (uint32_t)joint, kind, (uint8_t)('E' + axis), { { 0, middle, 0, 0 } } };
            for (int i = 0; i < 2 * times; i++) {
                t.keys.push_back({ (FRAMES * (2 * i + 1) + 2 * times) / (4 * times), middle + (i % 2 ? -by : by), 0, 0 });
            }
            t.keys.push_back({ FRAMES, middle, 0, 0 });
            sway.tracks.push_back(std::move(t));
        };
        track(0, MOVE, 1, 5, 2);
        track(0, TURN, 1, 10, 1);
        if (build.head >= 0) {
            track(build.head, TURN, 1, 10, 1);
        }
        for (const std::vector<int>* limb : { &build.right_leg, &build.left_leg, &build.right_arm, &build.left_arm }) {
            if (!limb->empty()) {
                track(limb->front(), TURN, 0, limb == &build.left_leg || limb == &build.left_arm ? -10.0f : 10.0f, 1);
            }
        }
        const Bytes still = standing_as(model(look, "", "", ""), joints);
        return still.empty() ? still : with_movement(still, sway);
    }

    const Bytes& head(int look, bool tiny) { return tiny ? looks[look].tiny_head : looks[look].head; }
    const Bytes& box(int look) { return looks[look].box; }
    const Icon& icon(int look) { return looks[look].icon; }

    Bytes face_strip(int look, bool speaks, const int (&frames)[3]) {
        // MP3's file: where its frames, its frames' times, its pixels and its colours are, how many frames, a 1, its width
        // and height, the bits a pixel and how many colours; then for each frame where it is, its size and its middle.
        const Bytes& face = extra_guests::face(look, speaks);
        const uint32_t own = mp3::get16(face, 0x10), colours = mp3::get8(face, 0x1A), palette = mp3::get32(face, 0xC);
        const uint32_t w = mp3::get16(face, 0x24), h = mp3::get16(face, 0x26), size = w * h / 2;
        if (own == 0 || mp3::get16(face, 0x18) != 4 || size == 0 || palette + 2 * colours > face.size()) {
            return {};
        }
        // The frames' times, for a player that shows one frame after another: none here is played.
        Bytes out(face.begin(), face.begin() + 0x20);
        constexpr uint32_t TIMES = 0x44;
        const uint32_t times = mp3::get32(face, 4), pixels = mp3::get32(face, 8);
        if (times > pixels || pixels > face.size()) {
            return {};
        }
        const uint32_t to = (TIMES + pixels - times + 3) & ~3u;
        for (int i = 0; i < 3; i++) {
            put32(out, to + i * size);
            for (uint32_t v : { w, h, w / 2, h / 2 }) {
                put16(out, v);
            }
        }
        out.insert(out.end(), face.begin() + times, face.begin() + pixels);
        set32(out, TIMES, TIMES + 4);
        out.resize(to);
        for (int f : frames) {
            const uint32_t from = mp3::get32(face, 0x20 + 12 * std::clamp<int>(f, 0, own - 1));
            if (from + size > face.size()) {
                return {};
            }
            out.insert(out.end(), face.begin() + from, face.begin() + from + size);
        }
        set32(out, 4, TIMES);
        set32(out, 8, to);
        set32(out, 0xC, (uint32_t)out.size());
        out[0x11] = 3;
        out[0x16] = (uint8_t)(3 * h >> 8);
        out[0x17] = (uint8_t)(3 * h);
        out.insert(out.end(), face.begin() + palette, face.begin() + palette + 2 * colours);
        return out;
    }
}
