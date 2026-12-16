#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#ifdef __unix__
#include <sys/stat.h>
#endif
#include <SDL.h>
#include <SDL_syswm.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <SDL_thread.h>
#include "launcher.h"
#include <launcher_config.h>
#include "image.h"
#include "util.h"
#include "debug.h"
#include "clock.h"
#include "platform/platform.h"

static void init_sdl(void);
static void init_sdl_image(void);
static void create_window(void);
static void refresh_window_geometry(void);
static void create_vignette(void);
static void create_brand_label(void);
static void draw_material_card(SDL_Rect rect);
static void update_wallpaper_palette(const char *path);
static void invalidate_menu_textures(void);
#ifdef __unix__
static void create_app_overlay(void);
static void update_app_overlay(void);
static void destroy_app_overlay(void);
#endif
static void init_sdl_ttf(void);
static int load_menu(Menu *menu, bool set_back_menu, bool reset_position);
static unsigned int menu_page_capacity(const Menu *menu);
static int load_menu_by_name(const char *menu_name, bool set_back_menu, bool reset_position);
static void update_slideshow(void);
static void resume_slideshow(void);
static void update_screensaver(void);
static void update_clock(bool block);
static void init_slideshow(void);
static void init_screensaver(void);
static void calculate_button_geometry(Entry *entry, int buttons);
static void render_buttons(Menu *menu);
static void move_left(void);
static void move_right(void);
static void move_vertical(int direction);
static void load_submenu(const char *submenu);
static void load_back_menu(Menu *menu);
static void draw_screen(void);
static void handle_keypress(SDL_Keysym *key);
static void execute_command(const char *command);
#ifdef __unix__
static void record_recent_app(const char *title);
static void refresh_dashboard_recents(void);
#endif
static void choose_wallpaper(void);
static void load_saved_wallpaper(void);
static int weather_fetch_thread(void *data);
static void update_weather(void);
static int media_fetch_thread(void *data);
static void update_media_widget(void);
static void start_weather_update(void);
static void poll_gamepad(void);
static void init_gamepad(Gamepad **gamepad, int device_index);
static void connect_gamepad(int device_index, bool open, bool raise_error);
static void disconnect_gamepad(int id, bool disconnect, bool remove);
static void open_controller(Gamepad *gamepad, bool raise_error);
static void cleanup(void);

// Initialize default settings
Config config = {
    .default_menu                     = NULL,
    .background_image                 = NULL,
    .slideshow_directory              = NULL,
    .title_font_path                  = NULL,
    .vsync                            = true,
    .fps_limit                        = -1,
    .application_timeout              = DEFAULT_APPLICATION_TIMEOUT * 1000,
    .titles_enabled                   = DEFAULT_TITLES_ENABLED,
    .title_font_size                  = DEFAULT_FONT_SIZE,
    .title_font_color.r               = DEFAULT_TITLE_FONT_COLOR_R,
    .title_font_color.g               = DEFAULT_TITLE_FONT_COLOR_G,
    .title_font_color.b               = DEFAULT_TITLE_FONT_COLOR_B,
    .title_font_color.a               = DEFAULT_TITLE_FONT_COLOR_A,
    .title_shadows                    = DEFAULT_TITLE_SHADOWS,
    .title_shadow_color.r             = DEFAULT_TITLE_SHADOW_COLOR_R,
    .title_shadow_color.g             = DEFAULT_TITLE_SHADOW_COLOR_G,
    .title_shadow_color.b             = DEFAULT_TITLE_SHADOW_COLOR_B,
    .title_shadow_color.a             = DEFAULT_TITLE_SHADOW_COLOR_A,
    .background_mode                  = BACKGROUND_COLOR,
    .background_color.r               = DEFAULT_BACKGROUND_COLOR_R,
    .background_color.g               = DEFAULT_BACKGROUND_COLOR_G,
    .background_color.b               = DEFAULT_BACKGROUND_COLOR_B,
    .chroma_key_color.r               = DEFAULT_CHROMA_KEY_COLOR_R,
    .chroma_key_color.g               = DEFAULT_CHROMA_KEY_COLOR_G,
    .chroma_key_color.b               = DEFAULT_CHROMA_KEY_COLOR_B,
    .chroma_key_color.a               = DEFAULT_CHROMA_KEY_COLOR_A,
    .background_color.a               = 0xFF,
    .background_overlay               = DEFAULT_BACKGROUND_OVERLAY,
    .auto_wallpaper_theme              = true,
    .accent_text_enabled               = false,
    .music_widget_enabled               = true,
    .background_overlay_color.r       = DEFAULT_BACKGROUND_OVERLAY_COLOR_R,
    .background_overlay_color.g       = DEFAULT_BACKGROUND_OVERLAY_COLOR_G,
    .background_overlay_color.b       = DEFAULT_BACKGROUND_OVERLAY_COLOR_B,
    .background_overlay_color.a       = DEFAULT_BACKGROUND_OVERLAY_COLOR_A,
    .background_overlay_opacity[0]    = '\0',
    .highlight                        = true,
    .icon_size                        = DEFAULT_ICON_SIZE,
    .highlight_fill_color.r           = DEFAULT_HIGHLIGHT_FILL_COLOR_R,
    .highlight_fill_color.g           = DEFAULT_HIGHLIGHT_FILL_COLOR_G,
    .highlight_fill_color.b           = DEFAULT_HIGHLIGHT_FILL_COLOR_B,
    .highlight_fill_color.a           = DEFAULT_HIGHLIGHT_FILL_COLOR_A,
    .highlight_outline_color.r        = DEFAULT_HIGHLIGHT_OUTLINE_COLOR_R,
    .highlight_outline_color.g        = DEFAULT_HIGHLIGHT_OUTLINE_COLOR_G,
    .highlight_outline_color.b        = DEFAULT_HIGHLIGHT_OUTLINE_COLOR_B,
    .highlight_outline_color.a        = DEFAULT_HIGHLIGHT_OUTLINE_COLOR_A,
    .highlight_outline_size           = DEFAULT_HIGHLIGHT_OUTLINE_SIZE,
    .highlight_rx                     = DEFAULT_HIGHLIGHT_CORNER_RADIUS,
    .title_padding                    = -1,
    .max_buttons                      = DEFAULT_MAX_BUTTONS,
    .icon_spacing                     = -1,
    .highlight_vpadding               = -1,
    .highlight_hpadding               = -1,
    .title_opacity[0]                 = '\0',
    .highlight_fill_opacity[0]        = '\0',
    .highlight_outline_opacity[0]     = '\0',
    .vcenter[0]             = '\0',
    .icon_spacing_str[0]              = '\0',
    .scroll_indicators                = DEFAULT_SCROLL_INDICATORS,
    .scroll_indicator_fill_color.r    = DEFAULT_SCROLL_INDICATOR_FILL_COLOR_R,
    .scroll_indicator_fill_color.g    = DEFAULT_SCROLL_INDICATOR_FILL_COLOR_G,
    .scroll_indicator_fill_color.b    = DEFAULT_SCROLL_INDICATOR_FILL_COLOR_B,
    .scroll_indicator_fill_color.a    = DEFAULT_SCROLL_INDICATOR_FILL_COLOR_A,
    .scroll_indicator_outline_size    = DEFAULT_SCROLL_INDICATOR_OUTLINE_SIZE,
    .scroll_indicator_outline_color.r = DEFAULT_SCROLL_INDICATOR_OUTLINE_COLOR_R,
    .scroll_indicator_outline_color.g = DEFAULT_SCROLL_INDICATOR_OUTLINE_COLOR_G,
    .scroll_indicator_outline_color.b = DEFAULT_SCROLL_INDICATOR_OUTLINE_COLOR_B,
    .scroll_indicator_outline_color.a = DEFAULT_SCROLL_INDICATOR_OUTLINE_COLOR_A,
    .scroll_indicator_opacity[0]      = '\0',
    .title_oversize_mode              = OVERSIZE_TRUNCATE,
    .wrap_entries                     = DEFAULT_WRAP_ENTRIES,
    .reset_on_back                    = DEFAULT_RESET_ON_BACK,
    .mouse_select                     = DEFAULT_MOUSE_SELECT,
    .inhibit_os_screensaver           = DEFAULT_INHIBIT_OS_SCREENSAVER,
    .startup_cmd                      = NULL,
    .quit_cmd                         = NULL,
    .screensaver_enabled              = false,
    .screensaver_idle_time            = DEFAULT_SCREENSAVER_IDLE_TIME*1000,
    .screensaver_intensity_str[0]     = '\0',
    .screensaver_pause_slideshow      = DEFAULT_SCREENSAVER_PAUSE_SLIDESHOW,
    .gamepad_enabled                  = DEFAULT_GAMEPAD_ENABLED,
    .gamepad_device                   = DEFAULT_GAMEPAD_DEVICE,
    .gamepad_mappings_file            = NULL,
    .on_launch                        = ON_LAUNCH_BLANK,
    .debug                            = false,
    .exe_path                         = NULL,
    .first_menu                       = NULL,
    .num_menus                        = 0,
    .clock_enabled                    = DEFAULT_CLOCK_ENABLED,
    .clock_show_date                  = DEFAULT_CLOCK_SHOW_DATE,
    .clock_alignment                  = DEFAULT_CLOCK_ALIGNMENT,
    .clock_font_path                  = NULL,
    .clock_margin_str[0]              = '\0',
    .clock_margin                     = -1,
    .clock_font_color.r               = DEFAULT_CLOCK_FONT_COLOR_R,
    .clock_font_color.g               = DEFAULT_CLOCK_FONT_COLOR_G,
    .clock_font_color.b               = DEFAULT_CLOCK_FONT_COLOR_B,
    .clock_font_color.a               = DEFAULT_CLOCK_FONT_COLOR_A,
    .clock_shadows                    = DEFAULT_CLOCK_SHADOWS,
    .clock_shadow_color.r             = DEFAULT_CLOCK_SHADOW_COLOR_R,
    .clock_shadow_color.g             = DEFAULT_CLOCK_SHADOW_COLOR_G,
    .clock_shadow_color.b             = DEFAULT_CLOCK_SHADOW_COLOR_B,
    .clock_shadow_color.a             = DEFAULT_CLOCK_SHADOW_COLOR_A,
    .clock_opacity[0]                 = '\0',
    .clock_font_size                  = DEFAULT_CLOCK_FONT_SIZE,
    .clock_time_format                = DEFAULT_CLOCK_TIME_FORMAT,
    .clock_date_format                = DEFAULT_CLOCK_DATE_FORMAT,
    .clock_include_weekday            = DEFAULT_CLOCK_INCLUDE_WEEKDAY,
    .slideshow_image_duration         = DEFAULT_SLIDESHOW_IMAGE_DURATION,
    .slideshow_transition_time        = DEFAULT_SLIDESHOW_TRANSITION_TIME
};

// Initialize default states
State state = { false };

// Global variables
SDL_Window *window                    = NULL;
SDL_Renderer *renderer                = NULL;
SDL_Texture *background_texture       = NULL;
SDL_Texture *background_overlay       = NULL;
SDL_Texture *vignette_texture           = NULL;
SDL_Texture *brand_texture              = NULL;
SDL_Rect brand_rect                     = { 48, 22, 0, 0 };
#ifdef __unix__
static SDL_Window *app_overlay_window = NULL;
static SDL_Renderer *app_overlay_renderer = NULL;
static bool app_overlay_visible = false;
static Uint32 app_overlay_deadline = 0;
static Uint32 app_overlay_slide_started = 0;
static int app_overlay_width = 76;
static int app_overlay_height = 64;
#endif
Menu *default_menu                    = NULL;
Menu *current_menu                    = NULL;
Entry *current_entry                  = NULL;
Highlight *highlight                  = NULL;
Scroll *scroll                        = NULL;
Slideshow *slideshow                  = NULL;
Screensaver *screensaver              = NULL;
FILE *log_file                        = NULL;
Gamepad *gamepads                     = NULL;
GamepadControl *gamepad_controls      = NULL;
Hotkey *hotkeys                       = NULL;
Clock *clk                            = NULL;
TTF_Font *clock_font                  = NULL;
SDL_Thread *Slideshowhread            = NULL;
SDL_Thread *clock_thread              = NULL;
SDL_Event event;
SDL_SysWMinfo wm_info;
SDL_DisplayMode display_mode;
TextInfo title_info;
Ticks ticks;
Geometry geo;
Uint32 refresh_period;
Uint32 delay_period;
Uint32 repeat_period;
static Uint32 menu_animation_started = 0;
static bool dashboard_catalog_transition = false;
static SDL_Color wallpaper_accent = { 66, 126, 196, 255 };
static SDL_Color wallpaper_subaccent = { 205, 224, 248, 255 };

