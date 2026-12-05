#pragma once

const int NO_HEAP_INDEX = -1;

struct Tab
{
    long long id = 0;
    double visits = 0;
    double idle = 0;
    double bonus = 0;
    double base_score = 0;
    double score = 0;
    bool active = true;
    int heap_index = NO_HEAP_INDEX;
    int active_children = 0;
    Tab *parent = nullptr;
    Tab *first_child = nullptr;
    Tab *previous_sibling = nullptr;
    Tab *next_sibling = nullptr;
};

struct MinHeap
{
    Tab **items = nullptr;
    int size = 0;
    int capacity = 0;
};

bool comes_first(const Tab &left, const Tab &right);

void heap_insert(MinHeap &heap, Tab *tab);
Tab *heap_remove(MinHeap &heap, int index);
void heap_repair(MinHeap &heap, int index);
void heapify(MinHeap &heap);
void free_heap(MinHeap &heap);
