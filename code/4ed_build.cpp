/*
 * 4coder development build rule.
 */

#include "4coder_base_types.h"
#include "4coder_base_types.cpp"
#include "4coder_malloc_allocator.cpp"

//'prev_error' and 'error_state' come from "4coder_file_moving.h" and indicate
// an error happened with a file moving operation.
#define FTECH_FILE_MOVING_IMPLEMENTATION
#include "4coder_file_moving.h"

#define ForEachNode(NAME, LIST) \
    for (auto* NAME = (LIST)->first; NAME != NULL; NAME = NAME->next)

#define smchi(X, Y) string_match_insensitive(X, Y)

static char* BUILD_ROOT;
static char* SRC_ROOT;
static char* NON_SRC_ROOT;
static char* CUSTOM_ROOT;
static char* FOREIGN_ROOT;

enum {
    GENERATORS   = (1<<0),
    DEBUG_INFO   = (1<<1),
    OPTIMIZATION = (1<<2),
    VERBOSE      = (1<<3),
};

enum BuildMode {
    BUILD_DEBUG,
    BUILD_RELEASE,
};

enum GLAPI {
    GLAPI_OPENGL,
    GLAPI_DX11,
};

struct BuildFlags {
    BuildMode type = BUILD_DEBUG;
    GLAPI backend = GLAPI_OPENGL;
    u32 opts = 0;
};

#if COMPILER_CL && OS_WINDOWS /////////////////////////////////////////////////////////////////////

void build(Arena *arena, BuildFlags flags, const char* files) {
    Build_Line line = {};
    fm_init_build_line(&line);
    
    fm_add_to_line(line, "cl -Fe4ed");
    
    const char* opts[] = {
        "-W4",     // Enables all warnings
        "-WX",     // Raise warnings to errors
        "-nologo", // Suppress copyright message
        "-FC",     // Use full pathnames in diagnostics
        "-GR-",    // Disable Runtime Type informations
        "-EHa-",   // Disable C++ EH (w/ SEH exceptions)
        "-wd4310", // Disable "cast truncates constant value"
        "-wd4100", // Disable "'identifier' : unreferenced formal parameter"
        "-wd4201", // Disable "nonstandard extension used : nameless struct/union "
        "-wd4505", // Disable "'function' : unreferenced local function has been removed"
        "-wd4996", // Disable "deprecation warnings"
        "-wd4127", // Disable "conditional expression is constant"
        "-wd4510", // Disable "'class': default constructor was implicitly defined as deleted"
        "-wd4512", // Disable "'class' : assignment operator could not be generated "
        "-wd4610", // Disable "object 'class' can never be instantiated - user-defined constructor required"
        "-wd4390", // Disable "';' : empty controlled statement found; is this the intent?"
        "-wd4611", // Disable "interaction between 'function' and C++ object destruction is non-portable"
        "-wd4189", // Disable "'identifier' : local variable is initialized but not referenced"
    };
    
    for (int i = 0; i < ArrayCount(opts); ++i) {
        fm_add_to_line(line, "%s", opts[i]);
    }
    
    if (flags.type == BUILD_DEBUG && !(flags.opts & OPTIMIZATION)) {
        fm_add_to_line(line, "-Od");
    }
    
    if (flags.opts & DEBUG_INFO) {
        fm_add_to_line(line, "-Zi");
    }
    
    if (flags.opts & OPTIMIZATION) {
        fm_add_to_line(line, "-O2");
    }
    
    fm_add_to_line(line, "%s", files);

    fm_add_to_line(line, "..\\non-source\\res\\icon.res");
    
    fm_add_to_line(line, "-link -INCREMENTAL:NO -RELEASE -PDBALTPATH:%%_PDB%%");
    
    if (ARCH_X64) {
        fm_add_to_line(line, "-MACHINE:X64");
    } else if (ARCH_X86) {
        fm_add_to_line(line, "-MACHINE:X86");
    } else {
        InvalidPath;
    }
    
    if (flags.opts & DEBUG_INFO){
        fm_add_to_line(line, "-DEBUG");
    }
    
    fm_add_to_line(line, "-NODEFAULTLIB:library");
    
    fm_finish_build_line(&line);
    
    if (flags.opts & VERBOSE) {
        printf("%s\n", line.build_options);
    }
    
    systemf("%s", line.build_options);
}