#ifdef __unix__
static SDL_Thread *weather_thread = NULL;
static SDL_atomic_t weather_ready;
static char weather_result[256] = "";
static SDL_Texture *weather_texture = NULL;
static SDL_Rect weather_rect = { 48, 68, 0, 0 };
static SDL_Texture *remote_pin_texture = NULL;
static SDL_Rect remote_pin_rect = { 48, 102, 0, 0 };
static Uint32 weather_last_update = 0;
static SDL_Thread *media_thread = NULL;
static SDL_atomic_t media_ready;
static char media_result[256] = "";
static SDL_Texture *media_texture = NULL;
static SDL_Rect media_rect = { 48, 136, 0, 0 };
static Uint32 media_last_update = 0;
#endif


// A function to initialize SDL
static void init_sdl()
{    
    // Set flags, hints
    Uint32 sdl_flags = SDL_INIT_VIDEO;
#ifdef __unix__
    SDL_SetHint(SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR, "0");
#endif
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, config.inhibit_os_screensaver ? "0" : "1");
    if (config.gamepad_enabled)
        sdl_flags |= SDL_INIT_GAMECONTROLLER;

    // Initialize SDL
    if (SDL_Init(sdl_flags) < 0)
        log_fatal("Could not initialize SDL\n%s", SDL_GetError());

    /* Some X11 drivers (notably projector / HDMI hotplug setups) report
       a zero refresh rate through SDL. Dividing by it raises SIGFPE before
       the launcher can even create its window. Keep timing deterministic. */
    if (SDL_GetDesktopDisplayMode(0, &display_mode) < 0) {
        log_error("Could not query desktop display mode: %s", SDL_GetError());
        memset(&display_mode, 0, sizeof(display_mode));
        display_mode.w = 1280;
        display_mode.h = 720;
        display_mode.refresh_rate = 60;
    }
    if (display_mode.w <= 0 || display_mode.h <= 0) {
        SDL_Rect bounds = {0, 0, 0, 0};
        if (SDL_GetDisplayBounds(0, &bounds) == 0) {
            display_mode.w = bounds.w;
            display_mode.h = bounds.h;
        } else {
            display_mode.w = 1280;
            display_mode.h = 720;
        }
    }
    if (display_mode.refresh_rate <= 0) {
        SDL_DisplayMode current_mode;
        if (SDL_GetCurrentDisplayMode(0, &current_mode) == 0 &&
            current_mode.refresh_rate > 0) {
            display_mode.refresh_rate = current_mode.refresh_rate;
        } else {
            /* Some projectors and HDMI adapters do not expose a refresh rate.
               Keep the safe timing fallback silent; this is not a launch error. */
            display_mode.refresh_rate = 60;
        }
    }
    geo.screen_width = display_mode.w;
    geo.screen_height = display_mode.h;
    refresh_period = 1000 / (Uint32) display_mode.refresh_rate;
    if (refresh_period == 0)
        refresh_period = 1;
    geo.screen_margin = (int) (SCREEN_MARGIN * (float) geo.screen_height);
}

// A function to create the window and renderer
static void refresh_window_geometry(void)
{
    int width = 0, height = 0;
    SDL_GetWindowSize(window, &width, &height);
    if (width <= 0 || height <= 0 ||
        (width == geo.screen_width && height == geo.screen_height))
        return;
    geo.screen_width = width;
    geo.screen_height = height;
    geo.screen_margin = (int)(SCREEN_MARGIN * (float)height);
    if (vignette_texture != NULL) {
        SDL_DestroyTexture(vignette_texture);
        vignette_texture = NULL;
    }
    create_vignette();
    if (brand_texture != NULL) {
        SDL_DestroyTexture(brand_texture);
        brand_texture = NULL;
    }
#ifdef __unix__
    if (remote_pin_texture != NULL) {
        SDL_DestroyTexture(remote_pin_texture);
        remote_pin_texture = NULL;
    }
#endif
    create_brand_label();
    if (config.clock_enabled)
        resize_clock(clk);
    if (current_menu != NULL) {
        for (Entry *entry = current_menu->first_entry; entry != NULL; entry = entry->next) {
            if (entry->icon) SDL_DestroyTexture(entry->icon);
            if (entry->icon_selected) SDL_DestroyTexture(entry->icon_selected);
            if (entry->title_texture) SDL_DestroyTexture(entry->title_texture);
            entry->icon = NULL;
            entry->icon_selected = NULL;
            entry->title_texture = NULL;
        }
        current_menu->rendered = false;
        load_menu(current_menu, false, false);
    }
}

static void create_window()
{
    window = SDL_CreateWindow(PROJECT_NAME,
                 SDL_WINDOWPOS_UNDEFINED,
                 SDL_WINDOWPOS_UNDEFINED,
                 0,
                 0,
                 SDL_WINDOW_FULLSCREEN_DESKTOP
             );
    if (window == NULL)
        log_fatal("Could not create SDL Window\n%s", SDL_GetError());
    SDL_ShowCursor(SDL_DISABLE);

    // Create HW accelerated renderer, get screen resolution for geometry calculations
    Uint32 renderer_flags = SDL_RENDERER_ACCELERATED;
    if (!config.vsync) {
        if (config.fps_limit > MIN_FPS_LIMIT && config.fps_limit <= display_mode.refresh_rate)
            refresh_period = 1000 / (Uint32) config.fps_limit;
        else
            config.vsync = true;
    }
    if (config.vsync) {
        refresh_period = 1000 / (Uint32) display_mode.refresh_rate;
        renderer_flags |= SDL_RENDERER_PRESENTVSYNC;
    }
    if (config.gamepad_enabled) {
        delay_period = GAMEPAD_REPEAT_DELAY / refresh_period;
        repeat_period = GAMEPAD_REPEAT_INTERVAL / refresh_period;
        if (!repeat_period)
            repeat_period = 1;
    }
    if (slideshow != NULL)
        slideshow->transition_change_rate = 255.0f / ((float) config.slideshow_transition_time / (float) refresh_period);

    renderer = SDL_CreateRenderer(window, -1, renderer_flags);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    if (renderer == NULL)
        log_fatal("Could not initialize renderer\n%s", SDL_GetError());

    // Set background color
    set_draw_color();
    create_vignette();
    create_brand_label();
#ifdef __unix__
    create_app_overlay();
#endif

#ifdef _WIN32
    SDL_VERSION(&wm_info.version);
    SDL_GetWindowWMInfo(window, &wm_info);
    if (config.background_mode == BACKGROUND_TRANSPARENT)
        make_window_transparent();
#endif
}

// Create a subtle transparent black gradient around the screen edges.
static void create_vignette(void)
{
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(
        0, geo.screen_width, geo.screen_height, 32, SDL_PIXELFORMAT_ARGB8888
    );
    if (surface == NULL) {
        log_error("Could not create vignette surface: %s", SDL_GetError());
        return;
    }

    if (SDL_MUSTLOCK(surface) && SDL_LockSurface(surface) < 0) {
        log_error("Could not lock vignette surface: %s", SDL_GetError());
        SDL_FreeSurface(surface);
        return;
    }

    for (int y = 0; y < geo.screen_height; y++) {
        float ny = (2.0f * (float)y / (float)(geo.screen_height - 1)) - 1.0f;
        Uint32 *row = (Uint32 *)((Uint8 *)surface->pixels + y * surface->pitch);
        for (int x = 0; x < geo.screen_width; x++) {
            float nx = (2.0f * (float)x / (float)(geo.screen_width - 1)) - 1.0f;
            /* Radial falloff keeps the centre clear and makes the corners
               noticeably darker than the middle of each edge. */
            float radius = SDL_sqrtf((nx * nx + ny * ny) * 0.5f);
            float t = (radius - 0.48f) / 0.52f;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            float smooth = t * t * (3.0f - 2.0f * t);
            Uint8 alpha = (Uint8)(178.0f * smooth);
            row[x] = SDL_MapRGBA(surface->format, 0, 0, 0, alpha);
        }
    }

    if (SDL_MUSTLOCK(surface))
        SDL_UnlockSurface(surface);

    vignette_texture = load_texture(surface);
    if (vignette_texture != NULL)
        SDL_SetTextureBlendMode(vignette_texture, SDL_BLENDMODE_BLEND);
}

/* Extract a restrained accent from the most common saturated wallpaper colour. */
static void update_wallpaper_palette(const char *path)
{
    if (!config.auto_wallpaper_theme || path == NULL || *path == '\0')
        return;
    SDL_Surface *loaded = IMG_Load(path);
    if (loaded == NULL)
        return;
    SDL_Surface *surface = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(loaded);
    if (surface == NULL)
        return;

    unsigned int bins[4096] = {0};
    unsigned int best_count = 0;
    unsigned int best_bin = 0;
    const int step_x = surface->w > 96 ? surface->w / 96 : 1;
    const int step_y = surface->h > 96 ? surface->h / 96 : 1;
    for (int y = 0; y < surface->h; y += step_y) {
        const Uint32 *row = (const Uint32 *)((const Uint8 *)surface->pixels + y * surface->pitch);
        for (int x = 0; x < surface->w; x += step_x) {
            Uint8 red, green, blue, alpha;
            SDL_GetRGBA(row[x], surface->format, &red, &green, &blue, &alpha);
            const Uint8 maximum = red > green ? (red > blue ? red : blue)
                                             : (green > blue ? green : blue);
            const Uint8 minimum = red < green ? (red < blue ? red : blue)
                                             : (green < blue ? green : blue);
            if (alpha < 180 || maximum < 42 || maximum - minimum < 26 || minimum > 232)
                continue;
            const unsigned int bin = ((unsigned int)(red >> 4) << 8) |
                                     ((unsigned int)(green >> 4) << 4) |
                                     (unsigned int)(blue >> 4);
            const unsigned int count = ++bins[bin];
            if (count > best_count) {
                best_count = count;
                best_bin = bin;
            }
        }
    }
    SDL_FreeSurface(surface);
    if (best_count == 0)
        return;

    wallpaper_accent.r = (Uint8)((((best_bin >> 8) & 15u) << 4) + 8u);
    wallpaper_accent.g = (Uint8)((((best_bin >> 4) & 15u) << 4) + 8u);
    wallpaper_accent.b = (Uint8)(((best_bin & 15u) << 4) + 8u);
    wallpaper_accent.a = 255;
    /* A softer, lighter companion colour is used for optional label tinting. */
    wallpaper_subaccent.r = (Uint8)(wallpaper_accent.r + (255 - wallpaper_accent.r) * 0.58f);
    wallpaper_subaccent.g = (Uint8)(wallpaper_accent.g + (255 - wallpaper_accent.g) * 0.58f);
    wallpaper_subaccent.b = (Uint8)(wallpaper_accent.b + (255 - wallpaper_accent.b) * 0.58f);
    wallpaper_subaccent.a = 255;
}

static void invalidate_menu_textures(void)
{
    for (Menu *menu = config.first_menu; menu != NULL; menu = menu->next) {
        for (Entry *entry = menu->first_entry; entry != NULL; entry = entry->next) {
            if (entry->icon) SDL_DestroyTexture(entry->icon);
            if (entry->icon_selected) SDL_DestroyTexture(entry->icon_selected);
            if (entry->title_texture) SDL_DestroyTexture(entry->title_texture);
            entry->icon = NULL;
            entry->icon_selected = NULL;
            entry->title_texture = NULL;
        }
        menu->rendered = false;
    }
}

/* Material 3 surface container tinted from the current wallpaper palette. */
static void draw_material_card(SDL_Rect rect)
{
    const int radius = 24;
    const SDL_Color surface = {
        (Uint8)(24 + wallpaper_accent.r * 0.20f),
        (Uint8)(26 + wallpaper_accent.g * 0.20f),
        (Uint8)(34 + wallpaper_accent.b * 0.20f),
        226
    };
    SDL_SetRenderDrawColor(renderer, surface.r, surface.g, surface.b, surface.a);
    SDL_Rect middle = { rect.x, rect.y + radius, rect.w, rect.h - radius * 2 };
    SDL_RenderFillRect(renderer, &middle);
    for (int row = 0; row < radius; row++) {
        float dy = (float)(radius - row);
        int inset = radius - (int)SDL_sqrtf((float)(radius * radius) - dy * dy);
        SDL_Rect top = { rect.x + inset, rect.y + row, rect.w - inset * 2, 1 };
        SDL_Rect bottom = { rect.x + inset, rect.y + rect.h - row - 1, rect.w - inset * 2, 1 };
        SDL_RenderFillRect(renderer, &top);
        SDL_RenderFillRect(renderer, &bottom);
    }
}

