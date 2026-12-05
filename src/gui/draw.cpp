#include "draw.h"

#include <cmath>
#include <string>

using namespace std;

const Color BACKGROUND = {6, 14, 30, 255};
const Color TOP_BG = {10, 25, 48, 255};
const Color PANEL = {13, 25, 45, 255};
const Color INSET = {8, 18, 34, 255};
const Color EDGE = {41, 62, 86, 255};
const Color SOFT = {20, 36, 58, 255};
const Color HOVER_BG = {26, 48, 72, 255};
const Color TEXT = {246, 251, 255, 255};
const Color MUTED = {187, 208, 228, 255};
const Color FAINT = {145, 174, 202, 255};
const Color ACCENT = {173, 224, 251, 255};
const Color ACCENT_FILL = {23, 50, 75, 255};
const Color ACCENT_EDGE = {71, 122, 158, 255};
const Color ON_ACCENT = {10, 32, 54, 255};
const Color HERO = {19, 43, 68, 255};
const Color HERO_LINE = {41, 76, 104, 255};
const Color SUSPENDED = {167, 187, 209, 255};
const Color BLOCKED = {255, 207, 135, 255};
const Color BLOCKED_FILL = {55, 42, 33, 255};
const Color BLOCKED_EDGE = {137, 102, 57, 255};
const Color RACING_RED = {207, 26, 51, 255};
const Color RACING_HOVER = {218, 31, 56, 255};
const Color RACING_FILL = {55, 27, 44, 255};
const Color SOFT_RED = {255, 151, 164, 255};

static Font body_font;
static Font heading_font;
static Font mono_font;
static Font display_font;
static bool fonts_loaded = false;

static const char *BODY_FONTS[] =
{
    "/System/Library/Fonts/Supplemental/Arial.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "C:/Windows/Fonts/arial.ttf"
};
static const char *HEADING_FONTS[] =
{
    "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    "C:/Windows/Fonts/arialbd.ttf"
};
static const char *MONO_FONTS[] =
{
    "/System/Library/Fonts/Supplemental/Andale Mono.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
    "C:/Windows/Fonts/consola.ttf"
};
static const char *DISPLAY_FONTS[] =
{
    "/System/Library/Fonts/Supplemental/Georgia.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf",
    "C:/Windows/Fonts/georgia.ttf"
};

static Font load_first(const char *const *paths, int count)
{
    unsigned int default_id = GetFontDefault().texture.id;
    for (int i = 0; i < count; i++)
    {
        if (FileExists(paths[i]))
        {
            Font font = LoadFontEx(paths[i], 56, nullptr, 0);
            if (font.texture.id != 0 && font.texture.id != default_id)
            {
                GenTextureMipmaps(&font.texture);
                SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
                return font;
            }
        }
    }
    return GetFontDefault();
}

void load_fonts()
{
    body_font = load_first(BODY_FONTS, 3);
    heading_font = load_first(HEADING_FONTS, 3);
    mono_font = load_first(MONO_FONTS, 3);
    display_font = load_first(DISPLAY_FONTS, 3);
    fonts_loaded = true;
}