#elif (COMPILER_GCC || COMPILER_CLANG) && (OS_LINUX || OS_MAC) ////////////////////////////////////////////////////////////////////

void build(Arena *arena, BuildFlags flags, const char* files) {
    Build_Line line = {};
    fm_init_build_line(&line);
    
    fm_add_to_line(line, "${CXX:-c++} -o 4ed");
    
    const char* opts[] = {
        "-std=c++11",                       // c++20 defines conflicting lerp()
        "-fPIC",                            // Enable Position Independent Code
#if COMPILER_GCC
        "-fno-threadsafe-statics -pthread", // Don't use C++ thread safety routines
        "-D_GNU_SOURCE",                    // Enable GNU extentions
#endif
#if OS_MAC
        "-Wno-deprecated-declarations",     // Disable deprecation warnings
        "-Wno-nullability-completeness",    // Disable "warning: pointer is missing a nullability type specifier (_Nonnull, _Nullable, or _Null_unspecified)"
        "-Wno-tautological-compare",
#endif
        "-Wno-write-strings",               // Disable "warning: deprecated conversion from string constant to 'char*'"
        "-Wno-unused-result",               // Disable "warning: ignoring return value of 'function_name'"
        "-Wno-switch",                      // Disable "enumeration value B not handled in switch"
        "-Wno-null-dereference",            // Disable "warning: binding dereferenced null pointer to reference has undefined behavior"
        "-Wno-missing-declarations",        // Disable "warning: declaration does not declare anything"
    };
    
    for (int i = 0; i < ArrayCount(opts); ++i) {
        fm_add_to_line(line, "%s", opts[i]);
    }
    
    if (flags.type == BUILD_DEBUG && !(flags.opts & OPTIMIZATION)) {
        fm_add_to_line(line, "-O0");
    }
    
    if (flags.opts & DEBUG_INFO) {
        fm_add_to_line(line, "-g");
    }
    
    if (flags.opts & OPTIMIZATION) {
        fm_add_to_line(line, "-O3");
    }
    
    fm_add_to_line(line, "%s", files);
    
    {
#if OS_MAC
        fm_add_to_line(line, 
                       "-framework Cocoa -framework QuartzCore "
                       "-framework CoreServices -framework OpenGL "
                       "-framework IOKit -framework Metal "
                       "-framework MetalKit");
        
        if (ARCH_X64) {
            fm_add_to_line(line, "%s", fm_str(arena, FOREIGN_ROOT, "/x64/libfreetype-mac.a"));
        } else if (ARCH_X86) {
            fm_add_to_line(line, "%s", fm_str(arena, FOREIGN_ROOT, "/x86/libfreetype-mac.a"));
        } else {
            InvalidPath;
        }
#else
        fm_add_to_line(line, "-lX11 -lpthread -lm -lrt -lEGL -lGL -ldl -lXfixes -lfreetype -lfontconfig");
#endif
    }
    
    fm_finish_build_line(&line);
    
    if (flags.opts & VERBOSE) {
        printf("%s\n", line.build_options);
    }
    
    systemf("%s", line.build_options);
}

#else
# error build function not defined for this compiler
#endif ////////////////////////////////////////////////////////////////////////////////////////////