/* Small brand label anchors the home screen without competing with the clock. */
static void create_brand_label(void)
{
    SDL_Color color = { 230, 224, 233, 230 };
    SDL_Surface *surface = TTF_RenderUTF8_Blended(title_info.font, "FLEX LAUNCHER", color);
    if (surface == NULL)
        return;
    brand_texture = SDL_CreateTextureFromSurface(renderer, surface);
    brand_rect.w = surface->w;
    brand_rect.h = surface->h;
    SDL_FreeSurface(surface);
    if (brand_texture != NULL)
        SDL_SetTextureBlendMode(brand_texture, SDL_BLENDMODE_BLEND);

#ifdef __unix__
    const char *home = getenv("HOME");
    if (home != NULL) {
        char pin_path[MAX_PATH_CHARS + 1];
        if (snprintf(pin_path, sizeof(pin_path), "%s/.config/flex-launcher/remote.pin", home) < (int)sizeof(pin_path)) {
            FILE *pin_file = fopen(pin_path, "r");
            if (pin_file != NULL) {
                char pin[16] = {0};
                if (fgets(pin, sizeof(pin), pin_file) != NULL) {
                    pin[strcspn(pin, "\r\n")] = '\0';
                    if (strlen(pin) == 6) {
                        char label[64];
                        snprintf(label, sizeof(label), "REMOTE  ·  PIN %s", pin);
                        SDL_Color pin_color = { 208, 188, 255, 245 };
                        SDL_Surface *pin_surface = TTF_RenderUTF8_Blended(title_info.font, label, pin_color);
                        if (pin_surface != NULL) {
                            remote_pin_texture = SDL_CreateTextureFromSurface(renderer, pin_surface);
                            remote_pin_rect.w = pin_surface->w;
                            remote_pin_rect.h = pin_surface->h;
                            SDL_FreeSurface(pin_surface);
                            if (remote_pin_texture != NULL)
                                SDL_SetTextureBlendMode(remote_pin_texture, SDL_BLENDMODE_BLEND);
                        }
                    }
                }
                fclose(pin_file);
            }
        }
    }
#endif
}

#ifdef __unix__
/* Minimal top-edge close control. The desktop pointer is shown only while
   this panel is visible; no desktop/taskbar windows are enumerated. */
static void create_app_overlay(void)
{
    app_overlay_window = SDL_CreateWindow(
        "Flex Launcher App Switcher",
        (geo.screen_width - app_overlay_width) / 2, 0,
        app_overlay_width, app_overlay_height,
        SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALWAYS_ON_TOP |
        SDL_WINDOW_SKIP_TASKBAR | SDL_WINDOW_TOOLTIP | SDL_WINDOW_HIDDEN
    );
    if (app_overlay_window == NULL) {
        log_error("Could not create application close control: %s", SDL_GetError());
        return;
    }

    app_overlay_renderer = SDL_CreateRenderer(app_overlay_window, -1, SDL_RENDERER_ACCELERATED);
    if (app_overlay_renderer == NULL)
        app_overlay_renderer = SDL_CreateRenderer(app_overlay_window, -1, SDL_RENDERER_SOFTWARE);
    if (app_overlay_renderer == NULL) {
        log_error("Could not create application close control renderer: %s", SDL_GetError());
        SDL_DestroyWindow(app_overlay_window);
        app_overlay_window = NULL;
        return;
    }
    SDL_SetRenderDrawBlendMode(app_overlay_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetWindowOpacity(app_overlay_window, 0.97f);
}

static void update_app_overlay(void)
{
    if (app_overlay_window == NULL)
        return;

    if (!state.application_running) {
        if (app_overlay_visible) {
            SDL_HideWindow(app_overlay_window);
            app_overlay_visible = false;
        }
        SDL_ShowCursor(SDL_DISABLE);
        return;
    }

    int mouse_x = 0, mouse_y = 0;
    SDL_GetGlobalMouseState(&mouse_x, &mouse_y);
    int panel_x = (geo.screen_width - app_overlay_width) / 2;
    bool over_panel = mouse_x >= panel_x && mouse_x < panel_x + app_overlay_width &&
                      mouse_y >= 0 && mouse_y < app_overlay_height;

    if (mouse_y <= 4) {
        app_overlay_deadline = SDL_GetTicks() + 1800;
        if (!app_overlay_visible) {
            SDL_SetWindowPosition(app_overlay_window, panel_x, -app_overlay_height);
            SDL_ShowWindow(app_overlay_window);
            app_overlay_visible = true;
            app_overlay_slide_started = SDL_GetTicks();
        }
    } else if (over_panel) {
        app_overlay_deadline = SDL_GetTicks() + 700;
    } else if (app_overlay_visible &&
               (Sint32)(SDL_GetTicks() - app_overlay_deadline) >= 0) {
        SDL_HideWindow(app_overlay_window);
        app_overlay_visible = false;
    }

    if (!app_overlay_visible) {
        SDL_ShowCursor(SDL_DISABLE);
        return;
    }

    SDL_ShowCursor(SDL_ENABLE);
    Uint32 elapsed = SDL_GetTicks() - app_overlay_slide_started;
    float t = elapsed >= 220 ? 1.0f : (float)elapsed / 220.0f;
    float eased = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
    int slide_y = -app_overlay_height + (int)(app_overlay_height * eased + 0.5f);
    SDL_SetWindowPosition(app_overlay_window, panel_x, slide_y);

    SDL_SetRenderDrawColor(app_overlay_renderer, 33, 31, 38, 250);
    SDL_RenderClear(app_overlay_renderer);

    SDL_Rect close_button = { 14, 9, 48, 46 };
    SDL_SetRenderDrawColor(app_overlay_renderer, 166, 48, 57, 255);
    SDL_RenderFillRect(app_overlay_renderer, &close_button);
    SDL_SetRenderDrawColor(app_overlay_renderer, 255, 255, 255, 255);
    SDL_RenderDrawLine(app_overlay_renderer, 29, 21, 47, 43);
    SDL_RenderDrawLine(app_overlay_renderer, 47, 21, 29, 43);
    SDL_RenderPresent(app_overlay_renderer);
}

static void destroy_app_overlay(void)
{
    if (app_overlay_renderer != NULL) {
        SDL_DestroyRenderer(app_overlay_renderer);
        app_overlay_renderer = NULL;
    }
    if (app_overlay_window != NULL) {
        SDL_DestroyWindow(app_overlay_window);
        app_overlay_window = NULL;
    }
}

#endif

// A function to initialize the SDL_image library
static void init_sdl_image()
{
    int img_flags = IMG_INIT_PNG | IMG_INIT_JPG | IMG_INIT_WEBP;
    if (!(IMG_Init(img_flags) & img_flags))
        log_fatal("Could not initialize SDL_image\n%s", IMG_GetError());
}

// A function to set the color of the renderer
void set_draw_color()
{
    SDL_Color *color = NULL;
    if (config.background_mode == BACKGROUND_COLOR)
        color = &config.background_color;
    else if (config.background_mode == BACKGROUND_TRANSPARENT)
        color = &config.chroma_key_color;

    if (color == NULL)
        SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);
    else
        SDL_SetRenderDrawColor(renderer,
            color->r,
            color->g,
            color->b,
            color->a
        );
}

// A function to initialize SDL's TTF subsystem
static void init_sdl_ttf()
{
    if (TTF_Init() == -1)
        log_fatal("Could not initialize SDL_ttf\n%s", TTF_GetError());
    
    title_info = (TextInfo) { 
        .font_size = (int) config.title_font_size,
        .shadow = config.title_shadows,
        .font_path = &config.title_font_path,
        .max_width = config.icon_size,
        .oversize_mode = config.title_oversize_mode,
        .color = &config.title_font_color
    };
    if (config.title_shadows) {
        title_info.shadow_color = &config.title_shadow_color;
        calculate_shadow_alpha(title_info);
    }
    else
        title_info.shadow_color = NULL;

    int error = load_font(&title_info, FILENAME_DEFAULT_FONT);
    if (error)
        log_fatal("Could not load title font");
    geo.font_height = config.titles_enabled ? TTF_FontHeight(title_info.font) : 0;
}

// A function to close subsystems and free memory before quitting
static void cleanup()
{
    // Wait until all threads have completed
    SDL_WaitThread(Slideshowhread, NULL);
    SDL_WaitThread(clock_thread, NULL);
    
#ifdef __unix__
    if (weather_thread != NULL)
        SDL_WaitThread(weather_thread, NULL);
    if (media_thread != NULL)
        SDL_WaitThread(media_thread, NULL);
    if (weather_texture != NULL)
        SDL_DestroyTexture(weather_texture);
    if (media_texture != NULL)
        SDL_DestroyTexture(media_texture);
    if (remote_pin_texture != NULL)
        SDL_DestroyTexture(remote_pin_texture);
#endif

    // Destroy the auxiliary application control window before SDL shuts down.
#ifdef __unix__
    destroy_app_overlay();
#endif

    // Destroy renderer and window
    if (vignette_texture != NULL) {
        SDL_DestroyTexture(vignette_texture);
        vignette_texture = NULL;
    }
    if (brand_texture != NULL) {
        SDL_DestroyTexture(brand_texture);
        brand_texture = NULL;
    }
    if (renderer != NULL) {
        SDL_DestroyRenderer(renderer);
        renderer = NULL;
    }
    if (window != NULL) {
        SDL_DestroyWindow(window);
        window = NULL;
    }

    // Quit subsystems
    SDL_Quit();
    IMG_Quit();
    TTF_Quit();
    quit_svg();
    if (config.background_mode == BACKGROUND_SLIDESHOW)
        quit_slideshow();

    // Close log file if open
    if (log_file != NULL)
        fclose(log_file);

    // Free dynamically allocated memory
    free(config.default_menu);
    free(config.background_image);
    free(config.title_font_path);
    free(config.exe_path);
    free(config.slideshow_directory);
    free(config.clock_font_path);
    free(config.gamepad_mappings_file);
    free(config.startup_cmd);
    free(config.quit_cmd);
    free(highlight);
    free(scroll);
    free(screensaver);
    free(clk);

    // Free menu and entry linked lists
    Entry *entry = NULL;
    Entry *tmp_entry = NULL;
    Menu *menu = config.first_menu;
    Menu *tmp_menu = NULL;
    for (size_t i = 0; i < config.num_menus; i++) {
        free(menu->name);
        entry = menu->first_entry;
        for(size_t j = 0; j < menu->num_entries; j++) {
            free(entry->title);
            free(entry->icon_path);
            free(entry->icon_selected_path);
            free(entry->cmd);
            tmp_entry = entry;
            entry = entry->next;
            free(tmp_entry);
        }
        tmp_menu = menu;
        menu = menu->next;
        free(tmp_menu);
    }

    // Free hotkey linked list
    Hotkey *tmp_hotkey = NULL;
    for(Hotkey *i = hotkeys; i != NULL; i = i->next) {
        free(tmp_hotkey);
        free(i->cmd);
        tmp_hotkey = i;
    }
    free(tmp_hotkey);

    // Free gamepad control linked list
    GamepadControl *tmp_gamepad = NULL;
    for (GamepadControl *i = gamepad_controls; i != NULL; i = i->next) {
        free(tmp_gamepad);
        free(i->cmd);
        tmp_gamepad = i;
    }
    free(tmp_gamepad);

    if (config.gamepad_enabled)
        disconnect_gamepad(-1, false, true);
}

// A function to handle key presses from keyboard
static void handle_keypress(SDL_Keysym *key)
{
    if (config.debug)
        log_debug("Key %s (#%X) detected", SDL_GetKeyName(key->sym), key->sym);

    // Check default keys
    if (key->sym == SDLK_LEFT)
        move_left();
    else if (key->sym == SDLK_RIGHT)
        move_right();
    else if (key->sym == SDLK_UP)
        move_vertical(-1);
    else if (key->sym == SDLK_DOWN)
        move_vertical(1);
    else if (key->sym == SDLK_RETURN) {
        log_debug("Selected Entry:\n"
            "Title: %s\n"
            "Icon Path: %s\n"
            "Command: %s", 
            current_entry->title, 
            current_entry->icon_path, 
            current_entry->cmd
        );
        
        execute_command(current_entry->cmd);
    }
    else if (key->sym == SDLK_BACKSPACE)
        load_back_menu(current_menu);

    //Check hotkeys
    else {
        for (Hotkey *i = hotkeys; i != NULL; i = i->next) {
            if (key->sym == i->keycode) {
                execute_command(i->cmd);
                break;
            }
        }
    }
}


#ifdef __unix__
/* Persist recently launched app titles in the user's config directory. */
static bool recent_apps_path(char *path, size_t size)
{
    const char *home = getenv("HOME");
    if (home == NULL || *home == '\0')
        return false;
    char directory[MAX_PATH_CHARS + 1];
    if (snprintf(directory, sizeof(directory), "%s/.config", home) >= (int)sizeof(directory))
        return false;
    mkdir(directory, 0700);
    if (snprintf(directory, sizeof(directory), "%s/.config/flex-launcher", home) >= (int)sizeof(directory))
        return false;
    mkdir(directory, 0700);
    return snprintf(path, size, "%s/recent-apps.txt", directory) < (int)size;
}

