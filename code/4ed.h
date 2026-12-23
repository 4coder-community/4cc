/*
 * Mr. 4th Dimention - Allen Webster
 *
 * 12.12.2014
 *
 * Application Layer for 4coder
 *
 */

// TOP

#if !defined(FRED_H)
#define FRED_H

#include "4coder_profile.h"
#include "4coder_search_list.h"
#include "4coder_string_match.h"

#include "4coder_stringf.cpp"
#include "4coder_events.cpp"
#include "4coder_hash_functions.cpp"
#include "4coder_table.cpp"
#include "4coder_log.cpp"

#include "4ed_render_target.h"
#include "4ed_buffer_model.h"
#include "4ed_coroutine.h"
#include "4ed_dynamic_variables.h"
#include "4ed_translation.h"
#include "4ed_buffer.h"
#include "4ed_history.h"
#include "4ed_file.h"

#include "4ed_working_set.h"
#include "4ed_hot_directory.h"
#include "4ed_cli.h"
#include "4ed_layout.h"
#include "4ed_view.h"
#include "4ed_edit.h"
#include "4ed_text_layout.h"
#include "4ed_log.h"

#define MAX_VIEWS 16

struct Plat_Settings{
    char *custom_dll;
    b8 custom_dll_is_strict;
    b8 fullscreen_window;
    
    i32 window_w;
    i32 window_h;
    i32 window_x;
    i32 window_y;
    b8 set_window_pos;
    b8 set_window_size;
    b8 maximize_window;
    
    b8 use_hinting;
    
    char *user_directory;
};


struct Custom_API{
    _Get_Version_Type *get_version;
    _Init_APIs_Type *init_apis;
};

typedef i32 Application_Mouse_Cursor;
enum{
    APP_MOUSE_CURSOR_DEFAULT,
    APP_MOUSE_CURSOR_ARROW,
    APP_MOUSE_CURSOR_IBEAM,
    APP_MOUSE_CURSOR_LEFTRIGHT,
    APP_MOUSE_CURSOR_UPDOWN,
    // never below this
    APP_MOUSE_CURSOR_COUNT
};

struct Application_Step_Result{
    Application_Mouse_Cursor mouse_cursor_type;
    b32 lctrl_lalt_is_altgr;
    b32 perform_kill;
    b32 animating;
    b32 has_new_title;
    char *title_string;
};

struct Application_Step_Input{
    b32 first_step;
    f32 dt;
    Mouse_State mouse;
    Input_List events;
    String_Const_u8 clipboard;
    b32 trying_to_kill;
};

#endif

// BOTTOM