function void
dispatch_build(Arena* arena, BuildFlags flags) {
    // Run Generators
    if (flags.opts & GENERATORS){
        const char *generators[] = {
            "/docs/4ed_doc_custom_api_main.cpp",
            "/4ed_system_api.cpp",
            "/4ed_font_api.cpp",
            "/4ed_graphics_api.cpp",
            "/4ed_generate_keycodes.cpp",
            //"/custom/languages/4coder_cpp_lexer_gen.cpp"
        };
        
        Temp_Dir temp = fm_pushdir(BUILD_ROOT);
        {
#if COMPILER_CL
            char* cmd = fm_str(arena, "cl -nologo ", SRC_ROOT, "/4ed_api_parser_main.cpp -I", CUSTOM_ROOT, " && 4ed_api_parser_main ../code/4ed_api_implementation.cpp && del 4ed_api_parser_main.exe");
#else
            char* opts = "-std=c++11 -g -Wno-write-strings -Wno-null-dereference -Wno-comment -Wno-switch -Wno-missing-declarations -Wno-logical-op-parentheses";
            char* cmd = fm_str(arena, "${CXX:-c++} ", SRC_ROOT, "/4ed_api_parser_main.cpp -I", CUSTOM_ROOT, " ", opts, " -o a && ./a ../code/4ed_api_implementation.cpp && rm a");
#endif
            
            if (flags.opts & VERBOSE) {
                printf("%s\n", cmd);
            }
            
            systemf("%s", cmd);
        }
        
        for (int i=0; i<ArrayCount(generators); i++){
            char* cmd = fm_str(arena, CUSTOM_ROOT, "/bin/build_one_time", BAT, " ", SRC_ROOT, generators[i], " ", BUILD_ROOT, " && ./one_time");
            
            if (flags.opts & VERBOSE) {
                printf("%s\n", cmd);
            }
            
            systemf("%s", cmd);
        }
        fm_popdir(temp);
    }
    
    // Build Custom Layer
    {
        Temp_Dir dir = fm_pushdir(BUILD_ROOT);
        
        const char* build_script = fm_str(arena, CUSTOM_ROOT, "/bin/buildsuper_", ARCH_NAME, "-" OS_NAME, BAT);
        char* default_custom_target = fm_str(arena, CUSTOM_ROOT, "/4coder_default_bindings.cpp");
        char* build_cmd = fm_str(arena, "\"", build_script, "\" \"", default_custom_target, "\"");
        
        if (OS_WINDOWS) {
            build_cmd = fm_str(arena, "call ", build_cmd);
        }
        
        if (flags.type == BUILD_RELEASE) {
            build_cmd = fm_str(arena, build_cmd, " release");
        }
        
        if (flags.opts & VERBOSE) {
            printf("%s\n", build_cmd);
        }
        
        systemf("%s", build_cmd);
        
        fm_popdir(dir);
        
        if (prev_error != 0) {
            return;
        }
    }
    
    // Setup prequesites for build
    
    List_String_Const_char defines = {};
    List_String_Const_char includes = {};
    string_list_push(arena, &includes, SCchar(SRC_ROOT));
    string_list_push(arena, &includes, SCchar(CUSTOM_ROOT));
    string_list_push(arena, &includes, SCchar(fm_str(arena, FOREIGN_ROOT, "/freetype2")));
    
    if (OS_MAC || OS_LINUX) {
        string_list_push(arena, &includes, SCchar("platform_unix"));
    }
    
    switch (flags.type) {
        case BUILD_DEBUG: {
            string_list_push(arena, &defines, SCchar("FRED_INTERNAL"));
        } break;
        case BUILD_RELEASE: {
            string_list_push(arena, &defines, SCchar("SHIP_MODE"));
            string_list_push(arena, &defines, SCchar("NDEBUG"));
        } break;
        default: {
            InvalidPath;
        } break;
    }
    
    if (OS_WINDOWS) {
        switch (flags.backend) {
            case GLAPI_OPENGL: {
                string_list_push(arena, &defines, SCchar("WIN32_OPENGL"));
            } break;
            case GLAPI_DX11: {
                string_list_push(arena, &defines, SCchar("WIN32_DX11"));
            } break;
            default: {
                InvalidPath;
            } break;
        }
    }
    
    // Build Platform Layer
    {
        const char *platform = (OS_WINDOWS ? "/platform_win32/win32_4ed.cpp" :
                                OS_LINUX   ? "/platform_linux/linux_4ed.cpp" :
                                OS_MAC     ? "/platform_mac/mac_4ed.mm"      : (InvalidPath, ""));
        
        Build_Line line = {};
        fm_init_build_line(&line);
        
        ForEachNode(iter, &includes) {
            fm_add_to_line(line, "-I%.*s", string_expand(iter->string));
        }
        
        ForEachNode(iter, &defines) {
            fm_add_to_line(line, "-D%.*s", string_expand(iter->string));
        }
        
        fm_add_to_line(line, "\"%s%s\"", SRC_ROOT, platform);
        fm_finish_build_line(&line);
        
        Temp_Dir temp = fm_pushdir(BUILD_ROOT);
        build(arena, flags, line.build_options);
        fm_popdir(temp);
        
        if (prev_error != 0) {
            return;
        }
    }
    
    // Copy distribution files into build dir
    {
        char* custom_dst = fm_str(arena, BUILD_ROOT, "/custom");
        fm_make_folder_if_missing(arena, custom_dst);
        fm_copy_all(CUSTOM_ROOT, custom_dst);
        fm_copy_all(fm_str(arena, NON_SRC_ROOT, "/dist_files"), BUILD_ROOT);
        fm_copy_all(fm_str(arena,     SRC_ROOT, "/ship_files"), BUILD_ROOT);
    }
}