static void record_recent_app(const char *title)
{
    if (title == NULL || *title == '\0')
        return;
    char path[MAX_PATH_CHARS + 1];
    if (!recent_apps_path(path, sizeof(path)))
        return;
    char recent[4][256] = {{0}};
    size_t count = 0;
    FILE *file = fopen(path, "r");
    if (file != NULL) {
        char line[256];
        while (count < 4 && fgets(line, sizeof(line), file) != NULL) {
            line[strcspn(line, "\r\n")] = '\0';
            if (*line != '\0' && strcmp(line, title) != 0) {
                snprintf(recent[count], sizeof(recent[count]), "%s", line);
                count++;
            }
        }
        fclose(file);
    }
    snprintf(recent[3], sizeof(recent[3]), "%s", recent[2]);
    snprintf(recent[2], sizeof(recent[2]), "%s", recent[1]);
    snprintf(recent[1], sizeof(recent[1]), "%s", recent[0]);
    snprintf(recent[0], sizeof(recent[0]), "%s", title);
    file = fopen(path, "w");
    if (file != NULL) {
        for (size_t i = 0; i < 4; i++)
            if (*recent[i] != '\0')
                fprintf(file, "%s\n", recent[i]);
        fclose(file);
    }
}

/* Reorder the four Dashboard app slots from the persistent launch history. */
static void refresh_dashboard_recents(void)
{
    if (default_menu == NULL)
        return;
    char path[MAX_PATH_CHARS + 1];
    if (!recent_apps_path(path, sizeof(path)))
        return;
    FILE *file = fopen(path, "r");
    if (file == NULL)
        return;
    char recent[4][256] = {{0}};
    size_t count = 0;
    char line[256];
    while (count < 4 && fgets(line, sizeof(line), file) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (*line != '\0') {
            snprintf(recent[count], sizeof(recent[count]), "%s", line);
            count++;
        }
    }
    fclose(file);
    Menu *apps = get_menu("Apps");
    if (apps == NULL)
        return;

    bool menu_changed = false;
    Entry *target = default_menu->first_entry;
    for (size_t i = 0; i < count && target != NULL && i < 4; i++, target = target->next) {
        Entry *source = apps->first_entry;
        while (source != NULL && strcmp(source->title, recent[i]) != 0)
            source = source->next;
        if (source == NULL || source == target)
            continue;

        char *title = strdup(source->title);
        char *icon_path = strdup(source->icon_path);
        char *selected_path = source->icon_selected_path ? strdup(source->icon_selected_path) : NULL;
        char *command = strdup(source->cmd);
        if (title == NULL || icon_path == NULL || command == NULL) {
            free(title); free(icon_path); free(selected_path); free(command);
            continue;
        }
        free(target->title);
        free(target->icon_path);
        free(target->icon_selected_path);
        free(target->cmd);
        target->title = title;
        target->icon_path = icon_path;
        target->icon_selected_path = selected_path;
        target->cmd = command;
        target->title_offset = 0;
        menu_changed = true;
    }
    if (menu_changed) {
        for (Entry *entry = default_menu->first_entry; entry != NULL; entry = entry->next) {
            if (entry->icon) SDL_DestroyTexture(entry->icon);
            if (entry->icon_selected) SDL_DestroyTexture(entry->icon_selected);
            if (entry->title_texture) SDL_DestroyTexture(entry->title_texture);
            entry->icon = NULL;
            entry->icon_selected = NULL;
            entry->title_texture = NULL;
        }
        default_menu->rendered = false;
    }
}
#endif

// A function to quit the slideshow mode in case of error or program exit
void quit_slideshow()
{
    // Free allocated image paths
    for (int i = 0; i < slideshow->num_images; i++)
        free(slideshow->images[i]);
    free(slideshow->images);
    free(slideshow->order);
    free(slideshow);
}

// A function to initialize the slideshow background mode
static void init_slideshow()
{
    if (!directory_exists(config.slideshow_directory)) {
        log_error("Slideshow directory '%s' does not exist, "
            "Switching to color background mode",
            config.slideshow_directory
        );
        config.background_mode = BACKGROUND_COLOR;
        set_draw_color();
        return;
    }
    // Allocate and initialize slideshow struct
    slideshow = malloc(sizeof(Slideshow));
    *slideshow = (Slideshow) {
        .i = -1,
        .num_images = 0,
        .transition_surface = NULL,
        .transition_texture = NULL,
        .transition_alpha = 0.f,
        .transition_change_rate = 0.f,
        .images = NULL,
        .order = NULL
    };

    // Find background images from directory
    scan_slideshow_directory(slideshow, config.slideshow_directory);
    
    // Handle errors
    if (!slideshow->num_images) {
        log_error("No images found in slideshow directory '%s', "
            "Changing background mode to color", 
            config.slideshow_directory
        );
        config.background_mode = BACKGROUND_COLOR;
        quit_slideshow();
    } 
    else if (slideshow->num_images == 1) {
        log_error("Only one image found in slideshow directory %s"
            "Changing background mode to single image", 
            config.slideshow_directory
        );
        free(config.background_image);
        config.background_image = strdup(slideshow->images[0]);
        config.background_mode = BACKGROUND_IMAGE;
        quit_slideshow();
    }

    // Generate array of random numbers for image order, load first image
    else {
        slideshow->order = malloc(sizeof(int) * (size_t) slideshow->num_images);
        random_array(slideshow->order, slideshow->num_images);
        if (config.debug)
            debug_slideshow(slideshow);
    }
}

// A function to initialize the screensaver feature
static void init_screensaver()
{
    // Allocate memory for structure
    screensaver = malloc(sizeof(Screensaver));
    
    // Convert intensity string to float
    char intensity[PERCENT_MAX_CHARS];
    if (config.screensaver_intensity_str[0] != '\0')
        copy_string(intensity, config.screensaver_intensity_str, sizeof(intensity));
    else
        copy_string(intensity, DEFAULT_SCREENSAVER_INTENSITY, sizeof(intensity));
    size_t length = strlen(intensity);
    intensity[length - 1] = '\0';
    float percent = (float) atof(intensity);

    // Calculate alpha end value
    screensaver->alpha_end_value = 255.0f * percent / 100.0f;
    if (screensaver->alpha_end_value < 1.0f) {
        log_error("Invalid screensaver intensity value, disabling feature");
        config.screensaver_enabled = false;
        free(screensaver);
        screensaver = NULL;
        return;
    }
    else if (screensaver->alpha_end_value >= 255.0f)
        screensaver->alpha_end_value = 255.0f;

    screensaver->transition_change_rate = screensaver->alpha_end_value / ((float) SCREENSAVER_TRANSITION_TIME / (float) refresh_period);
    
    // Render texture
    SDL_Surface *surface = NULL;
    surface = SDL_CreateRGBSurfaceWithFormat(0, 
                  geo.screen_width, 
                  geo.screen_height, 
                  32,
                  SDL_PIXELFORMAT_ARGB8888
              );
    Uint32 color = SDL_MapRGBA(surface->format, 0, 0, 0, 0xFF);
    SDL_FillRect(surface, NULL, color);
    screensaver->texture = load_texture(surface);
    screensaver->alpha = 0.0f;
    SDL_SetTextureAlphaMod(screensaver->texture, 0.0f);
}

// A function to resume the slideshow after a launched application returns
static void resume_slideshow()
{
    ticks.slideshow_load = ticks.main;
}

// A function to load a menu
static int load_menu(Menu *menu, bool set_back_menu, bool reset_position)
{
    if (menu == NULL)
        return 1;

    unsigned int buttons;
    Menu *previous_menu = current_menu;

    current_menu = menu;
    menu_animation_started = SDL_GetTicks();
    log_debug("Loading menu '%s'", current_menu->name);

    // Return error if the menu doesn't contain entires
    if (current_menu->num_entries == 0 || current_menu->first_entry == NULL) {
        log_error("No valid entries found for Menu '%s'", current_menu->name);
        current_menu = previous_menu;
        return 1;
    }

    // Render the menu if not already rendered
    if (current_menu->rendered == false)
        render_buttons(current_menu);

    // Set menu properties
    if (set_back_menu)
        current_menu->back = previous_menu;

    if (reset_position) {
        current_entry = current_menu->first_entry;
        current_menu->root_entry = current_entry;
        current_menu->highlight_position = 0;
        current_menu->page = 0;
    }
    else {
        current_entry = current_menu->last_selected_entry;
        /* ResetOnBack=false must still be safe on a menu that has never
           recorded a selection (notably the first return from Apps). */
        if (current_entry == NULL) {
            current_entry = current_menu->first_entry;
            current_menu->root_entry = current_entry;
            current_menu->highlight_position = 0;
            current_menu->page = 0;
        }
    }

    const unsigned int capacity = menu_page_capacity(current_menu);
    const unsigned int page_count = DIV_ROUND_UP(current_menu->num_entries, capacity);
    if (current_menu->page >= page_count)
        current_menu->page = page_count - 1;
    buttons = current_menu->num_entries - current_menu->page * capacity;
    if (buttons > capacity)
        buttons = capacity;

    // Recalculate geometry only for entries that actually exist in the list.
    calculate_button_geometry(current_menu->root_entry, (int) buttons);
    if (config.highlight && highlight != NULL && current_entry != NULL) {
        highlight->rect.x = current_entry->icon_rect.x - config.highlight_hpadding;
        highlight->rect.y = current_entry->icon_rect.y - config.highlight_vpadding;
    }
    return 0;
}

// A function to load a menu by its name
static int load_menu_by_name(const char *menu_name, bool set_back_menu, bool reset_position)
{
    Menu *menu = get_menu(menu_name);
    return load_menu(menu, set_back_menu, reset_position);
}

static bool is_dashboard_menu(void)
{
    return current_menu != NULL && current_menu == default_menu;
}

static bool is_apps_menu(void)
{
    return current_menu != NULL && current_menu->name != NULL &&
           strcmp(current_menu->name, "Apps") == 0;
}

static bool is_shelf_menu(void)
{
    return current_menu != NULL &&
           (is_dashboard_menu() || is_apps_menu() ||
            (current_menu->name != NULL && (strcmp(current_menu->name, "Settings") == 0 ||
             strcmp(current_menu->name, "System") == 0)));
}

static unsigned int menu_page_capacity(const Menu *menu)
{
    if (menu == NULL)
        return config.max_buttons;
    if (menu == default_menu)
        return 5;
    if (menu->name != NULL &&
        (strcmp(menu->name, "Apps") == 0 ||
         strcmp(menu->name, "Settings") == 0 ||
         strcmp(menu->name, "System") == 0))
        return 12;
    return config.max_buttons;
}

// A function to calculate the layout of the buttons
static void calculate_button_geometry(Entry *entry, int buttons)
{
    int available = 0;
    for (Entry *cursor = entry; cursor != NULL && available < buttons; cursor = cursor->next)
        available++;
    geo.num_buttons = available;
    buttons = available;
    if (entry == NULL || buttons <= 0)
        return;

    /* Dashboard is a single low-profile favourites shelf. Apps and Settings
       use a four-column TV grid with generous gutters. */
    if (is_shelf_menu()) {
        const bool dashboard = is_dashboard_menu();
        const int columns = dashboard ? 5 : 4;
        const int side_margin = geo.screen_width * 5 / 100;
        const int gap = dashboard ? 30 : 24;
        /* At 1280x720 this yields ~278px-wide catalogue tiles in a 4x3 grid. */
        const int tile_height = dashboard ? MIN(132, geo.screen_height / 6)
                                          : MIN(126, geo.screen_height / 5);
        const int max_tile_width = (geo.screen_width - 2 * side_margin - (columns - 1) * gap) / columns;
        const int tile_width = dashboard ? MIN(210, max_tile_width) : max_tile_width;
        const int label_height = config.titles_enabled ? geo.font_height : 0;
        const int row_pitch = tile_height + label_height + config.title_padding + 24;
        geo.x_margin = (geo.screen_width - (columns * tile_width + (columns - 1) * gap)) / 2;
        geo.x_advance = tile_width + gap;
        if (dashboard) {
            /* Lower the favourites shelf to balance the large status header. */
            geo.y_margin = geo.screen_height * 58 / 100;
        } else {
            const int content_height = row_pitch * 2 + tile_height + label_height +
                                       config.title_padding + 16;
            const int centered_y = (geo.screen_height - content_height) / 2;
            geo.y_margin = centered_y > 48 ? centered_y : 48;
        }
        if (config.highlight) {
            highlight->rect.w = tile_width + 2 * config.highlight_hpadding;
            highlight->rect.h = tile_height + 2 * config.highlight_vpadding;
        }
        for (int i = 0; i < geo.num_buttons; i++) {
            int column = i % columns;
            int row = i / columns;
            entry->icon_rect.x = geo.x_margin + column * geo.x_advance;
            entry->icon_rect.y = geo.y_margin + row * row_pitch;
            entry->icon_rect.w = tile_width;
            entry->icon_rect.h = tile_height;
            entry->text_rect.x = entry->icon_rect.x +
                                 (entry->icon_rect.w - entry->text_rect.w) / 2;
            entry->text_rect.y = entry->icon_rect.y + tile_height + entry->title_offset +
                                 config.title_padding + 8;
            entry = entry->next;
        }
        return;
    }

    // Standard one-row submenu layout.
    geo.x_margin = (geo.screen_width - config.icon_size*buttons -
                   buttons*config.icon_spacing + config.icon_spacing) / 2;
    geo.x_advance = config.icon_size + config.icon_spacing;
    for (int i = 0; i < geo.num_buttons; i++) {
        entry->icon_rect.x = geo.x_margin + i*geo.x_advance;
        entry->icon_rect.y = geo.y_margin;
        entry->icon_rect.w = config.icon_size;
        entry->icon_rect.h = config.icon_size;
        entry->text_rect.x = entry->icon_rect.x +
                             (entry->icon_rect.w - entry->text_rect.w) / 2;
        entry->text_rect.y = entry->icon_rect.y + config.icon_size + entry->title_offset +
                             config.title_padding;
        entry = entry->next;
    }
}

