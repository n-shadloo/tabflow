#include "app.h"

#include <cmath>

using namespace std;

const ActionInfo ACTIONS[ACTION_COUNT] =
{
    {"Set formula", "FORMULA", 1, {"Expression", nullptr, nullptr, nullptr}},
    {"Open tab", "OPEN", 4, {"Tab ID", "Parent ID (0 for root)", "Visits", "Idle minutes"}},
    {"Boost", "BOOST", 2, {"Tab ID", "Points", nullptr, nullptr}},
    {"Advance idle", "IDLE", 1, {"Minutes", nullptr, nullptr, nullptr}},
    {"Suspend", "SUSPEND", 1, {"Tab count", nullptr, nullptr, nullptr}},
    {"Close tab", "CLOSE", 1, {"Tab ID", nullptr, nullptr, nullptr}},
    {"List", "LIST", 0, {nullptr, nullptr, nullptr, nullptr}},
    {"End", "END", 0, {nullptr, nullptr, nullptr, nullptr}}
};


static int clamp_int(int value, int low, int high)
{
    if (value < low)
    {
        return low;
    }
    if (value > high)
    {
        return high;
    }
    return value;
}

static float clamp_float(float value, float low, float high)
{
    if (value < low)
    {
        return low;
    }
    if (value > high)
    {
        return high;
    }
    return value;
}

static bool hit(Vector2 point, Rectangle rect)
{
    return CheckCollisionPointRec(point, rect);
}


Layout make_layout(int width, int height, int field_count)
{
    float w = (float)width;
    float h = (float)height;
    const float margin = 32;
    const float gap = 16;
    const float start = 224;
    const float bottom_height = 111;
    float content = w - margin * 2;
    float left = floorf((content - gap) * 0.55f);
    float right = content - left - gap;
    float right_x = margin + left + gap;
    float main_height = h - 145 - start - bottom_height - gap;
    float bottom = start + main_height + gap;

    Layout layout = {};
    layout.tabs = {margin, start, left, main_height};
    layout.heap = {right_x, bottom, right, bottom_height};
    layout.formula = {right_x, start, right, main_height};
    layout.tree = {right_x + 14, start + 93, right - 28, main_height - 153};
    layout.activity = {margin, bottom, left, bottom_height};
    layout.dock = {margin, h - 128, content, 104};
    layout.input = {49, h - 79, content - 125, 40};
    layout.run = {layout.input.x + layout.input.width + 8, layout.input.y, 83, layout.input.height};
    layout.next_pick = {right_x, 92, right, 115};
    layout.demo = {w - 152, 23, 120, 34};
    layout.reset = layout.demo;
    layout.active_filter = {margin + left - 177, start + 12, 66, 28};
    layout.suspended_filter = {margin + left - 107, start + 12, 91, 28};
    layout.copy_traversal = {right_x + right - 75, start + main_height - 52, 59, 24};

    const float widths[ACTION_COUNT] = {104, 87, 68, 110, 86, 87, 60, 58};
    float x = 49;
    for (int i = 0; i < ACTION_COUNT; i++)
    {
        layout.buttons[i] = {x, h - 116, widths[i], 28};
        x += widths[i] + 6;
    }
    for (int i = 0; i < TRAVERSAL_COUNT; i++)
    {
        layout.traversals[i] = {right_x + 16 + 77 * (float)i, start + main_height - 52, 72, 24};
    }

    float modal_height = 171 + 76 * (float)field_count;
    layout.modal = {w / 2 - 235, h / 2 - modal_height / 2, 470, modal_height};
    layout.modal_cancel = {layout.modal.x + 237, layout.modal.y + modal_height - 62, 94, 36};
    layout.modal_run = {layout.modal.x + 339, layout.modal.y + modal_height - 62, 105, 36};
    for (int i = 0; i < MAX_FIELDS; i++)
    {
        layout.fields[i] = {layout.modal.x + 26, layout.modal.y + 106 + (float)i * 76, 418, 40};
    }

    return layout;
}

int tab_capacity(Rectangle box)
{
    return (int)((box.height - TAB_ROWS_TOP - 33) / TAB_ROW_HEIGHT);
}

void set_text_input(TextInput &field, const string &value)
{
    field.text = value;
    field.cursor = (int)field.text.length();
    field.selected = false;
}

