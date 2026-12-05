#include <string>

#include "app.h"
#include "draw.h"

#ifdef __APPLE__
#include "clicks.h"
#endif

using namespace std;


static bool key_pressed(KeyboardKey key)
{
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

static bool over(Vector2 mouse, Rectangle box)
{
    return CheckCollisionPointRec(mouse, box);
}

static Input read_input()
{
    Input input;
    input.mouse = GetMousePosition();
    input.drag = GetMouseDelta();
    input.wheel = GetMouseWheelMove();
#ifdef __APPLE__
    input.click = take_click();
#else
    input.click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
#endif
    input.held = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    input.enter = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    input.tab = IsKeyPressed(KEY_TAB);
    input.escape = IsKeyPressed(KEY_ESCAPE);
    input.backspace = key_pressed(KEY_BACKSPACE);
    input.erase = key_pressed(KEY_DELETE);
    input.left = key_pressed(KEY_LEFT);
    input.right = key_pressed(KEY_RIGHT);
    input.home = IsKeyPressed(KEY_HOME);
    input.end = IsKeyPressed(KEY_END);
    input.up = key_pressed(KEY_UP);
    input.down = key_pressed(KEY_DOWN);

    bool modifier = IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER)
                    || IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    input.select_all = modifier && IsKeyPressed(KEY_A);
    input.copy = modifier && IsKeyPressed(KEY_C);
    input.paste = modifier && IsKeyPressed(KEY_V);

    for (int key = GetCharPressed(); key > 0; key = GetCharPressed())
    {
        if (!modifier && key >= 32 && key <= 126)
        {
            input.typed += (char)key;
        }
    }
    return input;
}

static MouseCursor cursor_for(const App &app, const Layout &layout, Vector2 mouse)
{
    if (app.modal_action >= 0)
    {
        int count = app_field_count(app);
        for (int i = 0; i < count; i++)
        {
            if (over(mouse, layout.fields[i]))
            {
                return MOUSE_CURSOR_IBEAM;
            }
        }
        if (over(mouse, layout.modal_cancel) || over(mouse, layout.modal_run))
        {
            return MOUSE_CURSOR_POINTING_HAND;
        }
        return MOUSE_CURSOR_DEFAULT;
    }

    if ((app.session.ended || app.session.formula == nullptr) && over(mouse, layout.demo))
    {
        return MOUSE_CURSOR_POINTING_HAND;
    }
    if (over(mouse, layout.active_filter) || over(mouse, layout.suspended_filter))
    {
        return MOUSE_CURSOR_POINTING_HAND;
    }
    if (app.session.formula != nullptr)
    {
        if (over(mouse, layout.tree))
        {
            return MOUSE_CURSOR_RESIZE_ALL;
        }
        for (int i = 0; i < TRAVERSAL_COUNT; i++)
        {
            if (over(mouse, layout.traversals[i]))
            {
                return MOUSE_CURSOR_POINTING_HAND;
            }
        }
        if (over(mouse, layout.copy_traversal))
        {
            return MOUSE_CURSOR_POINTING_HAND;
        }
    }
    if (!app.session.ended)
    {
        if (over(mouse, layout.input))
        {
            return MOUSE_CURSOR_IBEAM;
        }
        int start = app.session.formula != nullptr ? 1 : 0;
        for (int i = start; i < ACTION_COUNT; i++)
        {
            if (over(mouse, layout.buttons[i]))
            {
                return MOUSE_CURSOR_POINTING_HAND;
            }
        }
        if (over(mouse, layout.run))
        {
            return MOUSE_CURSOR_POINTING_HAND;
        }
    }
    return MOUSE_CURSOR_DEFAULT;
}


int main(int argc, char *argv[])
{
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "TabFlow - Suspend");
    SetWindowMinSize(MIN_WINDOW_WIDTH, MIN_WINDOW_HEIGHT);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    load_fonts();
#ifdef __APPLE__
    start_click_watch();
#endif

    App app;
    if (argc > 1 && string(argv[1]) == "--demo")
    {
        app_load_demo(app);
    }

    MouseCursor current_cursor = MOUSE_CURSOR_DEFAULT;
    while (!WindowShouldClose())
    {
        Input input = read_input();
        int width = GetScreenWidth();
        int height = GetScreenHeight();
        app_update(app, input, make_layout(width, height, app_field_count(app)));

        Layout layout = make_layout(width, height, app_field_count(app));
        MouseCursor cursor = cursor_for(app, layout, input.mouse);
        if (cursor != current_cursor)
        {
            SetMouseCursor(cursor);
            current_cursor = cursor;
        }

        BeginDrawing();
        draw_app(app, layout, input.mouse);
        EndDrawing();
    }

    app_free(app);
    unload_fonts();
    CloseWindow();
    return 0;
}