void usage(FILE* fd) {
    fprintf(fd, R"(
Usage: build [options]

Options:
    -m=<string>, --mode=<string>
        Sets build mode
        Available modes:
            - debug
            - release
        Default: debug

    -gl=<string> --gl-api=<string>
        Sets the graphics API to use
        Available backends:
            - OpenGL
            - DX11 (Windows only)
        Default: OpenGL

    -g, --generators
        Run generators before building.

    -s, --symbols
        Adds debug symbols. Already set by --mode=debug.

    -o, --optimizations
        Adds optimizations. Already set by --mode=release.

    -h, --help
        Display this help text and exit

    -v, --verbose
        Display build debug information like command currently executing
)");
}

int main(int argc, const char **argv){
    Arena arena = fm_init_system(DetailLevel_FileOperations);
    
    char cwd[256];
    int cwd_size = fm_get_current_directory(cwd, sizeof(cwd));
    if (cwd_size >= sizeof(cwd)) {
        fprintf(stderr, "CWD length exceed %zu characters. Aborting.", sizeof(cwd));
        return 1;
    }
    
    BUILD_ROOT   = fm_str(&arena, cwd, "/build");
    SRC_ROOT     = fm_str(&arena, cwd, "/code");
    NON_SRC_ROOT = fm_str(&arena, cwd, "/non-source");
    CUSTOM_ROOT  = fm_str(&arena, cwd, "/code/custom");
    FOREIGN_ROOT = fm_str(&arena, cwd, "/non-source/foreign");
    
    BuildFlags flags = {};
    b32 do_err = false;
    b32 do_use = false;
    
    for (int i = 1; i < argc; ++i) {
        String_Const_char arg = SCchar((char*)argv[i]);
        String_Const_char val = string_skip(arg, string_find_first(arg, '=')+1);
        
        if (smchi(arg, SCchar("-h")) || smchi(arg, SCchar("--help"))) {
            do_use = true;
        } else if (smchi(arg, SCchar("-g")) || smchi(arg, SCchar("--generators"))) {
            flags.opts |= GENERATORS;
        } else if (smchi(arg, SCchar("-v")) || smchi(arg, SCchar("--verbose"))) {
            flags.opts |= VERBOSE;
        } else if (smchi(arg, SCchar("-s")) || smchi(arg, SCchar("--symbols"))) {
            flags.opts |= DEBUG_INFO;
        } else if (smchi(arg, SCchar("-o")) || smchi(arg, SCchar("--optimiziations"))) {
            flags.opts |= OPTIMIZATION;
        } else if (string_has_prefix(arg, SCchar("-m=")) || string_has_prefix(arg, SCchar("--mode="))) {
            if (smchi(val, SCchar("release"))) {
                flags.type = BUILD_RELEASE;
                flags.opts |= OPTIMIZATION;
            } else if (smchi(val, SCchar("debug"))) {
                flags.type = BUILD_DEBUG;
                flags.opts |= DEBUG_INFO;
            } else {
                fprintf(stderr, "build: invalid mode '%.*s'\n", string_expand(val));
                do_err = true;
            }
        } else if (string_has_prefix(arg, SCchar("--gl-api=")) || string_has_prefix(arg, SCchar("-gl="))) {
            if (smchi(val, SCchar("DX11")) && OS_WINDOWS) {
                flags.backend = GLAPI_DX11;
            } else if (smchi(val, SCchar("OpenGL"))) {
                flags.backend = GLAPI_OPENGL;
            } else {
                fprintf(stderr, "build: invalid backend '%.*s'\n", string_expand(val));
                do_err = true;
            }
        } else {
            fprintf(stderr, "build: unrecognised option '%.*s'\n", string_expand(arg));
            do_err = true;
        }
    }
    
    if (do_use){ usage(stdout); exit(0); }
    if (do_err){ usage(stderr); exit(1); }
    
    dispatch_build(&arena, flags);
    
    return error_state;
}