void edit_text_input(TextInput &field, const Input &input)
{
    if (input.select_all)
    {
        field.selected = true;
    }
    if (input.copy && field.selected)
    {
        SetClipboardText(field.text.c_str());
    }

    string added = input.typed;
    if (input.paste)
    {
        const char *clipboard = GetClipboardText();
        if (clipboard != nullptr)
        {
            for (const char *ch = clipboard; *ch >= 32 && *ch <= 126; ch++)
            {
                added += *ch;
            }
        }
    }

    if (field.selected && (input.backspace || input.erase || !added.empty()))
    {
        set_text_input(field, "");
    }
    else if (input.backspace && field.cursor > 0)
    {
        field.cursor--;
        field.text.erase(field.cursor, 1);
    }
    else if (input.erase && field.cursor < (int)field.text.length())
    {
        field.text.erase(field.cursor, 1);
    }

    if (input.left || input.home)
    {
        if (input.home || field.selected || field.cursor == 0)
        {
            field.cursor = 0;
        }
        else
        {
            field.cursor--;
        }
        field.selected = false;
    }
    if (input.right || input.end)
    {
        int length = (int)field.text.length();
        if (input.end || field.selected)
        {
            field.cursor = length;
        }
        else if (field.cursor < length)
        {
            field.cursor++;
        }
        field.selected = false;
    }
    if (!added.empty())
    {
        field.text.insert(field.cursor, added);
        field.cursor += (int)added.length();
    }
}


int app_field_count(const App &app)
{
    if (app.modal_action < 0)
    {
        return 0;
    }
    return ACTIONS[app.modal_action].field_count;
}

const Tab *app_next_tab(const App &app)
{
    const Tab *next = nullptr;
    for (int i = 0; i < app.session.heap.size; i++)
    {
        const Tab *tab = app.session.heap.items[i];
        if (tab->active_children == 0 && (next == nullptr || comes_first(*tab, *next)))
        {
            next = tab;
        }
    }
    return next;
}

int app_visible_count(const App &app)
{
    int count = 0;
    for (int i = 0; i < app.session.registry_size; i++)
    {
        const Tab *tab = app.session.registry[i].tab;
        if (tab != nullptr && tab->active != app.show_suspended)
        {
            count++;
        }
    }
    return count;
}

const Tab *app_visible_tab(const App &app, int row)
{
    for (int i = 0; i < app.session.registry_size; i++)
    {
        const Tab *tab = app.session.registry[i].tab;
        if (tab != nullptr && tab->active != app.show_suspended)
        {
            if (row == 0)
            {
                return tab;
            }
            row--;
        }
    }
    return nullptr;
}


static float place_node(App &app, const ExpressionNode *node, int depth, int parent)
{
    int index = (int)app.diagram.size();
    DiagramNode entry;
    entry.token = node->token;
    entry.column = 0;
    entry.depth = depth;
    entry.parent = parent;
    app.diagram.push_back(entry);

    if (depth > app.tree_depth)
    {
        app.tree_depth = depth;
    }

    float column = 0;
    if (node->left != nullptr)
    {
        column = place_node(app, node->left, depth + 1, index);
        if (node->right != nullptr)
        {
            column = (column + place_node(app, node->right, depth + 1, index)) / 2;
        }
    }
    else
    {
        column = app.tree_columns;
        app.tree_columns += 1;
    }

    app.diagram[index].column = column;
    return column;
}

bool app_submit(App &app, const string &line)
{
    if (app.session.ended || line.find_first_not_of(" \t") == string::npos)
    {
        return false;
    }

    if (app.history.empty() || app.history.back() != line)
    {
        app.history.push_back(line);
    }
    app.history_cursor = (int)app.history.size();

    bool had_formula = (app.session.formula != nullptr);
    vector<long long> before;
    for (int i = 0; i < app.session.heap.size; i++)
    {
        before.push_back(app.session.heap.items[i]->id);
    }

    string output;
    execute_command(app.session, line, output);

    bool success = true;
    int start = 0;
    while (start < (int)output.length())
    {
        int end = (int)output.find('\n', start);
        if (end == (int)string::npos)
        {
            end = (int)output.length();
        }
        string message = output.substr(start, end - start);
        bool is_error = (message.length() >= 6 && message.substr(0, 6) == "Error:");
        ActivityLine entry;
        entry.text = message;
        entry.error = is_error;
        app.activity.push_back(entry);
        if (is_error)
        {
            success = false;
        }
        start = end + 1;
    }
    app.activity_scroll = 0;

    if (success)
    {
        if (!had_formula && app.session.formula != nullptr)
        {
            const ExpressionNode *root = app.session.formula;
            place_node(app, root, 0, -1);
            app.traversals[0] = expression_preorder(root);
            app.traversals[1] = expression_inorder(root);
            app.traversals[2] = expression_postorder(root);
        }

        int heap_size = app.session.heap.size;
        bool changed = ((int)before.size() != heap_size);
        for (int i = 0; i < (int)before.size() && !changed; i++)
        {
            if (before[i] != app.session.heap.items[i]->id)
            {
                changed = true;
            }
        }
        if (changed)
        {
            app.old_heap = before;
            app.last_change = GetTime();
        }
        if (app.selected_tab != 0 && find_tab(app.session, app.selected_tab) == nullptr)
        {
            app.selected_tab = 0;
        }
    }

    return success;
}