void unload_fonts()
{
    if (!fonts_loaded)
    {
        return;
    }

    unsigned int default_id = GetFontDefault().texture.id;
    Font fonts[] = {body_font, heading_font, mono_font, display_font};
    for (int i = 0; i < 4; i++)
    {
        if (fonts[i].texture.id != default_id)
        {
            UnloadFont(fonts[i]);
        }
    }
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

static float text_width(Font font, const string &value, float size)
{
    return MeasureTextEx(font, value.c_str(), size, 0.35f).x;
}

static void draw_text(Font font, const string &value, float x, float y, float size, Color color)
{
    DrawTextEx(font, value.c_str(), {x, y}, size, 0.35f, color);
}

static void draw_limited(Font font, const string &value, Rectangle area, float size, Color color)
{
    string shown = value;
    if (text_width(font, shown, size) > area.width)
    {
        int low = 0;
        int high = (int)value.length();
        while (low < high)
        {
            int middle = low + (high - low + 1) / 2;
            if (text_width(font, value.substr(0, middle) + "...", size) <= area.width)
            {
                low = middle;
            }
            else
            {
                high = middle - 1;
            }
        }
        shown = value.substr(0, low) + "...";
    }
    draw_text(font, shown, area.x, area.y, size, color);
}

static void draw_surface(Rectangle box, Color fill, Color border, float radius = 12)
{
    float min_side = box.width < box.height ? box.width : box.height;
    float roundness = radius * 2 / min_side;
    if (roundness > 1.0f)
    {
        roundness = 1.0f;
    }
    DrawRectangleRounded(box, roundness, 12, fill);
    DrawRectangleRoundedLinesEx(box, roundness, 12, 1, border);
}

static void begin_clip(Rectangle box)
{
    BeginScissorMode((int)box.x, (int)box.y, (int)box.width, (int)box.height);
}

static void draw_line(float x, float y, float to_x, float to_y, Color color)
{
    DrawLineEx({x, y}, {to_x, to_y}, 1, color);
}

static void draw_button(Rectangle box, const string &label, Vector2 mouse, bool primary = false,
                        bool selected = false, bool disabled = false)
{
    bool hover = !disabled && CheckCollisionPointRec(mouse, box);
    Color fill = SOFT;
    Color border = EDGE;
    Color ink = MUTED;
    if (disabled)
    {
        fill = INSET;
        ink = FAINT;
    }
    else if (primary)
    {
        fill = hover ? RACING_HOVER : RACING_RED;
        border = fill;
        ink = TEXT;
    }
    else if (selected)
    {
        fill = ACCENT_FILL;
        border = ACCENT_EDGE;
        ink = ACCENT;
    }
    else if (hover)
    {
        fill = HOVER_BG;
        ink = TEXT;
    }

    draw_surface(box, fill, border, 7);
    float size = box.height < 30 ? 13.0f : 14.0f;
    draw_text(heading_font, label, box.x + (box.width - text_width(heading_font, label, size)) / 2,
              box.y + (box.height - size) / 2 - 0.5f, size, ink);
}

static string tab_label(long long id)
{
    return "T" + to_string(id);
}


static void draw_header(const App &app, const Layout &layout, Vector2 mouse)
{
    draw_surface({32, 21, 37, 37}, ACCENT, ACCENT, 10);
    DrawLineEx({42, 41}, {50, 33}, 1.8f, ON_ACCENT);
    DrawLineEx({50, 33}, {59, 41}, 1.8f, ON_ACCENT);
    DrawLineEx({43, 45}, {58, 45}, 1.8f, ON_ACCENT);
    DrawCircleV({50, 33}, 2.3f, ON_ACCENT);
    DrawCircleV({42, 41}, 1.9f, ON_ACCENT);
    DrawCircleV({59, 41}, 1.9f, ON_ACCENT);
    draw_text(heading_font, "TabFlow", 81, 27, 23, TEXT);

    float right = layout.dock.x + layout.dock.width;
    draw_line(32, 74, right, 74, EDGE);
    if (app.session.ended)
    {
        draw_button(layout.reset, "New session", mouse, true);
    }
    else if (app.session.formula == nullptr)
    {
        draw_button(layout.demo, "Load demo", mouse);
    }
    else
    {
        Rectangle status = {right - 117, 24, 117, 31};
        draw_surface(status, ACCENT_FILL, ACCENT_EDGE, 15);
        DrawCircleV({status.x + 15, status.y + 15}, 3, ACCENT);
        draw_text(heading_font, "Session active", status.x + 25, status.y + 8, 13, ACCENT);
    }
}

static void draw_overview_stat(const string &label, int count, float x, float y, Color color)
{
    string amount = to_string(count);
    draw_text(heading_font, amount, x, y, 19, color);
    draw_text(body_font, label, x + text_width(heading_font, amount, 19) + 8, y + 3, 14, MUTED);
}

static void draw_overview(const App &app, const Layout &layout)
{
    int active_count = app.session.heap.size;
    int eligible = 0;
    for (int i = 0; i < active_count; i++)
    {
        if (app.session.heap.items[i]->active_children == 0)
        {
            eligible++;
        }
    }

    int suspended = 0;
    for (int i = 0; i < app.session.registry_size; i++)
    {
        const Tab *tab = app.session.registry[i].tab;
        if (tab != nullptr && !tab->active)
        {
            suspended++;
        }
    }

    draw_text(display_font, "Suspension workspace", 32, 93, 43, TEXT);
    draw_text(body_font, "Lower scores suspend first once a tab has no active children.", 34, 148, 15, MUTED);
    draw_overview_stat("active", active_count, 34, 181, TEXT);
    draw_line(133, 182, 133, 200, EDGE);
    draw_overview_stat("eligible", eligible, 151, 181, ACCENT);
    draw_line(254, 182, 254, 200, EDGE);
    draw_overview_stat("suspended", suspended, 272, 181, SUSPENDED);

    Rectangle box = layout.next_pick;
    draw_surface(box, HERO, ACCENT_EDGE, 16);
    begin_clip({box.x + 2, box.y + 10, box.width - 4, box.height - 20});
    Vector2 center = {box.x + box.width - 94, box.y + box.height * 0.62f};
    const float radii[] = {54.0f, 72.0f, 90.0f, 108.0f};
    for (int i = 0; i < 4; i++)
    {
        DrawCircleLinesV(center, radii[i], HERO_LINE);
    }
    EndScissorMode();

    const Tab *next = app_next_tab(app);
    float label_x = box.x + 18;
    if (next != nullptr)
    {
        DrawRectangleRounded({label_x, box.y + 19, 14, 3}, 1, 6, RACING_RED);
        label_x += 22;
    }
    draw_text(heading_font, "Next to suspend", label_x, box.y + 14, 14, ACCENT);

    if (next != nullptr)
    {
        draw_limited(display_font, tab_label(next->id),
                     {box.x + 16, box.y + 33, box.width - 164, 46}, 39, TEXT);
        const Tab *root = app.session.heap.items[0];
        bool root_blocked = root->active_children > 0;
        string note = root_blocked ? "Heap root " + tab_label(root->id) + " has active children"
                                   : "The heap root is eligible";
        draw_limited(body_font, note, {box.x + 18, box.y + 88, box.width - 36, 16}, 13,
                     root_blocked ? BLOCKED : MUTED);

        Rectangle score = {box.x + box.width - 123, box.y + 24, 103, 64};
        draw_surface(score, ACCENT_FILL, ACCENT_EDGE, 10);
        draw_text(body_font, "Score", score.x + 11, score.y + 8, 13, MUTED);
        draw_limited(mono_font, format_score(next->score),
                     {score.x + 10, score.y + 26, score.width - 20, 25}, 20, TEXT);
    }
    else
    {
        draw_text(display_font, "No eligible tabs", box.x + 17, box.y + 46, 29, TEXT);
    }
}

static void draw_tabs(const App &app, const Layout &layout, Vector2 mouse)
{
    Rectangle box = layout.tabs;
    draw_surface(box, PANEL, EDGE);
    draw_text(heading_font, "Tab inventory", box.x + 17, box.y + 16, 20, TEXT);
    draw_button(layout.active_filter, "Active", mouse, false, !app.show_suspended);
    draw_button(layout.suspended_filter, "Suspended", mouse, false, app.show_suspended);

    const float columns[] = {0.04f, 0.22f, 0.43f, 0.61f, 0.76f};
    const char *labels[] = {"Tab", "Score", "Parent", "Heap index", "Status"};
    Rectangle header = {box.x + 12, box.y + 49, box.width - 24, 25};
    draw_line(header.x, header.y + header.height, header.x + header.width, header.y + header.height, EDGE);
    for (int i = 0; i < 5; i++)
    {
        draw_text(heading_font, labels[i], header.x + header.width * columns[i], header.y + 6, 12, MUTED);
    }

    int count = app_visible_count(app);
    int rows = tab_capacity(box);
    int max_start = count - rows;
    if (max_start < 0)
    {
        max_start = 0;
    }
    int start = app.tab_scroll < max_start ? app.tab_scroll : max_start;
    const Tab *next = app_next_tab(app);

    if (count == 0)
    {
        float x = box.x + 24;
        float y = box.y + 113;
        draw_text(heading_font, app.show_suspended ? "No suspended tabs" : "No active tabs", x, y, 19, TEXT);

        string hint = "Set a formula, then open your first tab.";
        if (app.show_suspended)
        {
            hint = "Suspended tabs will appear here.";
        }
        else if (app.session.formula != nullptr)
        {
            hint = "Open a tab to add it to the heap.";
        }
        draw_text(body_font, hint, x, y + 29, 14, MUTED);
        return;
    }

    for (int i = 0; i < rows; i++)
    {
        const Tab *tab = app_visible_tab(app, start + i);
        if (tab == nullptr)
        {
            break;
        }

        Rectangle row = {header.x, box.y + TAB_ROWS_TOP + TAB_ROW_HEIGHT * i, header.width, TAB_ROW_HEIGHT - 2};
        bool selected = (app.selected_tab == tab->id);
        if (selected || CheckCollisionPointRec(mouse, row))
        {
            draw_surface(row, selected ? ACCENT_FILL : SOFT, selected ? ACCENT_EDGE : EDGE, 6);
            if (selected)
            {
                DrawRectangleRounded({row.x + 3, row.y + 7, 2, row.height - 14}, 1, 8, ACCENT);
            }
        }
        else
        {
            draw_line(row.x + 3, row.y + row.height, row.x + row.width - 3, row.y + row.height, SOFT);
        }

        string values[] =
        {
            tab_label(tab->id),
            format_score(tab->score),
            tab->parent != nullptr ? tab_label(tab->parent->id) : "0",
            tab->active ? to_string(tab->heap_index) : "-"
        };
        for (int col = 0; col < 4; col++)
        {
            float x = row.x + row.width * columns[col];
            float available = row.width * (columns[col + 1] - columns[col]) - 10;
            draw_limited(mono_font, values[col], {x, row.y + 9, available, 15}, 14, col < 2 ? TEXT : MUTED);
        }

        string status = "Eligible";
        Color color = ACCENT;
        Color fill = SOFT;
        if (!tab->active)
        {
            status = "Suspended";
            color = SUSPENDED;
        }
        else if (tab->active_children > 0)
        {
            status = "Blocked";
            color = BLOCKED;
            fill = BLOCKED_FILL;
        }
        else if (tab == next)
        {
            status = "Next";
            color = SOFT_RED;
            fill = RACING_FILL;
        }

        float x = row.x + row.width * columns[4];
        draw_surface({x - 5, row.y + 5, text_width(heading_font, status, 12) + 23, 21}, fill, fill, 10);
        DrawCircleV({x + 3, row.y + 15}, 2.5f, color);
        draw_text(heading_font, status, x + 11, row.y + 9, 12, color);
    }

    if (count > rows)
    {
        float track = rows * TAB_ROW_HEIGHT;
        float thumb = track * rows / (float)count;
        if (thumb < 18.0f)
        {
            thumb = 18.0f;
        }
        float offset = (track - thumb) * start / (float)(count - rows);
        DrawRectangleRounded({box.x + box.width - 8, box.y + TAB_ROWS_TOP + offset, 3, thumb}, 1, 4, FAINT);
    }

    const Tab *selected = find_tab(app.session, app.selected_tab);
    if (selected != nullptr && selected->active != app.show_suspended)
    {
        Rectangle detail = {box.x + 12, box.y + box.height - 32, box.width - 24, 22};
        draw_surface(detail, INSET, INSET, 5);
        string values = tab_label(selected->id) + "  /  Visits " + format_score(selected->visits)
                        + "    Idle " + format_score(selected->idle) + "m    Bonus " + format_score(selected->bonus);
        draw_limited(mono_font, values, {detail.x + 9, detail.y + 5, detail.width - 18, 13}, 12, MUTED);
    }
}

static void draw_heap(const App &app, Rectangle box)
{
    draw_surface(box, PANEL, EDGE);
    draw_text(heading_font, "Indexed min-heap", box.x + 17, box.y + 15, 18, TEXT);

    int heap_size = app.session.heap.size;
    if (heap_size == 0)
    {
        draw_text(body_font, "The heap is empty.", box.x + 17, box.y + 56, 14, MUTED);
        return;
    }

    int cells = (int)((box.width - 32) / 72);
    int max_start = heap_size - cells;
    if (max_start < 0)
    {
        max_start = 0;
    }
    int start = app.heap_scroll < max_start ? app.heap_scroll : max_start;
    int end = start + cells < heap_size ? start + cells : heap_size;

    string range = "[" + to_string(start) + "-" + to_string(end - 1) + "] of " + to_string(heap_size);
    if (heap_size > cells)
    {
        range += "  /  scroll";
    }
    draw_text(mono_font, range, box.x + box.width - 16 - text_width(mono_font, range, 12), box.y + 18, 12, MUTED);

    float slot_width = (box.width - 32) / cells;
    bool animating = GetTime() - app.last_change < 1.3;
    const Tab *next = app_next_tab(app);
    for (int i = start; i < end; i++)
    {
        const Tab *tab = app.session.heap.items[i];
        float x = box.x + 16 + slot_width * (i - start);
        Rectangle cell = {x, box.y + 40, slot_width - 6, 43};
        bool changed = animating && (i >= (int)app.old_heap.size() || app.old_heap[i] != tab->id);
        bool blocked = tab->active_children > 0;

        Color fill = blocked ? BLOCKED_FILL : (i == 0 ? ACCENT_FILL : INSET);
        Color edge = blocked ? BLOCKED_EDGE : EDGE;
        if (tab == next)
        {
            fill = RACING_FILL;
            edge = SOFT_RED;
        }
        else if (changed)
        {
            edge = blocked ? BLOCKED : ACCENT;
        }

        draw_surface(cell, fill, edge, 6);
        draw_text(mono_font, i == 0 ? "0 root" : to_string(i), x + 7, cell.y + 6, 11, MUTED);
        if (blocked || tab == next)
        {
            DrawCircleV({x + cell.width - 9, cell.y + 12}, 2.7f, blocked ? BLOCKED : SOFT_RED);
        }

        string score = format_score(tab->score);
        float score_width = text_width(mono_font, score, 11);
        bool show_score = score_width <= cell.width / 2 - 7;
        float label_width = cell.width - (show_score ? score_width + 18 : 12);
        draw_limited(heading_font, tab_label(tab->id), {x + 7, cell.y + 21, label_width, 14}, 14, TEXT);
        if (show_score)
        {
            draw_text(mono_font, score, x + cell.width - 7 - score_width, cell.y + 23, 11, MUTED);
        }
    }

    DrawCircleV({box.x + 20, box.y + 96}, 2.7f, BLOCKED);
    draw_text(body_font, "Blocked by active children", box.x + 28, box.y + 90, 12, MUTED);
    DrawCircleV({box.x + 183, box.y + 96}, 2.7f, SOFT_RED);
    draw_text(body_font, "Next to suspend", box.x + 191, box.y + 90, 12, MUTED);
}

static Vector2 tree_point(const App &app, Rectangle view, float step_x, float step_y, const DiagramNode &node)
{
    float mid_x = view.x + view.width / 2 + app.tree_pan.x;
    float mid_y = view.y + view.height / 2 + app.tree_pan.y;
    return {
        mid_x + (node.column - (app.tree_columns - 1) / 2) * step_x,
        mid_y + (node.depth - app.tree_depth / 2.0f) * step_y
    };
}

static void draw_tree(const App &app, Rectangle view)
{
    draw_surface(view, INSET, INSET, 7);
    begin_clip({view.x + 1, view.y + 1, view.width - 2, view.height - 2});
    for (float y = view.y + 11; y < view.y + view.height; y += 16)
    {
        for (float x = view.x + 11; x < view.x + view.width; x += 16)
        {
            DrawPixelV({x, y}, EDGE);
        }
    }

    float columns = app.tree_columns - 1 > 1.0f ? app.tree_columns - 1 : 1.0f;
    int depth = app.tree_depth > 1 ? app.tree_depth : 1;
    float step_x = clamp_float((view.width - 78) / columns, 37.0f, 88.0f) * app.tree_zoom;
    float step_y = clamp_float((view.height - 31) / depth, 22.0f, 57.0f) * app.tree_zoom;

    for (int i = 0; i < (int)app.diagram.size(); i++)
    {
        const DiagramNode &node = app.diagram[i];
        if (node.parent >= 0)
        {
            Vector2 from = tree_point(app, view, step_x, step_y, node);
            Vector2 to = tree_point(app, view, step_x, step_y, app.diagram[node.parent]);
            DrawLineEx(from, to, 1.5f, ACCENT_EDGE);
        }
    }

    for (int i = 0; i < (int)app.diagram.size(); i++)
    {
        const DiagramNode &node = app.diagram[i];
        Vector2 center = tree_point(app, view, step_x, step_y, node);
        bool op = node.token == "neg"
                  || (node.token.length() == 1 && string("+-*/^").find(node.token[0]) != string::npos);
        float size = clamp_float(13 * app.tree_zoom, 10.0f, 22.0f);
        float length = clamp_float(text_width(mono_font, node.token, size) + 18, 30.0f, 100.0f);
        float height = clamp_float(26 * app.tree_zoom, 20.0f, 39.0f);
        Rectangle shape = {center.x - length / 2, center.y - height / 2, length, height};

        bool root = node.parent < 0;
        Color fill = SOFT;
        Color ink = TEXT;
        if (root)
        {
            fill = ACCENT;
            ink = ON_ACCENT;
        }
        else if (op)
        {
            fill = ACCENT_FILL;
            ink = ACCENT;
        }

        draw_surface(shape, fill, op ? ACCENT_EDGE : EDGE, 8);
        float token_width = text_width(mono_font, node.token, size);
        float shown_width = token_width < length - 10 ? token_width : length - 10;
        draw_limited(mono_font, node.token, {center.x - shown_width / 2, center.y - size / 2, length - 10, size},
                     size, ink);
    }

    EndScissorMode();
}

static void draw_formula(const App &app, const Layout &layout, Vector2 mouse)
{
    Rectangle box = layout.formula;
    draw_surface(box, PANEL, EDGE);
    draw_text(heading_font, "Expression tree", box.x + 17, box.y + 17, 21, TEXT);
    if (app.session.formula == nullptr)
    {
        draw_text(body_font, "Set a scoring formula to see its tree.", box.x + 17, box.y + 57, 14, MUTED);
        draw_surface(layout.tree, INSET, EDGE, 8);
        draw_text(mono_font, "visits * 3 - idle", layout.tree.x + 18,
                  layout.tree.y + (layout.tree.height - 15) / 2, 15, FAINT);
        return;
    }

    string controls = "Drag to pan  /  Scroll to zoom";
    draw_text(body_font, controls, box.x + box.width - 17 - text_width(body_font, controls, 12),
              box.y + 25, 12, MUTED);

    Rectangle expression = {box.x + 15, box.y + 54, box.width - 30, 33};
    draw_surface(expression, SOFT, EDGE, 7);
    draw_limited(mono_font, app.session.formula_text,
                 {expression.x + 11, expression.y + 8, expression.width - 22, 16}, 15, TEXT);
    draw_tree(app, layout.tree);

    const char *orders[] = {"Preorder", "Inorder", "Postorder"};
    for (int i = 0; i < TRAVERSAL_COUNT; i++)
    {
        draw_button(layout.traversals[i], orders[i], mouse, false, app.traversal == i);
    }
    draw_button(layout.copy_traversal, GetTime() - app.last_copy < 1.1 ? "Copied" : "Copy", mouse);
    draw_limited(mono_font, app.traversals[app.traversal],
                 {box.x + 17, box.y + box.height - 23, box.width - 34, 14}, 13, TEXT);
}

static void draw_activity(const App &app, Rectangle box)
{
    draw_surface(box, PANEL, EDGE);
    draw_text(heading_font, "Command activity", box.x + 17, box.y + 15, 18, TEXT);

    if (app.activity.empty())
    {
        draw_text(body_font, "Command results will appear here.", box.x + 17, box.y + 55, 14, MUTED);
        return;
    }

    int total = (int)app.activity.size();
    int end = total - app.activity_scroll;
    int start = end - 3 > 0 ? end - 3 : 0;
    if (total > 3)
    {
        string hint = app.activity_scroll == 0 ? "Latest  /  scroll for history" : "Scroll for history";
        draw_text(body_font, hint, box.x + box.width - 17 - text_width(body_font, hint, 12), box.y + 20, 12, MUTED);
    }

    for (int i = start; i < end; i++)
    {
        const ActivityLine &entry = app.activity[i];
        float y = box.y + 43 + (i - start) * 19;
        DrawCircleV({box.x + 20, y + 7}, 2.8f, entry.error ? SOFT_RED : ACCENT);
        draw_limited(mono_font, entry.text, {box.x + 31, y, box.width - 46, 16}, 13,
                     entry.error ? SOFT_RED : TEXT);
    }
}

static void draw_input_field(const TextInput &field, Rectangle box, bool focus, const string &placeholder,
                             bool prompt = false)
{
    draw_surface(box, INSET, focus ? ACCENT_EDGE : EDGE, 8);
    float left = box.x + (prompt ? 38.0f : 12.0f);
    float y = box.y + (box.height - 16) / 2;
    if (prompt)
    {
        draw_text(mono_font, ">", box.x + 13, y, 16, ACCENT);
        draw_line(box.x + 28, y - 2, box.x + 28, y + 17, EDGE);
    }
    if (field.text.empty() && !placeholder.empty())
    {
        draw_text(mono_font, placeholder, left + 4, y, 15, FAINT);
    }

    float cursor_x = text_width(mono_font, field.text.substr(0, field.cursor), 15);
    float overflow = cursor_x - (box.x + box.width - left - 12);
    float x = left - (overflow > 0.0f ? overflow : 0.0f);
    begin_clip({left - 3, box.y + 3, box.x + box.width - left - 1, box.height - 6});
    if (focus && field.selected)
    {
        DrawRectangleRec({x - 1, y - 3, text_width(mono_font, field.text, 15) + 2, 21}, ACCENT_FILL);
    }
    draw_text(mono_font, field.text, x, y, 15, TEXT);
    if (focus && !field.selected && fmod(GetTime(), 1.0) < 0.63)
    {
        draw_line(x + cursor_x, y - 2, x + cursor_x, y + 16, ACCENT);
    }
    EndScissorMode();
}

static void draw_dock(const App &app, const Layout &layout, Vector2 mouse)
{
    draw_surface(layout.dock, PANEL, EDGE);
    bool ended = app.session.ended;
    for (int i = 0; i < ACTION_COUNT; i++)
    {
        bool disabled = ended || (i == ACTION_FORMULA && app.session.formula != nullptr);
        draw_button(layout.buttons[i], ACTIONS[i].name, mouse, false, i == ACTION_SUSPEND, disabled);
    }

    const string tip = "Enter to run  /  Up for history";
    draw_text(body_font, tip, layout.dock.x + layout.dock.width - 16 - text_width(body_font, tip, 13),
              layout.dock.y + 19, 13, MUTED);
    draw_input_field(app.command, layout.input, app.command_focused && !ended,
                     ended ? "Session ended." : "Enter a command, for example LIST", true);
    draw_button(layout.run, "Run", mouse, true, false, ended);
}

static void draw_modal(const App &app, const Layout &layout, Vector2 mouse)
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), {3, 8, 19, 198});
    Rectangle box = layout.modal;
    draw_surface({box.x + 7, box.y + 11, box.width, box.height}, {0, 0, 0, 79}, {0, 0, 0, 0}, 16);
    draw_surface(box, PANEL, ACCENT_EDGE, 16);

    const ActionInfo &action = ACTIONS[app.modal_action];
    draw_text(display_font, action.name, box.x + 25, box.y + 20, 30, TEXT);
    draw_text(mono_font, action.command, box.x + 27, box.y + 57, 13, ACCENT);

    for (int i = 0; i < action.field_count; i++)
    {
        Rectangle field = layout.fields[i];
        draw_text(heading_font, action.fields[i], field.x, field.y - 20, 13, MUTED);
        string placeholder = app.modal_action == ACTION_FORMULA ? "visits * 3 - idle" : "";
        draw_input_field(app.fields[i], field, app.focused_field == i, placeholder);
    }

    if (!app.modal_error.empty())
    {
        draw_limited(body_font, app.modal_error, {box.x + 26, layout.modal_run.y - 22, box.width - 52, 17},
                     13, SOFT_RED);
    }
    draw_button(layout.modal_cancel, "Cancel", mouse);
    draw_button(layout.modal_run, action.name, mouse, true);
}


void draw_app(const App &app, const Layout &layout, Vector2 mouse)
{
    ClearBackground(BACKGROUND);
    DrawRectangleGradientV(0, 0, GetScreenWidth(), 320, TOP_BG, BACKGROUND);
    draw_header(app, layout, mouse);
    draw_overview(app, layout);
    draw_tabs(app, layout, mouse);
    draw_heap(app, layout.heap);
    draw_formula(app, layout, mouse);
    draw_activity(app, layout.activity);
    draw_dock(app, layout, mouse);

    if (app.modal_action >= 0)
    {
        draw_modal(app, layout, mouse);
    }
}
