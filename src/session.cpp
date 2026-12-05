#include "session.h"

#include <cctype>
#include <climits>
#include <cmath>

using namespace std;

const int MAX_ARGS = 5;


static bool parse_integer(const string &text, long long minimum, const string &name,
                          long long &number, string &error)
{
    string message = name + (minimum == 0 ? " must be a nonnegative integer" : " must be a positive integer");
    if (text.empty())
    {
        error = message;
        return false;
    }

    int index = 0;
    bool negative = false;
    if (text[0] == '+' || text[0] == '-')
    {
        negative = (text[0] == '-');
        index = 1;
    }
    if (index >= (int)text.length())
    {
        error = message;
        return false;
    }

    long long value = 0;
    for (int i = index; i < (int)text.length(); i++)
    {
        char ch = text[i];
        if (ch < '0' || ch > '9')
        {
            error = message;
            return false;
        }
        int digit = ch - '0';
        if (value > (LLONG_MAX - digit) / 10)
        {
            error = message;
            return false;
        }
        value = value * 10 + digit;
    }

    if ((negative && value != 0) || value < minimum)
    {
        error = message;
        return false;
    }

    number = value;
    return true;
}

static bool parse_nonnegative(const string &text, const string &name, double &number, string &error)
{
    if (!parse_number(text, number, error))
    {
        return false;
    }
    if (number < 0)
    {
        error = name + " must be nonnegative";
        return false;
    }
    return true;
}

static bool parse_field(const string &argument, const string &name, string &value, string &error)
{
    string prefix = name + "=";
    if (argument.length() <= prefix.length() || argument.substr(0, prefix.length()) != prefix)
    {
        error = "expected " + prefix + "<value>";
        return false;
    }
    value = argument.substr(prefix.length());
    return true;
}

static bool check_arguments(int arg_count, int expected, const string &usage, string &error)
{
    if (arg_count != expected)
    {
        error = "usage: " + usage;
        return false;
    }
    return true;
}

static string tab_label(long long id)
{
    return "T" + to_string(id);
}

static bool check_range(double value, const string &message, string &error)
{
    if (!isfinite(value))
    {
        error = message;
        return false;
    }
    return true;
}


static int locate_entry(const Session &session, long long id)
{
    int low = 0;
    int high = session.registry_size;
    while (low < high)
    {
        int middle = low + (high - low) / 2;
        if (session.registry[middle].id < id)
        {
            low = middle + 1;
        }
        else
        {
            high = middle;
        }
    }
    return low;
}

static Tab *find_tab_mut(const Session &session, long long id)
{
    int index = locate_entry(session, id);
    if (index < session.registry_size && session.registry[index].id == id)
    {
        return session.registry[index].tab;
    }
    return nullptr;
}

const Tab *find_tab(const Session &session, long long id)
{
    return find_tab_mut(session, id);
}

void free_session(Session &session)
{
    for (int i = 0; i < session.registry_size; i++)
    {
        delete session.registry[i].tab;
    }
    delete[] session.registry;
    session.registry = nullptr;
    session.registry_size = 0;
    session.registry_capacity = 0;

    free_heap(session.heap);
    free_expression(session.formula);
    session.formula = nullptr;
    session.formula_text.clear();
    session.ended = false;
}


static void insert_entry(Session &session, int index, long long id, Tab *tab)
{
    if (session.registry_size == session.registry_capacity)
    {
        int new_capacity = session.registry_capacity == 0 ? 8 : session.registry_capacity * 2;
        TabEntry *next_registry = new TabEntry[new_capacity];
        for (int i = 0; i < session.registry_size; i++)
        {
            next_registry[i] = session.registry[i];
        }
        delete[] session.registry;
        session.registry = next_registry;
        session.registry_capacity = new_capacity;
    }

    for (int i = session.registry_size; i > index; i--)
    {
        session.registry[i] = session.registry[i - 1];
    }
    session.registry[index].id = id;
    session.registry[index].tab = tab;
    session.registry_size++;
}

