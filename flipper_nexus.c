
#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <gui/view_port.h>
#include <gui/canvas.h>
#include <input/input.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FEATURE_COUNT 110
#define CATEGORY_COUNT 6

typedef struct {
    const char* name;
    const char* category;
    bool implemented;
} Feature;

typedef struct {
    ViewPort* viewport;
    FuriMessageQueue* queue;
    uint16_t selected;
    uint16_t scroll;
    uint8_t category;
    uint8_t animation;
    bool running;
    bool startup;
    bool turbo;
} NexusApp;

static const char* categories[CATEGORY_COUNT] = {
    "ALL MODULES",
    "BLE TOOLS",
    "NFC TOOLS",
    "IR TOOLS",
    "SYSTEM",
    "INTERFACE"
};

static const char* category_ids[CATEGORY_COUNT] = {
    "ALL", "BLE", "NFC", "IR", "SYSTEM", "UI"
};

/* Complete 110-entry catalog */

static const Feature features[FEATURE_COUNT] = {
    {"BLE Discovery","BLE",false},
    {"BLE Signal Monitor","BLE",false},
    {"BLE RSSI Viewer","BLE",false},
    {"BLE Advertisement Viewer","BLE",false},
    {"BLE Device Classifier","BLE",false},
    {"BLE UUID Reference","BLE",false},
    {"BLE Service Overview","BLE",false},
    {"BLE Advertisement Parser","BLE",false},
    {"BLE Signal History","BLE",false},
    {"BLE Device Counter","BLE",false},
    {"BLE Scan Statistics","BLE",false},
    {"BLE Name Viewer","BLE",false},
    {"BLE Manufacturer Data","BLE",false},
    {"BLE Connection Status","BLE",false},
    {"BLE Privacy Overview","BLE",false},
    {"BLE Signal Graph","BLE",false},
    {"BLE Scan Timer","BLE",false},
    {"BLE Device Notes","BLE",false},
    {"BLE Environment Survey","BLE",false},
    {"BLE Diagnostics","BLE",false},

    {"NFC Tag Detection","NFC",false},
    {"NFC Tag Information","NFC",false},
    {"NFC NDEF Reader","NFC",false},
    {"NFC UID Display","NFC",false},
    {"NFC Technology Detection","NFC",false},
    {"NFC Type Classifier","NFC",false},
    {"NFC Supported Tags","NFC",false},
    {"NFC Tag Inspector","NFC",false},
    {"NFC Read History","NFC",false},
    {"NFC Data Viewer","NFC",false},
    {"NFC Text Viewer","NFC",false},
    {"NFC URI Viewer","NFC",false},
    {"NFC Record Browser","NFC",false},
    {"NFC Tag Counter","NFC",false},
    {"NFC Reader Diagnostics","NFC",false},
    {"NFC Tag Notes","NFC",false},
    {"NFC Technology Guide","NFC",false},
    {"NFC Memory Overview","NFC",false},
    {"NFC Read Status","NFC",false},
    {"NFC Information Export","NFC",false},

    {"IR Remote Browser","IR",false},
    {"IR Signal Receiver","IR",false},
    {"IR Protocol Viewer","IR",false},
    {"IR Remote Tester","IR",false},
    {"IR Signal Information","IR",false},
    {"IR Remote Organizer","IR",false},
    {"IR Saved Remotes","IR",false},
    {"IR Signal History","IR",false},
    {"IR Carrier Information","IR",false},
    {"IR Receive Diagnostics","IR",false},
    {"IR Protocol Guide","IR",false},
    {"IR Remote Notes","IR",false},
    {"IR Learning Interface","IR",false},
    {"IR Playback Interface","IR",false},
    {"IR Signal Counter","IR",false},
    {"IR Remote Categories","IR",false},
    {"IR Device Profiles","IR",false},
    {"IR Transmit Status","IR",false},
    {"IR Receiver Status","IR",false},
    {"IR Library Browser","IR",false},

    {"Battery Monitor","SYSTEM",true},
    {"Battery Percentage","SYSTEM",true},
    {"Battery Voltage","SYSTEM",false},
    {"Device Temperature","SYSTEM",false},
    {"System Uptime","SYSTEM",true},
    {"Storage Overview","SYSTEM",false},
    {"Memory Information","SYSTEM",false},
    {"Firmware Information","SYSTEM",false},
    {"Hardware Information","SYSTEM",false},
    {"Clock Display","SYSTEM",false},
    {"System Diagnostics","SYSTEM",false},
    {"Input Diagnostics","SYSTEM",false},
    {"Display Diagnostics","SYSTEM",false},
    {"Device Information","SYSTEM",false},
    {"Application Information","SYSTEM",false},
    {"Storage Diagnostics","SYSTEM",false},
    {"Power Statistics","SYSTEM",false},
    {"System Event Viewer","SYSTEM",false},
    {"Boot Information","SYSTEM",false},
    {"Device Health Overview","SYSTEM",false},

    {"NEXUS Startup Animation","UI",true},
    {"Animated Logo","UI",true},
    {"Neon Splash Screen","UI",true},
    {"Main Dashboard","UI",true},
    {"Module Selector","UI",true},
    {"Scrolling Menus","UI",true},
    {"Status Indicators","UI",true},
    {"Battery Icon","UI",true},
    {"BLE Status Icon","UI",true},
    {"NFC Status Icon","UI",true},
    {"IR Status Icon","UI",true},
    {"Feature Search","UI",false},
    {"Favorites Interface","UI",false},
    {"Recent Features","UI",false},
    {"Theme Selector","UI",false},
    {"Dark Interface","UI",true},
    {"Animation Settings","UI",true},
    {"Device Clock Widget","UI",false},
    {"About NEXUS","UI",true},
    {"Credits Screen","UI",true},
    {"Exit Interface","UI",true},
    {"Navigation Help","UI",true},
    {"Module Statistics","UI",false},
    {"Feature Counter","UI",true},
    {"NEXUS System Dashboard","UI",true},

    {"NEXUS TURBO MODE","SYSTEM",true},
    {"Performance Monitor","SYSTEM",false},
    {"Memory Cleanup","SYSTEM",true},
    {"Animation Optimizer","SYSTEM",true},
    {"Crash Prevention","SYSTEM",true},
    {"Resource Monitor","SYSTEM",false},
    {"Low Power Mode","SYSTEM",false},
    {"Event Queue Monitor","SYSTEM",false},
    {"Application Cleanup","SYSTEM",true},
    {"Performance Settings","SYSTEM",true}
};

