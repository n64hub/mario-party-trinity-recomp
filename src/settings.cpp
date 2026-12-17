// The program's own options on MP3's Graphics tab, for what a guest draws that MP3 has no setting of:
// runtime-patches/config.patch calls combined_graphics_options from MP3's init_config, after Input Lag, where
// cmake/inject.cmake defines COMBINED_SETTINGS. A guest's own init_config, which adds its options, never runs here, so
// its switch is answered from here instead (tools/guest_settings.txt names it).
//
// See-Through Models: how Mario Party 2 draws a model it draws see-through (src/game/faded_models.cpp and
// src/game/crane_game_wash.cpp in lib/mario-party-2-recomp), with MP2's own wording, values and default. Smooth draws
// each pixel once, at the model's nearest surface; Original blends a surface over the one behind it, so overlaps, seams
// and edges show as light and dark lines (Crane Game's pipe under the beam's light). MP2 asks its switch,
// mp2_see_through_smooth, for each part it draws, so it is kept in an atomic the option's callback sets.
#include <atomic>
#include <string>
#include <vector>

#include "recompui/config.h"

namespace {
    enum class SeeThroughModels : uint32_t {
        Smooth,
        Original,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> see_through_models_options = {
        {SeeThroughModels::Smooth, "Smooth", "Smooth"},
        {SeeThroughModels::Original, "Original", "Original"},
    };
    const std::string see_through_models_option = "see_through_models";
    // MP2's default (its src/game/config.cpp). A first start has no graphics.json and calls no callback: it stands.
    constexpr SeeThroughModels see_through_models_default = SeeThroughModels::Smooth;
    std::atomic<bool> see_through_smooth{see_through_models_default == SeeThroughModels::Smooth};
}

// MP2's switch (tools/guest_settings.txt): 1 when See-Through Models is Smooth.
extern "C" int mp2_see_through_smooth(void) {
    return see_through_smooth.load(std::memory_order_relaxed);
}

void combined_graphics_options(recomp::config::Config& graphics) {
    graphics.add_enum_option(
        see_through_models_option,
        "See-Through Models",
        "How a model Mario Party 2 draws see-through is drawn, such as what stands under Crane Game's beam, and the "
        "light the beam casts on the pipe."
        "<br/>"
        "<b>Smooth:</b> each pixel shows the model's nearest surface, blended once. "
        "<b>Original:</b> as on the console, where its surfaces overlap, at its seams and edges, it is blended twice, "
        "which draws light and dark lines over it, at a higher resolution as wide as at the console's.",
        see_through_models_options,
        see_through_models_default
    );
    // Called on load too. The Graphics tab also calls it for a change it only previews, which is left out: the setting
    // acts on load and on Apply, as the stock options do.
    graphics.add_option_change_callback(see_through_models_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                see_through_smooth.store(
                    static_cast<SeeThroughModels>(std::get<uint32_t>(cur_value)) == SeeThroughModels::Smooth,
                    std::memory_order_relaxed);
            }
        });
}
