#pragma once

#include <string>
#include <vector>

#include "raylib.h"

#include "../session.h"

using namespace std;

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 850;
const int MIN_WINDOW_WIDTH = 1024;
const int MIN_WINDOW_HEIGHT = 740;

const float TAB_ROWS_TOP = 78;
const float TAB_ROW_HEIGHT = 33;

const int ACTION_COUNT = 8;
const int MAX_FIELDS = 4;
const int TRAVERSAL_COUNT = 3;

enum Action
{
    ACTION_FORMULA,
    ACTION_OPEN,
    ACTION_BOOST,
    ACTION_IDLE,
    ACTION_SUSPEND,
    ACTION_CLOSE,
    ACTION_LIST,
    ACTION_END
};

struct ActionInfo
{
    const char *name;
    const char *command;
    int field_count;
    const char *fields[MAX_FIELDS];
};

extern const ActionInfo ACTIONS[ACTION_COUNT];

struct Layout
{
    Rectangle tabs;
    Rectangle heap;
    Rectangle formula;
    Rectangle tree;
    Rectangle activity;
    Rectangle dock;
    Rectangle input;
    Rectangle run;
    Rectangle next_pick;
    Rectangle demo;
    Rectangle reset;
    Rectangle active_filter;
    Rectangle suspended_filter;
    Rectangle copy_traversal;
    Rectangle modal;
    Rectangle modal_cancel;
    Rectangle modal_run;
    Rectangle buttons[ACTION_COUNT];
    Rectangle traversals[TRAVERSAL_COUNT];
    Rectangle fields[MAX_FIELDS];
};

struct Input
{
    Vector2 mouse = {0, 0};
    Vector2 drag = {0, 0};
    float wheel = 0;
    bool click = false;
    bool held = false;
    bool enter = false;
    bool tab = false;
    bool escape = false;
    bool backspace = false;
    bool erase = false;
    bool left = false;
    bool right = false;
    bool home = false;
    bool end = false;
    bool up = false;
    bool down = false;
    bool select_all = false;
    bool copy = false;
    bool paste = false;
    string typed;
};

struct TextInput
{
    string text;
    int cursor = 0;
    bool selected = false;
};

struct ActivityLine
{
    string text;
    bool error = false;
};

struct DiagramNode
{
    string token;
    float column = 0;
    int depth = 0;
    int parent = -1;
};

struct App
{
    Session session;
    vector<ActivityLine> activity;
    vector<DiagramNode> diagram;
    vector<long long> old_heap;
    string traversals[TRAVERSAL_COUNT];
    vector<string> history;
    TextInput command;
    TextInput fields[MAX_FIELDS];
    long long selected_tab = 0;
    int tab_scroll = 0;
    int heap_scroll = 0;
    int activity_scroll = 0;
    int traversal = 1;
    int history_cursor = 0;
    int focused_field = 0;
    int modal_action = -1;
    string modal_error;
    bool show_suspended = false;
    bool command_focused = true;
    bool dragging_tree = false;
    float tree_columns = 0;
    float tree_zoom = 1;
    int tree_depth = 0;
    Vector2 tree_pan = {0, 0};
    double last_change = -10;
    double last_copy = -10;
};

Layout make_layout(int width, int height, int field_count);
int tab_capacity(Rectangle box);

void set_text_input(TextInput &field, const string &value);
void edit_text_input(TextInput &field, const Input &input);

void app_update(App &app, const Input &input, const Layout &layout);
bool app_submit(App &app, const string &line);
void app_load_demo(App &app);
void app_reset(App &app);
void app_free(App &app);

const Tab *app_next_tab(const App &app);
int app_visible_count(const App &app);
const Tab *app_visible_tab(const App &app, int row);
int app_field_count(const App &app);
