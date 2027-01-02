/* The functions of src/combined.cpp that mp1-patches/*.c and mp2-patches/*.c call, empty: they only let the guest's own
 * program link, which tools/build.sh and tools/build_windows.sh build for the objects of its game and never run
 * (cmake/guest_natives.cmake). The combined program takes those objects without these, so the calls link to
 * src/combined.cpp's. */
void combined_panel_file(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_panel_face(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_panel_item(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_item_used(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_mp3_sound(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_battle_space(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_game_guy_space(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_game_guy_picture(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_stand_in(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_character_file(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_backdrop_tile(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_bank_special_scene(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_music_level(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_voice(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_toad_drummer(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_groups_dealt(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
void combined_title_piece(unsigned char* rdram, void* ctx) { (void)rdram; (void)ctx; }