// A function to render all buttons (icon and text) for a menu
static void render_buttons(Menu *menu)
{
    Entry *entry;
    int h;
    TextInfo menu_title_info = title_info;
    if (config.auto_wallpaper_theme && config.accent_text_enabled)
        menu_title_info.color = &wallpaper_subaccent;
    bool tv_shelf = menu == default_menu ||
        (menu->name != NULL &&
         (strcmp(menu->name, "Apps") == 0 || strcmp(menu->name, "Settings") == 0 ||
          strcmp(menu->name, "System") == 0));
    /* Long labels must not silently become smaller than their neighbours. */
    if (tv_shelf)
        menu_title_info.oversize_mode = OVERSIZE_TRUNCATE;

    for (entry = menu->first_entry; entry != NULL; entry = entry->next) {
        entry->icon = load_icon_texture_from_file(entry->icon_path);
        entry->icon_selected = (entry->icon_selected_path != NULL) ? load_icon_texture_from_file(entry->icon_selected_path) : NULL;
        if (config.titles_enabled) {
            entry->title_texture = render_text_texture(entry->title, &menu_title_info, &entry->text_rect, &h);
            if (menu_title_info.oversize_mode == OVERSIZE_SHRINK && h != geo.font_height)
                entry->title_offset = (geo.font_height - h) / 2;
        }
    }
    menu->rendered = true;
}

// A function to move the selection left when clicked by user
static void move_left()
{
    /* On Apps, the left edge of every row is a direct route back home. */
    if (is_apps_menu()) {
        const unsigned int index = current_menu->page * menu_page_capacity(current_menu) +
                                   current_menu->highlight_position;
        if (index % 4 == 0) {
            load_back_menu(current_menu);
            return;
        }
    }
    if (is_shelf_menu()) {
        unsigned int index = current_menu->page * menu_page_capacity(current_menu) +
                             current_menu->highlight_position;
        const unsigned int columns = is_dashboard_menu() ? 5 : 4;
        if (index % columns == 0)
            return;
    }

    // If we are not in leftmost position, move highlight left
    if (current_menu->highlight_position > 0) {
        if (config.highlight)
            highlight->rect.x -= geo.x_advance;
        current_menu->highlight_position--;
        current_entry = current_entry->previous;
    }

    // If we are in leftmost position...
    else if (current_menu->highlight_position == 0 && (current_menu->page > 0 || config.wrap_entries)) {
        unsigned int buttons;
        current_entry = current_entry->previous;

        // Load the previous page if there is a valid previous entry
        if (current_entry) {
            buttons = menu_page_capacity(current_menu);
            current_menu->root_entry = advance_entries(current_menu->root_entry, (int) buttons, DIRECTION_LEFT);
            current_menu->page--;
        }

        // If the user has the wrap entries setting, select the last entry in the menu
        else {
            current_entry = advance_entries(current_menu->first_entry, (int) current_menu->num_entries - 1, DIRECTION_RIGHT);
            unsigned int num_pages = DIV_ROUND_UP(current_menu->num_entries, menu_page_capacity(current_menu));
            current_menu->root_entry = advance_entries(current_menu->root_entry,
                (int) ((num_pages - 1 - current_menu->page) * menu_page_capacity(current_menu)),
                DIRECTION_RIGHT
            );
            current_menu->page = num_pages - 1;
            buttons = current_menu->num_entries - current_menu->page * menu_page_capacity(current_menu);
        }

        calculate_button_geometry(current_menu->root_entry, (int) buttons);
        if (config.highlight) {
            highlight->rect.x = current_entry->icon_rect.x - config.highlight_hpadding;
            highlight->rect.y = current_entry->icon_rect.y - config.highlight_vpadding;
        }
        current_menu->highlight_position = buttons - 1;
    }
}

// A function to move the selection right when clicked by the user
static void move_right()
{
    if (is_dashboard_menu() && current_menu->highlight_position == 4) {
        /* Preserve the Dashboard focus before opening Apps so Back can
           restore it even when this is the first menu opened after launch. */
        current_menu->last_selected_entry = current_entry;
        load_menu_by_name("Apps", true, true);
        return;
    }

    if (is_shelf_menu()) {
        const unsigned int capacity = menu_page_capacity(current_menu);
        const unsigned int index = current_menu->page * capacity +
                                   current_menu->highlight_position;
        if (index + 1 >= current_menu->num_entries)
            return;

        /* Horizontal movement is linear across the 4-column grid. A page
           changes only after all twelve cells on the current page are used. */
        const unsigned int next_index = index + 1;
        const unsigned int next_page = next_index / capacity;
        if (next_page != current_menu->page) {
            current_menu->page = next_page;
            current_menu->root_entry = advance_entries(current_menu->first_entry,
                                                        (int)(next_page * capacity),
                                                        DIRECTION_RIGHT);
            current_menu->highlight_position = 0;
            current_entry = current_menu->root_entry;
            const unsigned int remaining = current_menu->num_entries - next_page * capacity;
            calculate_button_geometry(current_menu->root_entry,
                                       (int)(remaining > capacity ? capacity : remaining));
        } else {
            current_menu->highlight_position++;
            current_entry = current_entry->next;
        }
        if (config.highlight) {
            highlight->rect.x = current_entry->icon_rect.x - config.highlight_hpadding;
            highlight->rect.y = current_entry->icon_rect.y - config.highlight_vpadding;
        }
        return;
    }

    if ((int) current_menu->highlight_position < geo.num_buttons - 1) {
        if (config.highlight)
            highlight->rect.x += geo.x_advance;
        current_menu->highlight_position++;
        current_entry = current_entry->next;
    } else if (current_menu->highlight_position + current_menu->page * config.max_buttons <
               current_menu->num_entries - 1) {
        unsigned int buttons = current_menu->num_entries -
                               (current_menu->page + 1) * config.max_buttons;
        if (buttons > config.max_buttons) buttons = config.max_buttons;
        current_entry = current_entry->next;
        current_menu->root_entry = current_entry;
        calculate_button_geometry(current_menu->root_entry, (int)buttons);
        current_menu->page++;
        current_menu->highlight_position = 0;
        if (config.highlight) {
            highlight->rect.x = current_entry->icon_rect.x - config.highlight_hpadding;
            highlight->rect.y = current_entry->icon_rect.y - config.highlight_vpadding;
        }
    }
}

// Move between home shelves without changing the horizontal selection model.
static void move_vertical(int direction)
{
    if (!is_shelf_menu() || direction == 0)
        return;

    const unsigned int capacity = menu_page_capacity(current_menu);
    const unsigned int columns = is_dashboard_menu() ? 5 : 4;
    const unsigned int index = current_menu->page * capacity +
                               current_menu->highlight_position;
    const unsigned int row_start = (index / columns) * columns;
    const unsigned int row_end = row_start + columns;
    unsigned int target;

    if (direction < 0) {
        if (index < columns) return;
        target = index - columns;
    } else {
        target = index + columns;
        if (target >= current_menu->num_entries) return;
        /* Clamp to the last item in the destination row when it is partial. */
        if (target >= row_end + columns)
            return;
    }

    const unsigned int target_page = target / capacity;
    const unsigned int page_start = target_page * capacity;
    const unsigned int visible = current_menu->num_entries - page_start < capacity
                               ? current_menu->num_entries - page_start : capacity;
    current_menu->page = target_page;
    current_menu->root_entry = advance_entries(current_menu->first_entry,
                                                (int)page_start, DIRECTION_RIGHT);
    current_menu->highlight_position = target - page_start;
    current_entry = advance_entries(current_menu->root_entry,
                                    (int)current_menu->highlight_position,
                                    DIRECTION_RIGHT);
    calculate_button_geometry(current_menu->root_entry, (int)visible);
    if (config.highlight) {
        highlight->rect.x = current_entry->icon_rect.x - config.highlight_hpadding;
        highlight->rect.y = current_entry->icon_rect.y - config.highlight_vpadding;
    }
}

// A function to load a submenu
static void load_submenu(const char *submenu)
{
    current_menu->last_selected_entry = current_entry;
    load_menu_by_name(submenu, true, true);
}

// A function to load the previous menu
static void load_back_menu(Menu *menu)
{
    if (menu == NULL)
        return;

    /* Some configurations can start directly in Apps without a parent menu. */
    Menu *destination = menu->back;
    if (destination == NULL && menu != default_menu)
        destination = default_menu;
    if (destination != NULL)
        load_menu(destination, false, config.reset_on_back);
}