static bool set_formula(Session &session, const string &expression, string &output, string &error)
{
    if (session.formula != nullptr)
    {
        error = "formula is already set";
        return false;
    }

    ExpressionNode *parsed = parse_expression(expression, error);
    if (parsed == nullptr)
    {
        return false;
    }

    session.formula_text = expression;
    session.formula = parsed;
    output += "Formula accepted.\n";
    output += "  preorder : " + expression_preorder(session.formula) + "\n";
    output += "  inorder : " + expression_inorder(session.formula) + "\n";
    output += "  postorder: " + expression_postorder(session.formula) + "\n";
    return true;
}

static bool open_tab(Session &session, long long id, long long parent_id,
                     double visits, double idle, string &output, string &error)
{
    if (session.formula == nullptr)
    {
        error = "set a formula before opening a tab";
        return false;
    }

    int index = locate_entry(session, id);
    if (index < session.registry_size && session.registry[index].id == id)
    {
        error = "tab id " + to_string(id) + " has already been used";
        return false;
    }

    Tab *parent = nullptr;
    if (parent_id != 0)
    {
        parent = find_tab_mut(session, parent_id);
        if (parent == nullptr || !parent->active)
        {
            error = "parent " + tab_label(parent_id) + " must be active";
            return false;
        }
    }

    double base_score = 0;
    if (!evaluate_expression(session.formula, visits, idle, base_score, error))
    {
        return false;
    }

    Tab *tab = new Tab;
    tab->id = id;
    tab->visits = visits;
    tab->idle = idle;
    tab->base_score = base_score;
    tab->score = base_score;

    insert_entry(session, index, id, tab);
    heap_insert(session.heap, tab);

    if (parent != nullptr)
    {
        tab->parent = parent;
        tab->next_sibling = parent->first_child;
        if (tab->next_sibling != nullptr)
        {
            tab->next_sibling->previous_sibling = tab;
        }
        parent->first_child = tab;
        parent->active_children++;
    }

    output += "Opened " + tab_label(id) + " (score " + format_score(tab->score) + ")\n";
    return true;
}

static bool close_tab(Session &session, long long id, string &output, string &error)
{
    int index = locate_entry(session, id);
    if (index == session.registry_size || session.registry[index].id != id
        || session.registry[index].tab == nullptr)
    {
        error = "tab " + tab_label(id) + " does not exist";
        return false;
    }

    Tab *tab = session.registry[index].tab;
    if (tab->active)
    {
        heap_remove(session.heap, tab->heap_index);
        if (tab->parent != nullptr)
        {
            tab->parent->active_children--;
        }
    }

    if (tab->previous_sibling != nullptr)
    {
        tab->previous_sibling->next_sibling = tab->next_sibling;
    }
    else if (tab->parent != nullptr)
    {
        tab->parent->first_child = tab->next_sibling;
    }
    if (tab->next_sibling != nullptr)
    {
        tab->next_sibling->previous_sibling = tab->previous_sibling;
    }

    Tab *child = tab->first_child;
    while (child != nullptr)
    {
        Tab *next = child->next_sibling;
        child->parent = nullptr;
        child->previous_sibling = nullptr;
        child->next_sibling = nullptr;
        child = next;
    }

    delete tab;
    session.registry[index].tab = nullptr;
    output += "Closed " + tab_label(id) + "\n";
    return true;
}

static bool boost_tab(Session &session, long long id, double points, string &output, string &error)
{
    Tab *tab = find_tab_mut(session, id);
    if (tab == nullptr)
    {
        error = "tab " + tab_label(id) + " does not exist";
        return false;
    }
    if (!tab->active)
    {
        error = "tab " + tab_label(id) + " is suspended";
        return false;
    }

    double old_score = tab->score;
    double bonus = tab->bonus + points;
    if (!check_range(bonus, "tab bonus is out of range", error))
    {
        return false;
    }
    double score = tab->base_score + bonus;
    if (!check_range(score, "tab score is out of range", error))
    {
        return false;
    }

    tab->bonus = bonus;
    tab->score = score;
    heap_repair(session.heap, tab->heap_index);
    output += "Boosted " + tab_label(id) + ": score " + format_score(old_score)
              + " -> " + format_score(score) + "\n";
    return true;
}