void app_reset(App &app)
{
    app_free(app);
    app = App();
}

void app_free(App &app)
{
    free_session(app.session);
}

void app_load_demo(App &app)
{
    app_reset(app);
    const char *demo_commands[] =
    {
        "FORMULA visits * 3 - idle",
        "OPEN 1 parent=0 visits=1 idle=20",
        "OPEN 2 parent=1 visits=3 idle=4",
        "OPEN 3 parent=0 visits=2 idle=30",
        "OPEN 4 parent=0 visits=8 idle=3",
        "OPEN 5 parent=0 visits=7 idle=6",
        "OPEN 6 parent=5 visits=6 idle=2",
        "OPEN 7 parent=0 visits=4 idle=2",
        "SUSPEND 1",
        "BOOST 7 -8",
        "IDLE 2"
    };
    int count = (int)(sizeof(demo_commands) / sizeof(demo_commands[0]));
    for (int i = 0; i < count; i++)
    {
        app_submit(app, demo_commands[i]);
    }
    app.selected_tab = 1;
    app.last_change = -10;
}


static void open_action(App &app, int action)
{
    if (ACTIONS[action].field_count == 0)
    {
        app_submit(app, ACTIONS[action].command);
        return;
    }

    app.modal_action = action;
    app.modal_error.clear();
    app.focused_field = 0;
    for (int i = 0; i < MAX_FIELDS; i++)
    {
        set_text_input(app.fields[i], "");
    }
    if (action == ACTION_OPEN)
    {
        for (int i = 1; i < 4; i++)
        {
            set_text_input(app.fields[i], "0");
        }
    }
    if ((action == ACTION_BOOST || action == ACTION_CLOSE) && app.selected_tab != 0)
    {
        set_text_input(app.fields[0], to_string(app.selected_tab));
        app.focused_field = (action == ACTION_BOOST) ? 1 : 0;
    }
    if (action == ACTION_SUSPEND)
    {
        set_text_input(app.fields[0], "1");
    }
    app.fields[app.focused_field].selected = !app.fields[app.focused_field].text.empty();
}

static void run_action(App &app)
{
    const ActionInfo &action = ACTIONS[app.modal_action];
    string line = action.command;
    if (app.modal_action == ACTION_OPEN)
    {
        line += " " + app.fields[0].text + " parent=" + app.fields[1].text
                + " visits=" + app.fields[2].text + " idle=" + app.fields[3].text;
    }
    else
    {
        for (int i = 0; i < action.field_count; i++)
        {
            line += " " + app.fields[i].text;
        }
    }

    if (app_submit(app, line))
    {
        app.modal_action = -1;
    }
    else
    {
        app.modal_error = app.activity.back().text;
    }
}