// A function to update the screen with all visible textures
static void draw_screen()
{
    // Draw background
    SDL_RenderClear(renderer);
    if (!(state.application_launching && config.on_launch == ON_LAUNCH_BLANK)) {
        if (config.background_mode == BACKGROUND_IMAGE || config.background_mode == BACKGROUND_SLIDESHOW)
            SDL_RenderCopy(renderer, background_texture, NULL, NULL);

        if (config.background_mode == BACKGROUND_SLIDESHOW && state.slideshow_transition)
            SDL_RenderCopy(renderer, slideshow->transition_texture, NULL, NULL);

        // Draw background overlay
        if (config.background_overlay)
            SDL_RenderCopy(renderer, background_overlay, NULL, NULL);

        // Apply subtle vignette over the wallpaper, beneath all launcher text and icons.
        if (vignette_texture != NULL)
            SDL_RenderCopy(renderer, vignette_texture, NULL, NULL);

        // Draw scroll indicators
        if (config.scroll_indicators &&
        (current_menu->page*menu_page_capacity(current_menu) + (unsigned int) geo.num_buttons) <= (current_menu->num_entries - 1))
            SDL_RenderCopy(renderer, scroll->texture, NULL, &scroll->rect_right);

        if (config.scroll_indicators && current_menu->page > 0)
            SDL_RenderCopyEx(renderer, scroll->texture, NULL, &scroll->rect_left, 0, NULL, SDL_FLIP_HORIZONTAL);

        /* Dashboard status header: one deliberate information surface above
           the favourites shelf, with clock, date, weather and remote PIN aligned. */
        if (is_dashboard_menu()) {
            SDL_Rect header = {
                geo.screen_width * 5 / 100,
                geo.screen_height * 5 / 100,
                geo.screen_width * 90 / 100,
                geo.screen_height * 34 / 100
            };
            draw_material_card(header);

            if (config.clock_enabled && clk != NULL) {
                SDL_Rect time_rect = clk->time_rect;
                SDL_Rect date_rect = clk->date_rect;
                /* Scale the clock typography to keep the date compact and crisp. */
                time_rect.w = time_rect.w * 82 / 100;
                time_rect.h = time_rect.h * 82 / 100;
                time_rect.x = header.x + 30;
                time_rect.y = header.y + 18;
                date_rect.w = date_rect.w * 58 / 100;
                date_rect.h = date_rect.h * 58 / 100;
                date_rect.x = header.x + 34;
                date_rect.y = time_rect.y + time_rect.h + 2;
                SDL_RenderCopy(renderer, clk->time_texture, NULL, &time_rect);
                if (config.clock_show_date)
                    SDL_RenderCopy(renderer, clk->date_texture, NULL, &date_rect);
            }
#ifdef __unix__
            /* Weather and PIN occupy a dedicated right-hand column, never
               sharing the date's baseline or clipping into the clock. */
            const int status_x = header.x + header.w * 58 / 100;
            const int status_top = header.y + header.h / 2;
            if (weather_texture != NULL) {
                SDL_Rect status_rect = { status_x, status_top,
                                         weather_rect.w, weather_rect.h };
                SDL_RenderCopy(renderer, weather_texture, NULL, &status_rect);
            }
            if (remote_pin_texture != NULL) {
                SDL_Rect pin_rect = { status_x, status_top + remote_pin_rect.h + 16,
                                      remote_pin_rect.w, remote_pin_rect.h };
                SDL_RenderCopy(renderer, remote_pin_texture, NULL, &pin_rect);
            }
            if (media_texture != NULL) {
                const int max_width = header.w * 52 / 100;
                SDL_Rect source = { 0, 0, media_rect.w < max_width ? media_rect.w : max_width,
                                    media_rect.h };
                SDL_Rect destination = { header.x + 34,
                    header.y + header.h - media_rect.h - 14,
                    source.w, media_rect.h };
                SDL_RenderCopy(renderer, media_texture, &source, &destination);
            }
#endif
            if (brand_texture != NULL) {
                SDL_Rect brand = { header.x + header.w - brand_rect.w - 30,
                                   header.y + 24, brand_rect.w, brand_rect.h };
                SDL_RenderCopy(renderer, brand_texture, NULL, &brand);
            }
        }

        // Material 3 app surfaces: calm, rounded containers beneath each tile.
        Entry *card_entry = current_menu->root_entry;
        for (int i = 0; i < geo.num_buttons && card_entry != NULL; i++) {
            int title_height = config.titles_enabled ? card_entry->text_rect.h : 0;
            SDL_Rect card = {
                card_entry->icon_rect.x - 8,
                card_entry->icon_rect.y - 8,
                card_entry->icon_rect.w + 16,
                card_entry->icon_rect.h + title_height + config.title_padding + 16
            };
            draw_material_card(card);
            card_entry = card_entry->next;
        }

        // Shelf focus uses a restrained warm outline instead of the legacy blue glow.
        if (config.highlight && highlight != NULL && current_entry != NULL) {
            if (is_shelf_menu()) {
                SDL_Rect focus = {
                    current_entry->icon_rect.x - 8,
                    current_entry->icon_rect.y - 8,
                    current_entry->icon_rect.w + 16,
                    current_entry->icon_rect.h +
                        (config.titles_enabled ? current_entry->text_rect.h : 0) +
                        config.title_padding + 16
                };
                SDL_SetRenderDrawColor(renderer, 224, 211, 255, 235);
                for (int inset = 0; inset < 2; inset++) {
                    SDL_Rect outline = { focus.x + inset, focus.y + inset,
                                         focus.w - inset * 2, focus.h - inset * 2 };
                    SDL_RenderDrawRect(renderer, &outline);
                }
            } else {
                SDL_RenderCopy(renderer, highlight->texture, NULL, &highlight->rect);
            }
        }

        // Draw buttons
        Entry *entry = current_menu->root_entry;
        SDL_Texture *icon;
        Uint32 animation_elapsed = SDL_GetTicks() - menu_animation_started;
        for (int i = 0; i < geo.num_buttons; i++) {
            icon = (entry->icon_selected != NULL && i == (int) current_menu->highlight_position) ? entry->icon_selected : entry->icon;
            Uint32 item_elapsed = animation_elapsed > (Uint32)(i * 42) ? animation_elapsed - (Uint32)(i * 42) : 0;
            float progress = item_elapsed >= 260 ? 1.0f : (float)item_elapsed / 260.0f;
            float eased = 1.0f - (1.0f - progress) * (1.0f - progress) * (1.0f - progress);
            Uint8 alpha = (Uint8)(255.0f * eased);
            float scale = 0.94f + 0.06f * eased;
            /* Selected tile gets a restrained spring/bounce animation.
               While an application starts, the same pulse acts as a loading cue. */
            if (i == (int)current_menu->highlight_position) {
                float phase = (float)(SDL_GetTicks() % 1400) / 1400.0f;
                float bounce = SDL_fabsf(SDL_sinf(phase * 6.2831853f));
                scale *= 1.0f + (state.application_launching ? 0.045f : 0.015f) * bounce;
            }
            SDL_Rect animated_icon;
            if (is_shelf_menu()) {
                int logo_size = MIN(entry->icon_rect.h - 18, 76);
                animated_icon.w = (int)(logo_size * scale);
                animated_icon.h = (int)(logo_size * scale);
                animated_icon.x = entry->icon_rect.x +
                                  (entry->icon_rect.w - animated_icon.w) / 2;
                animated_icon.y = entry->icon_rect.y +
                                  (entry->icon_rect.h - animated_icon.h) / 2;
            } else {
                animated_icon = entry->icon_rect;
                animated_icon.w = (int)(entry->icon_rect.w * scale);
                animated_icon.h = (int)(entry->icon_rect.h * scale);
                animated_icon.x += (entry->icon_rect.w - animated_icon.w) / 2;
                animated_icon.y += (entry->icon_rect.h - animated_icon.h) / 2;
            }
            SDL_SetTextureAlphaMod(icon, alpha);
            SDL_RenderCopy(renderer, icon, NULL, &animated_icon);
            SDL_SetTextureAlphaMod(icon, 255);
            if (config.titles_enabled) {
                SDL_SetTextureAlphaMod(entry->title_texture, alpha);
                SDL_RenderCopy(renderer, entry->title_texture, NULL, &entry->text_rect);
                SDL_SetTextureAlphaMod(entry->title_texture, 255);
            }
            entry = entry-> next;
        }

        // Ambient screensaver: dim the wallpaper and show a softly drifting clock.
        if (state.screensaver_active) {
            SDL_RenderCopy(renderer, screensaver->texture, NULL, NULL);
            if (clk != NULL && clk->time_texture != NULL) {
                const float phase = (float)ticks.main / 8000.0f;
                const int drift_x = (int)(SDL_sinf(phase) * 22.0f);
                const int drift_y = (int)(SDL_cosf(phase * 0.72f) * 12.0f);
                SDL_Rect ambient_time = {
                    (geo.screen_width - clk->time_rect.w * 2) / 2 + drift_x,
                    geo.screen_height / 2 - clk->time_rect.h,
                    clk->time_rect.w * 2,
                    clk->time_rect.h * 2
                };
                SDL_RenderCopy(renderer, clk->time_texture, NULL, &ambient_time);
                if (config.clock_show_date && clk->date_texture != NULL) {
                    SDL_Rect ambient_date = {
                        (geo.screen_width - clk->date_rect.w * 3 / 2) / 2 + drift_x,
                        ambient_time.y + ambient_time.h + 18 + drift_y,
                        clk->date_rect.w * 3 / 2,
                        clk->date_rect.h * 3 / 2
                    };
                    SDL_RenderCopy(renderer, clk->date_texture, NULL, &ambient_date);
                }
#ifdef __unix__
                if (weather_texture != NULL) {
                    SDL_Rect ambient_weather = {
                        (geo.screen_width - weather_rect.w * 3 / 2) / 2 - drift_x,
                        geo.screen_height * 3 / 4 + drift_y,
                        weather_rect.w * 3 / 2,
                        weather_rect.h * 3 / 2
                    };
                    SDL_RenderCopy(renderer, weather_texture, NULL, &ambient_weather);
                }
#endif
            }
        }
    }
    else
        SDL_RenderFillRect(renderer, NULL);

    // Output to screen
    SDL_RenderPresent(renderer);
    if (!config.vsync) {
        Uint32 elapsed = SDL_GetTicks() - ticks.main;
        if (elapsed < refresh_period)
            SDL_Delay(refresh_period - elapsed);
    }
}


#ifdef __unix__
/* Store user wallpaper selection outside /usr/share so package upgrades preserve it. */
static bool wallpaper_settings_path(char *path, size_t size)
{
    const char *home = getenv("HOME");
    if (home == NULL || *home == '\0')
        return false;
    char directory[MAX_PATH_CHARS + 1];
    if (snprintf(directory, sizeof(directory), "%s/.config", home) >= (int) sizeof(directory))
        return false;
    mkdir(directory, 0700);
    if (snprintf(directory, sizeof(directory), "%s/.config/flex-launcher", home) >= (int) sizeof(directory))
        return false;
    mkdir(directory, 0700);
    return snprintf(path, size, "%s/wallpaper.path", directory) < (int) size;
}

static void load_saved_wallpaper(void)
{
    char path[MAX_PATH_CHARS + 1];
    char image[MAX_PATH_CHARS + 1];
    if (!wallpaper_settings_path(path, sizeof(path)))
        return;
    FILE *file = fopen(path, "r");
    if (file == NULL)
        return;
    if (fgets(image, sizeof(image), file) != NULL) {
        image[strcspn(image, "\r\n")] = '\0';
        if (*image != '\0' && file_exists(image)) {
            free(config.background_image);
            config.background_image = strdup(image);
            config.background_mode = BACKGROUND_IMAGE;
        }
    }
    fclose(file);
}

static int weather_fetch_thread(void *data)
{
    UNUSED(data);
    char output[256] = {0};
    FILE *pipe = popen(
        "city_file=\"${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher/weather.city\"; "
        "city=$(cat \"$city_file\" 2>/dev/null || true); "
        "if [ -z \"$city\" ]; then city=$(curl -fsS --max-time 4 https://ipapi.co/city/ 2>/dev/null || true); fi; "
        "if [ -n \"$city\" ]; then "
        "encoded=$(python3 -c 'import sys,urllib.parse; print(urllib.parse.quote(sys.argv[1]))' \"$city\"); "
        "curl -fsS --max-time 8 \"https://wttr.in/$encoded?format=%l|%t|%C\" 2>/dev/null; "
        "else curl -fsS --max-time 8 'https://wttr.in/?format=%l|%t|%C' 2>/dev/null; fi", "r");
    if (pipe != NULL) {
        if (fgets(output, sizeof(output), pipe) != NULL)
            output[strcspn(output, "\r\n")] = '\0';
        pclose(pipe);
    }
    if (output[0] != '\0')
        copy_string(weather_result, output, sizeof(weather_result));
    else
        copy_string(weather_result, "Weather unavailable", sizeof(weather_result));
    SDL_AtomicSet(&weather_ready, 1);
    return 0;
}

static void start_weather_update(void)
{
    if (weather_thread == NULL && (weather_last_update == 0 ||
        SDL_GetTicks() - weather_last_update > 900000)) {
        SDL_AtomicSet(&weather_ready, 0);
        weather_thread = SDL_CreateThread(weather_fetch_thread, "Weather", NULL);
        weather_last_update = SDL_GetTicks();
    }
}

static int media_fetch_thread(void *data)
{
    UNUSED(data);
    char output[256] = {0};
    FILE *pipe = popen("timeout 2s playerctl metadata --format '{{artist}} — {{title}}' 2>/dev/null", "r");
    if (pipe != NULL) {
        if (fgets(output, sizeof(output), pipe) != NULL)
            output[strcspn(output, "\r\n")] = '\0';
        pclose(pipe);
    }
    copy_string(media_result, output, sizeof(media_result));
    SDL_AtomicSet(&media_ready, 1);
    return 0;
}

static void update_media_widget(void)
{
    if (!config.music_widget_enabled)
        return;
    if (media_thread == NULL && (media_last_update == 0 ||
        SDL_GetTicks() - media_last_update > 5000)) {
        SDL_AtomicSet(&media_ready, 0);
        media_thread = SDL_CreateThread(media_fetch_thread, "Media Widget", NULL);
        media_last_update = SDL_GetTicks();
    }
    if (media_thread != NULL && SDL_AtomicGet(&media_ready)) {
        SDL_WaitThread(media_thread, NULL);
        media_thread = NULL;
        if (media_texture != NULL) {
            SDL_DestroyTexture(media_texture);
            media_texture = NULL;
        }
        if (media_result[0] != '\0') {
            SDL_Color color = { 218, 226, 239, 235 };
            SDL_Surface *surface = TTF_RenderUTF8_Blended(title_info.font, media_result, color);
            if (surface != NULL) {
                media_texture = SDL_CreateTextureFromSurface(renderer, surface);
                media_rect.w = surface->w;
                media_rect.h = surface->h;
                SDL_FreeSurface(surface);
            }
        }
    }
}

static void update_weather(void)
{
    start_weather_update();
    if (weather_thread != NULL && SDL_AtomicGet(&weather_ready)) {
        SDL_WaitThread(weather_thread, NULL);
        weather_thread = NULL;
        if (weather_texture != NULL)
            SDL_DestroyTexture(weather_texture);
        SDL_Color color = {255, 242, 247, 255};
        SDL_Surface *surface = TTF_RenderUTF8_Blended(title_info.font, weather_result, color);
        if (surface != NULL) {
            weather_texture = SDL_CreateTextureFromSurface(renderer, surface);
            weather_rect.w = surface->w;
            weather_rect.h = surface->h;
            SDL_FreeSurface(surface);
        }
    }
}