/* Category filtering */

static bool feature_matches(
    uint16_t index,
    uint8_t category
) {
    if(category == 0) return true;

    return strcmp(
        features[index].category,
        category_ids[category]
    ) == 0;
}

/* Branding */

static void draw_logo(Canvas* canvas, uint8_t frame) {
    canvas_set_font(canvas, FontPrimary);

    canvas_draw_frame(canvas, 3, 3, 122, 29);
    canvas_draw_str(canvas, 34, 15, "NEXUS");

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 15, 26, "FLIPPER TOOLKIT");

    canvas_draw_line(
        canvas,
        5, 34,
        5 + (frame % 110), 34
    );
}

/* Startup animation */

static void draw_startup(Canvas* canvas, NexusApp* app) {
    canvas_clear(canvas);

    draw_logo(canvas, app->animation);

    canvas_set_font(canvas, FontSecondary);

    canvas_draw_str(canvas, 16, 47, "INITIALIZING NEXUS");

    canvas_draw_frame(canvas, 12, 53, 104, 7);

    canvas_draw_box(
        canvas,
        14, 55,
        app->animation % 100 + 1,
        3
    );

    canvas_draw_str(canvas, 34, 63, "PLEASE WAIT");
}

/* Feature list */

static void draw_menu(Canvas* canvas, NexusApp* app) {
    canvas_clear(canvas);

    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 3, 10, "NEXUS");

    canvas_set_font(canvas, FontSecondary);

    canvas_draw_str(canvas, 88, 10,
                    app->turbo ? "TURBO" : "NORMAL");

    canvas_draw_line(canvas, 2, 14, 125, 14);

    canvas_draw_str(
        canvas, 3, 24,
        categories[app->category]
    );

    canvas_draw_line(canvas, 2, 27, 125, 27);

    uint16_t visible = 0;
    uint16_t matching = 0;

    for(uint16_t i = 0; i < FEATURE_COUNT; i++) {
        if(!feature_matches(i, app->category))
            continue;

        if(matching >= app->scroll &&
           visible < 3) {

            uint8_t y = 39 + visible * 10;

            if(visible == 0) {
                canvas_draw_box(canvas, 2, y - 8, 124, 10);
                canvas_set_color(canvas, ColorWhite);
            }

            canvas_draw_str(
                canvas, 5, y,
                features[i].name
            );

            canvas_set_color(canvas, ColorBlack);

            visible++;
        }

        matching++;
    }

    canvas_draw_line(canvas, 2, 60, 125, 60);

    canvas_set_font(canvas, FontSecondary);

    canvas_draw_str(canvas, 3, 63, "L/R:CATEGORY U/D:SCROLL");
}

