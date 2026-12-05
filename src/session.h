#pragma once

#include <string>

#include "expression.h"
#include "heap.h"

using namespace std;

struct TabEntry
{
    long long id = 0;
    Tab *tab = nullptr;
};

struct Session
{
    TabEntry *registry = nullptr;
    int registry_size = 0;
    int registry_capacity = 0;
    MinHeap heap;
    ExpressionNode *formula = nullptr;
    string formula_text;
    bool ended = false;
};

void execute_command(Session &session, const string &line, string &output);
const Tab *find_tab(const Session &session, long long id);
void free_session(Session &session);