static void choose_wallpaper(void)
{
    char selected[MAX_PATH_CHARS + 1] = {0};
    char settings_path[MAX_PATH_CHARS + 1];
    SDL_HideWindow(window);
    FILE *picker = popen("zenity --file-selection --title='Choose wallpaper' --file-filter='Image files | *.png *.jpg *.jpeg *.webp *.bmp'", "r");
    if (picker == NULL) {
        SDL_ShowWindow(window);
        log_error("Could not start wallpaper picker (install zenity)");
        return;
    }
    if (fgets(selected, sizeof(selected), picker) != NULL)
        selected[strcspn(selected, "\r\n")] = '\0';
    int picker_status = pclose(picker);
    SDL_ShowWindow(window);
    SDL_RaiseWindow(window);
    if (picker_status != 0 || *selected == '\0')
        return;

    SDL_Texture *new_background = load_texture_from_file(selected);
    if (new_background == NULL)
        return;

    if (config.background_mode == BACKGROUND_SLIDESHOW)
        quit_slideshow();
    if (background_texture != NULL)
        SDL_DestroyTexture(background_texture);
    background_texture = new_background;
    free(config.background_image);
    config.background_image = strdup(selected);
    config.background_mode = BACKGROUND_IMAGE;
    set_draw_color();

    update_wallpaper_palette(selected);
    invalidate_menu_textures();
    if (current_menu != NULL)
        load_menu(current_menu, false, false);

    if (wallpaper_settings_path(settings_path, sizeof(settings_path))) {
        FILE *file = fopen(settings_path, "w");
        if (file != NULL) {
            fprintf(file, "%s\n", selected);
            fclose(file);
        }
        else
            log_error("Could not save wallpaper setting to %s", settings_path);
    }
}
#else
static void load_saved_wallpaper(void) {}
static void choose_wallpaper(void) {}
#endif

// A function to execute the user's command
static void execute_command(const char *command)
{
    // Copy command into separate buffer
    char *cmd = strdup(command);

    // Parse special commands
    if (cmd[0] == ':') {
        char *delimiter = " ";
        char *special_command = strtok(cmd, delimiter);
        if (!strcmp(special_command, SCMD_SUBMENU)) {
            char *submenu = strtok(NULL, "");
            if (submenu != NULL)
                load_submenu(submenu);
        }
        else if (!strcmp(special_command, SCMD_FORK)) {
            char *fork_command = strtok(NULL, "");
            if (fork_command != NULL)
                start_process(fork_command, false);
        }
        else if (!strcmp(special_command, SCMD_LEFT))
            move_left();
        else if (!strcmp(special_command, SCMD_RIGHT))
            move_right();
        else if (!strcmp(special_command, SCMD_UP))
            move_vertical(-1);
        else if (!strcmp(special_command, SCMD_DOWN))
            move_vertical(1);
        else if (!strcmp(special_command, SCMD_SELECT))
            execute_command(current_entry->cmd);
        else if (!strcmp(special_command, SCMD_HOME))
            load_menu(default_menu, false, true);
        else if (!strcmp(special_command, SCMD_BACK)) {
#ifdef __unix__
            if (state.application_running)
                start_process("wmctrl -c :ACTIVE:", false);
            else
#endif
                load_back_menu(current_menu);
        }
        else if (!strcmp(special_command, SCMD_QUIT))
            quit(EXIT_SUCCESS);
        else if (!strcmp(special_command, SCMD_SHUTDOWN)) {
            const SDL_MessageBoxButtonData buttons[] = {
                { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Cancel" },
                { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Shut down" }
            };
            const SDL_MessageBoxData message = {
                SDL_MESSAGEBOX_WARNING, window, "Confirm shutdown",
                "The computer will shut down. Save your work first.",
                2, buttons, NULL
            };
            int selected = 0;
            if (SDL_ShowMessageBox(&message, &selected) == 0 && selected == 1)
                scmd_shutdown();
        }
        else if (!strcmp(special_command, SCMD_RESTART))
            scmd_restart();
        else if (!strcmp(special_command, SCMD_SLEEP))
            scmd_sleep();
        else if (!strcmp(special_command, SCMD_WALLPAPER))
            choose_wallpaper();
        else if (!strcmp(special_command, ":desktop"))
            start_process("wmctrl -k on", false);
    }

    // Launch external application
    else {
        SDL_Delay(50);
        if (start_process(cmd, true)) {
#ifdef __unix__
            record_recent_app(current_entry->title);
#endif
            state.application_launching = true;
            ticks.application_launched = ticks.main;
            if (config.on_launch == ON_LAUNCH_BLANK)
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0xFF);
            else if (config.on_launch == ON_LAUNCH_QUIT)
                quit(EXIT_SUCCESS);
        }
    }
    free(cmd);
}

// A function to initialize the gamepad struct
static void init_gamepad(Gamepad **gamepad, int device_index)
{
    *gamepad = malloc(sizeof(Gamepad));
    **gamepad = (Gamepad) {
        .device_index = device_index,
        .id = (int) SDL_JoystickGetDeviceInstanceID(device_index),
        .controller = NULL,
        .next = NULL,
        .previous = NULL,
    };
}

// A function to open the SDL controller
static void open_controller(Gamepad *gamepad, bool raise_error)
{
    gamepad->controller = SDL_GameControllerOpen(gamepad->device_index);
    if (gamepad->controller == NULL) {
        if (raise_error)
            log_error("Could not open gamepad at device index %i", config.gamepad_device);
        return;
    }
    if (config.debug && raise_error) {
        char *mapping = SDL_GameControllerMapping(gamepad->controller);
        log_debug("Gamepad Mapping:\n%s", mapping);
        SDL_free(mapping);
    }
}

// A function to connect gamepad(s)
static void connect_gamepad(int device_index, bool open, bool raise_error)
{
    if (device_index >= 0) {
        Gamepad *gamepad = NULL;
        for (gamepad = gamepads; gamepad != NULL; gamepad = gamepad->next) {
            if (gamepad->id == device_index)
                break;
        }
        if (gamepad == NULL) {
            init_gamepad(&gamepad, device_index);
            if (gamepads == NULL)
                gamepads = gamepad;

            // Add to end of the linked list
            else {
                Gamepad *i;
                for (i = gamepads; i->next != NULL; i = i->next);
                i->next = gamepad;
                gamepad->previous = i;
            }
        }
        if (open)
            open_controller(gamepad, raise_error);
    }
    else if (open) {
        for (Gamepad *i = gamepads; i != NULL; i = i->next)
            open_controller(i, raise_error);
    }
}

// A function to disconnect gamepad(s)
static void disconnect_gamepad(int id, bool disconnect, bool remove)
{
    for (Gamepad *i = gamepads; i != NULL;) {
        if (id < 0 || i->id == id) {
            if (disconnect)
                SDL_GameControllerClose(i->controller);
            if (remove) {
                if (i->next != NULL)
                    i->next->previous = i->previous;
                if (i->previous != NULL)
                    i->previous->next = i->next;
                if (i == gamepads)
                    gamepads = i->next;
                Gamepad *tmp = i->next;
                free(i);
                i = tmp;
            }
            else {
                i->controller = NULL;
                i = i->next;
            }
        }
        else
            i = i->next;
    }
}

// A function to poll the connected gamepad for commands
static void poll_gamepad()
{
    int value_multiplier; // Handles positive or negative axis
    bool pressed;
    for (GamepadControl *i = gamepad_controls; i != NULL; i = i->next) {
        // While an external application is active, only allow the Back mapping.
        if (state.application_running && strcmp(i->cmd, SCMD_BACK) != 0) {
            i->repeat = 0;
            continue;
        }
        pressed = false;
        for (Gamepad *gamepad = gamepads; gamepad != NULL; gamepad = gamepad->next) {

            // Check if axis value exceeds dead zone
            if (i->type == TYPE_AXIS_POS || i->type == TYPE_AXIS_NEG) {
                if (i->type == TYPE_AXIS_POS)
                    value_multiplier = 1;
                else if (i->type == TYPE_AXIS_NEG)
                    value_multiplier = -1;
                if (value_multiplier*SDL_GameControllerGetAxis(gamepad->controller, i->index) > GAMEPAD_DEADZONE) {
                    i->repeat++;
                    pressed = true;
                    break;
                }
            }

            // Check buttons
            else if (i->type == TYPE_BUTTON) {
                if (SDL_GameControllerGetButton(gamepad->controller, i->index)) {
                    i->repeat++;
                    pressed = true;
                    break;
                }
            }
        }
        if (!pressed) {
            i->repeat = 0;
            continue;
        }

        // Execute command if first press or valid repeat
        if (i->repeat == 1) {
            log_debug("Gamepad %s detected", i->label);
            ticks.last_input = ticks.main;
            execute_command(i->cmd);
        }
        else if (i->repeat == delay_period) {
            ticks.last_input = ticks.main;
            execute_command(i->cmd);
            i->repeat -= repeat_period;
        }
    }
}

// A function to update the slideshow
static void update_slideshow()
{
    // If image duration time has elapsed, load the next image and start the transition
    if (!state.slideshow_transition && (ticks.main - ticks.slideshow_load > config.slideshow_image_duration) &&
    !state.slideshow_paused) {
        
        // Render the new background image in a separate thread so we don't block the main thread
        if (!state.slideshow_background_rendering && !state.slideshow_background_ready) {
            Slideshowhread = SDL_CreateThread(load_next_slideshow_background_async, "Slideshow Thread", (void*) slideshow);
            state.slideshow_background_rendering = true;
        }

        // Convert background to texture after the rendering thread has completed
        else if (state.slideshow_background_ready) {
            SDL_WaitThread(Slideshowhread, NULL);
            Slideshowhread = NULL;
            if (config.slideshow_transition_time > 0) {
                slideshow->transition_texture = load_texture(slideshow->transition_surface);
                SDL_SetTextureAlphaMod(slideshow->transition_texture, 0);
                state.slideshow_transition = true;
            }
            else {
                SDL_DestroyTexture(background_texture);
                background_texture = load_texture(slideshow->transition_surface);
                ticks.slideshow_load = ticks.main;
            }
        slideshow->transition_surface = NULL;
        state.slideshow_background_ready = false;
        }
    }
    else if (state.slideshow_transition) {
        
        // Increase the transparency
        slideshow->transition_alpha += slideshow->transition_change_rate;
        
        // If transition is done, destroy old background and replace it with the new one
        if (slideshow->transition_alpha >= 255.0f) {
            SDL_SetTextureAlphaMod(slideshow->transition_texture, 0xFF);
            slideshow->transition_alpha = 0.0f;
            SDL_DestroyTexture(background_texture);
            background_texture = slideshow->transition_texture;
            slideshow->transition_texture = NULL;
            state.slideshow_transition = false;
            ticks.slideshow_load = ticks.main;
        }
        else
            SDL_SetTextureAlphaMod(slideshow->transition_texture, (Uint8) slideshow->transition_alpha);
    }
}

// A function to update the screensaver
static void update_screensaver()
{
    // Activate the screensaver if the launcher has been idle for the required time
    if (!state.screensaver_active && ticks.main - ticks.last_input > config.screensaver_idle_time) {
        state.screensaver_active = true;
        state.screensaver_transition = true;
        if (config.background_mode == BACKGROUND_SLIDESHOW && config.screensaver_pause_slideshow)
            state.slideshow_paused = true;
    }
    else {

        // Transition the screen to dark
        if (state.screensaver_transition) {
            screensaver->alpha += screensaver->transition_change_rate;
            if (screensaver->alpha >= screensaver->alpha_end_value) {
                SDL_SetTextureAlphaMod(screensaver->texture, (Uint8) screensaver->alpha_end_value);
                state.screensaver_transition = false;
            }
            else
                SDL_SetTextureAlphaMod(screensaver->texture, (Uint8) screensaver->alpha);
        }

        // User has pressed input, deactivate the screensaver
        if (state.screensaver_active && ticks.last_input == ticks.main) {
            SDL_SetTextureAlphaMod(screensaver->texture, 0);
            screensaver->alpha = 0.0f;
            state.screensaver_active = false;
            state.screensaver_transition = false;
            if (config.background_mode == BACKGROUND_SLIDESHOW) {
                state.slideshow_paused = false;
                
                // Reset the slideshow time so we don't have a transition immediately 
                // after coming out of screensaver mode
                ticks.slideshow_load = ticks.main;
            }
        }
    }
}

// A function to update the clock display
static void update_clock(bool block)
{
    if (ticks.main - ticks.clock_update > CLOCK_UPDATE_PERIOD) {
        if (!state.clock_rendering) {

            // Check to see if the time has changed
            get_time(clk);
            if (clk->render_time) {
                state.clock_rendering = true;
                if (block)
                    render_clock(clk);
                else
                    clock_thread = SDL_CreateThread(render_clock_async, "Clock Thread", (void*) clk); 
            }
            else
                ticks.clock_update = ticks.main;
        }

        // Render texture
        if (state.clock_ready) {
            SDL_WaitThread(clock_thread, NULL);
            clock_thread = NULL;
            SDL_DestroyTexture(clk->time_texture);
            clk->time_texture = load_texture(clk->time_surface);
            clk->time_surface = NULL;
            if (clk->render_date) {
                SDL_DestroyTexture(clk->date_texture);
                clk->date_texture = load_texture(clk->date_surface);
                clk->date_surface = NULL;
            }
            ticks.clock_update = ticks.main;
            clk->render_time = false;
            clk->render_date = false;
            state.clock_rendering = false;
            state.clock_ready = false;
        }
    }
}

static inline void pre_launch()
{
// Keep gamepad controllers open while external applications are active.
// This allows the launcher to receive the configured Back button.

// Initialize exit hotkey for Windows
#ifdef _WIN32
    if (has_exit_hotkey())
        SDL_EventState(SDL_SYSWMEVENT, SDL_ENABLE);
#endif
}

static inline void post_launch()
{
    // Rebaseline the timing after the program is done
    ticks.main = SDL_GetTicks();
    ticks.last_input = ticks.main;

    // Refresh Dashboard favourites from the persistent launch history.
#ifdef __unix__
    refresh_dashboard_recents();
    if (current_menu == default_menu)
        load_menu(default_menu, false, true);
#endif

    // Post-application updates
    if (config.clock_enabled)
        update_clock(true);
    if (config.background_mode == BACKGROUND_SLIDESHOW)
        resume_slideshow();
    if (config.on_launch == ON_LAUNCH_BLANK)
        set_draw_color();

#ifdef _WIN32
    SDL_EventState(SDL_SYSWMEVENT, SDL_DISABLE);
    if (config.background_mode == BACKGROUND_TRANSPARENT)
        hide_cursor(current_entry);
#endif
}

// A function to quit the launcher
void quit(int status)
{
    log_debug("Quitting program");
    if (status != EXIT_SUCCESS)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, 
            PROJECT_NAME, 
            "A critical error occurred. Check the log file for details.", 
            NULL
        );
    if (config.quit_cmd != NULL) {
        execute_command(config.quit_cmd);
        free(config.quit_cmd);
    }
    cleanup();
    exit(status);
}