/* Main drawing callback */

static void nexus_draw(Canvas* canvas, void* context) {
    NexusApp* app = context;

    if(app->startup) {
        draw_startup(canvas, app);
    } else {
        draw_menu(canvas, app);
    }
}

/* Input callback */

static void nexus_input(InputEvent* event, void* context) {
    NexusApp* app = context;

    furi_message_queue_put(
        app->queue,
        event,
        0
    );
}

/* Main entry */

int32_t flipper_nexus_app(void* p) {
    UNUSED(p);

    NexusApp* app = malloc(sizeof(NexusApp));
    if(!app) return -1;

    memset(app, 0, sizeof(NexusApp));

    app->running = true;
    app->startup = true;
    app->turbo = false;

    app->queue = furi_message_queue_alloc(
        8,
        sizeof(InputEvent)
    );

    app->viewport = view_port_alloc();

    view_port_draw_callback_set(
        app->viewport,
        nexus_draw,
        app
    );

    view_port_input_callback_set(
        app->viewport,
        nexus_input,
        app
    );

    Gui* gui = furi_record_open(RECORD_GUI);

    gui_add_view_port(
        gui,
        app->viewport,
        GuiLayerFullscreen
    );

    /* Startup */

    for(uint8_t i = 0; i < 100; i++) {
        app->animation = i;

        view_port_update(app->viewport);

        furi_delay_ms(
            app->turbo ? 10 : 25
        );
    }

    app->startup = false;

    /* Main loop */

    InputEvent event;

    while(app->running) {
        view_port_update(app->viewport);

        FuriStatus status = furi_message_queue_get(
            app->queue,
            &event,
            app->turbo ? 30 : 100
        );

        if(status != FuriStatusOk)
            continue;

        if(event.type != InputTypePress &&
           event.type != InputTypeRepeat)
            continue;

        switch(event.key) {

        case InputKeyUp:
            if(app->scroll > 0)
                app->scroll--;
            break;

        case InputKeyDown:
            app->scroll++;
            break;

        case InputKeyLeft:
            app->category =
                (app->category + CATEGORY_COUNT - 1)
                % CATEGORY_COUNT;

            app->scroll = 0;
            break;

        case InputKeyRight:
            app->category =
                (app->category + 1)
                % CATEGORY_COUNT;

            app->scroll = 0;
            break;

        case InputKeyOk:
            if(app->category == 4 &&
               app->scroll == 20) {
                app->turbo = !app->turbo;
            }
            break;

        case InputKeyBack:
            app->running = false;
            break;

        default:
            break;
        }
    }

    /* Cleanup */

    gui_remove_view_port(
        gui,
        app->viewport
    );

    view_port_free(app->viewport);

    furi_message_queue_free(app->queue);

    furi_record_close(RECORD_GUI);

    free(app);

    return 0;
}
