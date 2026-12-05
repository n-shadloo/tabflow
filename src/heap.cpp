#include "heap.h"


bool comes_first(const Tab &left, const Tab &right)
{
    return left.score < right.score || (left.score == right.score && left.id < right.id);
}


static void swap_tabs(MinHeap &heap, int first, int second)
{
    Tab *temp = heap.items[first];
    heap.items[first] = heap.items[second];
    heap.items[second] = temp;
    heap.items[first]->heap_index = first;
    heap.items[second]->heap_index = second;
}

static void sift_up(MinHeap &heap, int index)
{
    while (index > 0)
    {
        int parent = (index - 1) / 2;
        if (!comes_first(*heap.items[index], *heap.items[parent]))
        {
            break;
        }
        swap_tabs(heap, index, parent);
        index = parent;
    }
}

static void sift_down(MinHeap &heap, int index)
{
    while (index < heap.size / 2)
    {
        int child = index * 2 + 1;
        if (child + 1 < heap.size && comes_first(*heap.items[child + 1], *heap.items[child]))
        {
            child++;
        }
        if (!comes_first(*heap.items[child], *heap.items[index]))
        {
            break;
        }
        swap_tabs(heap, index, child);
        index = child;
    }
}

static void grow_heap(MinHeap &heap)
{
    int new_capacity = heap.capacity == 0 ? 8 : heap.capacity * 2;
    Tab **next_items = new Tab *[new_capacity];
    for (int i = 0; i < heap.size; i++)
    {
        next_items[i] = heap.items[i];
    }
    delete[] heap.items;
    heap.items = next_items;
    heap.capacity = new_capacity;
}


void heap_insert(MinHeap &heap, Tab *tab)
{
    if (heap.size == heap.capacity)
    {
        grow_heap(heap);
    }
    tab->heap_index = heap.size;
    heap.items[heap.size] = tab;
    heap.size++;
    sift_up(heap, tab->heap_index);
}

Tab *heap_remove(MinHeap &heap, int index)
{
    Tab *removed = heap.items[index];
    swap_tabs(heap, index, heap.size - 1);
    heap.size--;
    removed->heap_index = NO_HEAP_INDEX;

    if (index < heap.size)
    {
        heap_repair(heap, index);
    }

    return removed;
}

void heap_repair(MinHeap &heap, int index)
{
    if (index > 0 && comes_first(*heap.items[index], *heap.items[(index - 1) / 2]))
    {
        sift_up(heap, index);
    }
    else
    {
        sift_down(heap, index);
    }
}

void heapify(MinHeap &heap)
{
    for (int index = heap.size / 2 - 1; index >= 0; index--)
    {
        sift_down(heap, index);
    }
}

void free_heap(MinHeap &heap)
{
    delete[] heap.items;
    heap.items = nullptr;
    heap.size = 0;
    heap.capacity = 0;
}