// A function to print the version and other info to command line
void print_version(FILE *stream)
{
    SDL_version sdl_version;
    SDL_GetVersion(&sdl_version);
    const SDL_version *img_version = IMG_Linked_Version();
    const SDL_version *ttf_version = TTF_Linked_Version();
    fprintf(stream, PROJECT_NAME " version " PROJECT_VERSION ", using:" endline);
    fprintf(stream, "  SDL       %u.%u.%u" endline, sdl_version.major, sdl_version.minor, sdl_version.patch);
    fprintf(stream, "  SDL_image %u.%u.%u" endline, img_version->major, img_version->minor, img_version->patch);
    fprintf(stream, "  SDL_ttf   %u.%u.%u" endline, ttf_version->major, ttf_version->minor, ttf_version->patch);
}

int main(int argc, char *argv[]) 
{
    int error;
    char *config_file_path = NULL;
    config.exe_path = SDL_GetBasePath();

    // Handle command line arguments, find config file
    handle_arguments(argc, argv, &config_file_path);

    // Parse config file for settings and menu entries
    parse_config_file(config_file_path);
    free(config_file_path);
    load_saved_wallpaper();

    // Get default menu
    if (config.default_menu == NULL)
        log_fatal("No default menu defined in config file");
    default_menu = get_menu(config.default_menu);
    if (default_menu == NULL)
        log_fatal("Default menu %s not found in config file", config.default_menu);

    // Initialize SDL, verify all settings are in their allowable range
    init_sdl();
    init_sdl_image();
    init_sdl_ttf();
    validate_settings(&geo);
    
    // Initialize slideshow
    if (config.background_mode == BACKGROUND_SLIDESHOW)
        init_slideshow();

    // Initialize Nanosvg, create window and renderer
    init_svg();
    create_window();

    // Initialize timing
    ticks.main = SDL_GetTicks();
    ticks.last_input = ticks.main;
    ticks.program_start = ticks.main;

    // Load gamepad overrides
    if (config.gamepad_enabled && config.gamepad_mappings_file != NULL) {
        error = SDL_GameControllerAddMappingsFromFile(config.gamepad_mappings_file);
        if (error < 0) {
            log_error("Could not load gamepad mappings from %s\n%s", 
                config.gamepad_mappings_file,
                SDL_GetError()
            );
        }
    }

    // Render background
    if (config.background_mode == BACKGROUND_IMAGE) {
        if (config.background_image == NULL)
            log_error("Background 'Image' setting not specified in config file");
        else
            background_texture = load_texture_from_file(config.background_image);

        // Switch to color mode if loading background image failed
        if (background_texture == NULL) {
            config.background_mode = BACKGROUND_COLOR;
            log_error("Couldn't load background image, defaulting to color background");
            set_draw_color();
        }
    }

    // Render first slideshow image
    else if (config.background_mode == BACKGROUND_SLIDESHOW) {
        SDL_Surface *surface = load_next_slideshow_background(slideshow, false);
        background_texture = load_texture(surface);
    }

    // Derive the accent palette before the first menu textures are rendered.
    if (config.background_mode == BACKGROUND_IMAGE)
        update_wallpaper_palette(config.background_image);

    // Initialize screensaver
    if (config.screensaver_enabled)
        init_screensaver();

    // Initialize clock
    if (config.clock_enabled) {
        clk = malloc(sizeof(Clock));
        init_clock(clk);
        ticks.clock_update = ticks.main;
    }
    
    // Render highlight
    if (config.highlight) {
        int button_height = config.icon_size + config.title_padding + geo.font_height;
        highlight = malloc(sizeof(Highlight));
        highlight->texture = render_highlight(config.icon_size + 2*config.highlight_hpadding,
                                button_height + 2*config.highlight_vpadding,
                                &highlight->rect
                            );
    }

    // Render scroll indicators
    if (config.scroll_indicators) {
        scroll = malloc(sizeof(Scroll));
        scroll->texture = NULL;
        int scroll_indicator_height = (int) ((float) geo.screen_height * SCROLL_INDICATOR_HEIGHT);
        render_scroll_indicators(scroll, scroll_indicator_height, &geo);
    }

    // Render background overlay
    if (config.background_overlay) {
        SDL_Surface *overlay_surface = NULL;
        overlay_surface = SDL_CreateRGBSurfaceWithFormat(0, 
                              geo.screen_width, 
                              geo.screen_height, 
                              32,
                              SDL_PIXELFORMAT_ARGB8888
                          );
        Uint32 overlay_color = SDL_MapRGBA(overlay_surface->format, 
                                   config.background_overlay_color.r, 
                                   config.background_overlay_color.g, 
                                   config.background_overlay_color.b, 
                                   config.background_overlay_color.a
                               );
        SDL_FillRect(overlay_surface, NULL, overlay_color);
        background_overlay = load_texture(overlay_surface);
    }

    // Register exit hotkey with Windows
#ifdef _WIN32
    if (has_exit_hotkey())
        register_exit_hotkey();
#endif

    // Print debug info to log
    if (config.debug) {
        debug_video(renderer, &display_mode);
        debug_settings();
        debug_gamepad(gamepad_controls);
        debug_hotkeys(hotkeys);    
        debug_menu_entries(config.first_menu, config.num_menus);
    }

    // Restore the user's four most recently launched apps before first render.
#ifdef __unix__
    refresh_dashboard_recents();
#endif

    // Load the default menu and display it
    error = load_menu(default_menu, false, true);
    if (error)
        log_fatal("Could not load default menu %s", config.default_menu);

    // Execute startup command
    if (config.startup_cmd != NULL)
        execute_command(config.startup_cmd);
    
    // Main program loop
    log_debug("Begin program loop");
    while (1) {
        ticks.main = SDL_GetTicks();
        while (SDL_PollEvent(&event)) {
            switch(event.type) {
                case SDL_QUIT:
                    quit(EXIT_SUCCESS);
                    break;

                case SDL_KEYDOWN:
                    ticks.last_input = ticks.main;
                    handle_keypress(&event.key.keysym);
                    break;
                
                case SDL_MOUSEBUTTONDOWN:
#ifdef __unix__
                    if (app_overlay_window != NULL &&
                        event.button.windowID == SDL_GetWindowID(app_overlay_window)) {
                        if (event.button.button == SDL_BUTTON_LEFT &&
                            event.button.x >= 14 && event.button.x <= 62 &&
                            event.button.y >= 9 && event.button.y <= 55) {
                            SDL_HideWindow(app_overlay_window);
                            app_overlay_visible = false;
                            SDL_ShowCursor(SDL_DISABLE);
                            start_process("wmctrl -c :ACTIVE:", false);
                        }
                        break;
                    }
#endif
                    if (config.mouse_select && event.button.button == SDL_BUTTON_LEFT) {
                        ticks.last_input = ticks.main;
                        execute_command(current_entry->cmd);
                    }
                    break;

                case SDL_JOYDEVICEADDED:
                    if (SDL_IsGameController(event.jdevice.which) == SDL_TRUE) {
                        log_debug("Gamepad connected with device index %i", event.jdevice.which);
                        if (config.gamepad_device < 0 || config.gamepad_device == event.jdevice.which)
                            connect_gamepad(event.jdevice.which, true, true);
                    }
                    break;

                case SDL_JOYDEVICEREMOVED:
                    if (SDL_IsGameController(event.jdevice.which) == SDL_TRUE || 1) {
                        log_debug("Gamepad disconnected");
                        if (config.gamepad_device < 0 || config.gamepad_device == event.jdevice.which)
                            disconnect_gamepad(event.jdevice.which, true, true);
                    }
                    break;

                case SDL_WINDOWEVENT:
                    if (event.window.windowID == SDL_GetWindowID(window) &&
                        (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                         event.window.event == SDL_WINDOWEVENT_RESIZED)) {
                        refresh_window_geometry();
                    }

#ifdef __unix__
                    /* Ignore auxiliary overlay events; only the launcher window
                       participates in external-application focus tracking. */
                    if (event.window.windowID != SDL_GetWindowID(window))
                        break;
#endif
                    if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                        log_debug("Lost keyboard focus");
                        state.has_focus = false;
                        if (state.application_launching) {
                            log_debug("Application detected");
                            state.application_launching = false;
                            state.application_running = true;
                            pre_launch();
                        }
#ifdef _WIN32
                        // Sometimes the launcher will lose focus on Windows when autostarting
                        // So if we lose the window focus within 10 seconds of the launcher starting
                        // we will grab back th Window focus. This is a bit of a hack
                        else if (ticks.main - ticks.program_start < 10000)
                            set_foreground_window();
#endif
                    }
                    else if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
                        log_debug("Gained keyboard focus");
                        state.has_focus = true;
                    }
                    else if (event.window.event == SDL_WINDOWEVENT_LEAVE)
                        log_debug("Lost mouse focus");
                    break;
#ifdef _WIN32
                case SDL_SYSWMEVENT:
                    check_exit_hotkey(event.syswm.msg);
                    break;
#endif
            }
        }

        // Update application state
        if (state.application_running && state.has_focus) {
            state.application_running = false;
            post_launch();
            log_debug("Application finished");
        }

        // Keep the edge-triggered close control responsive above fullscreen apps.
#ifdef __unix__
        update_app_overlay();
#endif

        // Poll the gamepad even while an external app is active so Back can close it.
        if (gamepads != NULL)
            poll_gamepad();

        // Post-event loop updates
        if (!(state.application_running || state.application_launching)) {
            if (config.background_mode == BACKGROUND_SLIDESHOW)
                update_slideshow();
            if (config.screensaver_enabled)
                update_screensaver();
            if (config.clock_enabled)
                update_clock(false);
#ifdef __unix__
            update_weather();
            update_media_widget();
#endif
        }
        if (state.application_launching &&
        ticks.main - ticks.application_launched > config.application_timeout) {
            state.application_launching = false;
            if (config.on_launch == ON_LAUNCH_BLANK)
                set_draw_color();
        }
        if (state.application_running)
            SDL_Delay(APPLICATION_WAIT_PERIOD);
        else
            draw_screen();
    }
    quit(EXIT_SUCCESS);
}