void app_update(App &app, const Input &input, const Layout &layout)
{
    Vector2 mouse = input.mouse;
    if (app.modal_action >= 0)
    {
        if (input.escape || (input.click && hit(mouse, layout.modal_cancel)))
        {
            app.modal_action = -1;
            return;
        }
        int fields_count = app_field_count(app);
        if (input.tab)
        {
            app.focused_field = (app.focused_field + 1) % fields_count;
            app.fields[app.focused_field].selected = !app.fields[app.focused_field].text.empty();
        }
        if (input.click)
        {
            for (int i = 0; i < fields_count; i++)
            {
                if (hit(mouse, layout.fields[i]))
                {
                    app.focused_field = i;
                }
            }
        }
        edit_text_input(app.fields[app.focused_field], input);
        if (input.enter || (input.click && hit(mouse, layout.modal_run)))
        {
            run_action(app);
        }
        return;
    }

    if (input.click && hit(mouse, layout.demo))
    {
        if (app.session.ended)
        {
            app_reset(app);
            return;
        }
        if (app.session.formula == nullptr)
        {
            app_load_demo(app);
            return;
        }
    }

    if (input.click)
    {
        for (int i = 0; i < TRAVERSAL_COUNT; i++)
        {
            if (hit(mouse, layout.traversals[i]))
            {
                app.traversal = i;
            }
        }
        if (app.session.formula != nullptr && hit(mouse, layout.copy_traversal))
        {
            SetClipboardText(app.traversals[app.traversal].c_str());
            app.last_copy = GetTime();
        }
        if (hit(mouse, layout.active_filter) || hit(mouse, layout.suspended_filter))
        {
            app.show_suspended = hit(mouse, layout.suspended_filter);
            app.tab_scroll = 0;
        }

        int row = (int)((mouse.y - layout.tabs.y - TAB_ROWS_TOP) / TAB_ROW_HEIGHT);
        int rows = tab_capacity(layout.tabs);
        if (hit(mouse, layout.tabs) && mouse.y >= layout.tabs.y + TAB_ROWS_TOP && row < rows)
        {
            int max_start = app_visible_count(app) - rows;
            if (max_start < 0)
            {
                max_start = 0;
            }
            int start = app.tab_scroll < max_start ? app.tab_scroll : max_start;
            const Tab *tab = app_visible_tab(app, start + row);
            app.selected_tab = tab == nullptr ? 0 : tab->id;
        }
        app.dragging_tree = hit(mouse, layout.tree) && !app.diagram.empty();
    }

    if (!input.held)
    {
        app.dragging_tree = false;
    }
    if (app.dragging_tree)
    {
        app.tree_pan.x += input.drag.x;
        app.tree_pan.y += input.drag.y;
    }

    int wheel = 0;
    if (input.wheel > 0)
    {
        wheel = -1;
    }
    else if (input.wheel < 0)
    {
        wheel = 1;
    }

    if (wheel != 0 && hit(mouse, layout.tabs))
    {
        int rows = tab_capacity(layout.tabs);
        int max_scroll = app_visible_count(app) - rows;
        if (max_scroll < 0)
        {
            max_scroll = 0;
        }
        app.tab_scroll = clamp_int(app.tab_scroll + wheel, 0, max_scroll);
    }
    if (wheel != 0 && hit(mouse, layout.heap))
    {
        int cells = (int)((layout.heap.width - 32) / 72);
        int max_scroll = app.session.heap.size - cells;
        if (max_scroll < 0)
        {
            max_scroll = 0;
        }
        app.heap_scroll = clamp_int(app.heap_scroll + wheel, 0, max_scroll);
    }
    if (wheel != 0 && hit(mouse, layout.activity))
    {
        int max_scroll = (int)app.activity.size() - 3;
        if (max_scroll < 0)
        {
            max_scroll = 0;
        }
        app.activity_scroll = clamp_int(app.activity_scroll - wheel, 0, max_scroll);
    }
    if (wheel != 0 && hit(mouse, layout.tree))
    {
        float factor = wheel < 0 ? 1.13f : 0.885f;
        app.tree_zoom = clamp_float(app.tree_zoom * factor, 0.5f, 3.0f);
    }

    if (app.session.ended)
    {
        return;
    }

    if (input.click)
    {
        app.command_focused = hit(mouse, layout.dock);
        for (int i = 0; i < ACTION_COUNT; i++)
        {
            if (hit(mouse, layout.buttons[i]))
            {
                if (i != ACTION_FORMULA || app.session.formula == nullptr)
                {
                    open_action(app, i);
                }
                return;
            }
        }
        if (hit(mouse, layout.run) && app_submit(app, app.command.text))
        {
            set_text_input(app.command, "");
        }
    }

    if (input.tab)
    {
        app.command_focused = true;
    }

    if (app.command_focused)
    {
        edit_text_input(app.command, input);
        if ((input.up || input.down) && !app.history.empty())
        {
            int history_size = (int)app.history.size();
            app.history_cursor = clamp_int(app.history_cursor + (input.up ? -1 : 1), 0, history_size);
            string value = app.history_cursor < history_size ? app.history[app.history_cursor] : "";
            set_text_input(app.command, value);
        }
        if (input.enter && app_submit(app, app.command.text))
        {
            set_text_input(app.command, "");
        }
    }
}
