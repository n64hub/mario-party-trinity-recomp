#include "extra_guests.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <thread>

#include "../lib/mario-party-3-recomp/src/game/extra_parts.h"
#include "../lib/mario-party-3-recomp/src/game/model_file.h"
#include "../lib/mario-party-3-recomp/src/game/models.h"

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
    constexpr uint8_t MOVE = 0x17, TURN = 0x4C;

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

    // The movement `moving` has in it, made over for the look (extra_guests::moving_model). Empty if it can't be.
    Bytes own_made_over(extra_guests::Game game, const Bytes& standing, const Bytes& moving, int look) {
        const std::vector<mp3::Joint> from = mp3::read_joints(standing), start = mp3::read_joints(moving);
        Movement movement = own_movement(moving);
        if (looks.empty() || from.empty() || from.size() != start.size() || movement.tracks.empty()) {
            return {};
        }
        // A joint that isn't moved is as this model has it, which is not how the one he stands in does.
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
        const Look& l = looks[look];
        return mp3::retarget(movement_file(movement), from,
            game == extra_guests::Game::MP1 ? MP1_MARIO : mp3_extra::mario_build(), l.joints, l.body.build);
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
        }
    }

    bool taken() { return !looks.empty(); }

    int body_of(int look) {
        return look == mp3_extra::Bowser ? 3 : look == mp3_extra::GameGuy ? 2
            : look == mp3_extra::Toad || look == mp3_extra::BattleT ? 0 : 1;
    }

    const char* name(int look) { return mp3_extra::name(look); }

    std::vector<Bytes> movements(Game game, const Bytes& mario, const std::vector<Bytes>& motions, int body) {
        constexpr int LOOK[BODIES] = { mp3_extra::Toad, mp3_extra::BabyBowser, mp3_extra::GameGuy, mp3_extra::Bowser };
        const int look = LOOK[body];
        const std::vector<mp3::Joint> from = mp3::read_joints(mario);
        const mp3::Build& build = game == Game::MP1 ? MP1_MARIO : mp3_extra::mario_build();
        std::vector<Bytes> made(motions.size());
        if (looks.empty() || from.empty()) {
            return made;
        }
        std::atomic<size_t> next{ 0 };
        auto work = [&] {
            for (size_t i; (i = next++) < motions.size();) {
                made[i] = mp3::retarget(motions[i], from, build, looks[look].joints, looks[look].body.build);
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

    Bytes model(int look, const std::string& head, const std::string& body, const std::string& face) {
        const Look& l = looks[look];
        Bytes made = l.body.model;
        for (const std::string& from : names_of(made)) { // c160n_1_DEF, ...
            if (from.empty() || from[0] != 'c' || !from.ends_with("_DEF")) {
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