static bool advance_idle(Session &session, double minutes, const string &spelling, string &output, string &error)
{
    int count = session.heap.size;
    if (count == 0)
    {
        output += "Idle time advanced by " + spelling + " minutes\n";
        return true;
    }

    double *new_idles = new double[count];
    double *new_bases = new double[count];
    double *new_scores = new double[count];

    for (int i = 0; i < count; i++)
    {
        const Tab *tab = session.heap.items[i];
        string step_error;

        double next_idle = tab->idle + minutes;
        if (!check_range(next_idle, "idle time is out of range", step_error))
        {
            error = tab_label(tab->id) + ": " + step_error;
            delete[] new_idles;
            delete[] new_bases;
            delete[] new_scores;
            return false;
        }

        double base_score = 0;
        if (!evaluate_expression(session.formula, tab->visits, next_idle, base_score, step_error))
        {
            error = tab_label(tab->id) + ": " + step_error;
            delete[] new_idles;
            delete[] new_bases;
            delete[] new_scores;
            return false;
        }

        double next_score = base_score + tab->bonus;
        if (!check_range(next_score, "tab score is out of range", step_error))
        {
            error = tab_label(tab->id) + ": " + step_error;
            delete[] new_idles;
            delete[] new_bases;
            delete[] new_scores;
            return false;
        }

        new_idles[i] = next_idle;
        new_bases[i] = base_score;
        new_scores[i] = next_score;
    }

    for (int i = 0; i < count; i++)
    {
        session.heap.items[i]->idle = new_idles[i];
        session.heap.items[i]->base_score = new_bases[i];
        session.heap.items[i]->score = new_scores[i];
    }

    delete[] new_idles;
    delete[] new_bases;
    delete[] new_scores;

    heapify(session.heap);
    output += "Idle time advanced by " + spelling + " minutes\n";
    return true;
}

static void suspend_tabs(Session &session, long long count, string &output)
{
    Tab **blocked = nullptr;
    if (session.heap.size > 0)
    {
        blocked = new Tab *[session.heap.size];
    }

    for (long long step = 0; step < count; step++)
    {
        if (session.heap.size == 0)
        {
            output += "No more active tabs\n";
            break;
        }

        int blocked_count = 0;
        while (session.heap.items[0]->active_children != 0)
        {
            blocked[blocked_count] = heap_remove(session.heap, 0);
            blocked_count++;
        }

        Tab *tab = heap_remove(session.heap, 0);
        tab->active = false;
        if (tab->parent != nullptr)
        {
            tab->parent->active_children--;
        }

        for (int i = 0; i < blocked_count; i++)
        {
            heap_insert(session.heap, blocked[i]);
        }

        output += "Suspend " + to_string(step + 1) + ": " + tab_label(tab->id)
                  + " (score " + format_score(tab->score) + ")\n";
    }

    delete[] blocked;
}

static void list_tabs(const Session &session, string &output)
{
    string active;
    string suspended;
    for (int i = 0; i < session.registry_size; i++)
    {
        const Tab *tab = session.registry[i].tab;
        if (tab == nullptr)
        {
            continue;
        }

        if (tab->active)
        {
            if (!active.empty())
            {
                active += " | ";
            }
            long long parent_id = tab->parent == nullptr ? 0 : tab->parent->id;
            active += tab_label(tab->id) + " score=" + format_score(tab->score)
                      + " parent=" + to_string(parent_id);
        }
        else
        {
            if (!suspended.empty())
            {
                suspended += ", ";
            }
            suspended += tab_label(tab->id);
        }
    }

    output += "Active: " + (active.empty() ? string("none") : active) + "\n";
    output += "Suspended: " + (suspended.empty() ? string("none") : suspended) + "\n";
}


static int skip_spaces(const string &line, int pos)
{
    while (pos < (int)line.length() && isspace((unsigned char)line[pos]))
    {
        pos++;
    }
    return pos;
}

static string read_word(const string &line, int &pos)
{
    pos = skip_spaces(line, pos);
    int start = pos;
    while (pos < (int)line.length() && !isspace((unsigned char)line[pos]))
    {
        pos++;
    }
    return line.substr(start, pos - start);
}

void execute_command(Session &session, const string &line, string &output)
{
    if (session.ended)
    {
        return;
    }

    int pos = 0;
    string command = read_word(line, pos);
    if (command.empty())
    {
        return;
    }

    string error;
    bool ok = false;

    if (command == "FORMULA")
    {
        pos = skip_spaces(line, pos);
        string expression = line.substr(pos);
        ok = set_formula(session, expression, output, error);
    }
    else
    {
        string args[MAX_ARGS];
        int arg_count = 0;
        while (pos < (int)line.length())
        {
            string word = read_word(line, pos);
            if (word.empty())
            {
                break;
            }
            if (arg_count < MAX_ARGS)
            {
                args[arg_count] = word;
            }
            arg_count++;
        }

        if (command == "OPEN")
        {
            long long id = 0;
            long long parent = 0;
            double visits = 0;
            double idle = 0;
            string parent_text;
            string visits_text;
            string idle_text;
            if (check_arguments(arg_count, 4, "OPEN <id> parent=<p> visits=<v> idle=<m>", error)
                && parse_integer(args[0], 1, "tab id", id, error)
                && parse_field(args[1], "parent", parent_text, error)
                && parse_integer(parent_text, 0, "parent id", parent, error)
                && parse_field(args[2], "visits", visits_text, error)
                && parse_nonnegative(visits_text, "visits", visits, error)
                && parse_field(args[3], "idle", idle_text, error)
                && parse_nonnegative(idle_text, "idle", idle, error))
            {
                ok = open_tab(session, id, parent, visits, idle, output, error);
            }
        }
        else if (command == "CLOSE")
        {
            long long id = 0;
            if (check_arguments(arg_count, 1, "CLOSE <id>", error)
                && parse_integer(args[0], 1, "tab id", id, error))
            {
                ok = close_tab(session, id, output, error);
            }
        }
        else if (command == "BOOST")
        {
            long long id = 0;
            double points = 0;
            if (check_arguments(arg_count, 2, "BOOST <id> <points>", error)
                && parse_integer(args[0], 1, "tab id", id, error)
                && parse_number(args[1], points, error))
            {
                ok = boost_tab(session, id, points, output, error);
            }
        }
        else if (command == "IDLE")
        {
            double minutes = 0;
            if (check_arguments(arg_count, 1, "IDLE <minutes>", error)
                && parse_nonnegative(args[0], "minutes", minutes, error))
            {
                ok = advance_idle(session, minutes, args[0], output, error);
            }
        }
        else if (command == "SUSPEND")
        {
            long long count = 0;
            if (check_arguments(arg_count, 1, "SUSPEND <count>", error)
                && parse_integer(args[0], 1, "count", count, error))
            {
                suspend_tabs(session, count, output);
                ok = true;
            }
        }
        else if (command == "LIST")
        {
            if (check_arguments(arg_count, 0, "LIST", error))
            {
                list_tabs(session, output);
                ok = true;
            }
        }
        else if (command == "END")
        {
            if (check_arguments(arg_count, 0, "END", error))
            {
                session.ended = true;
                output += "Session ended.\n";
                ok = true;
            }
        }
        else
        {
            error = "unknown command '" + command + "'";
        }
    }

    if (!ok)
    {
        output += "Error: " + error + "\n";
    }
}
