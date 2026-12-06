struct EntityArray {
    int capacity;
    void **items;
    int count;
};

void EntityArray_RemoveAt(struct EntityArray *arr, int index)
{
    arr->count--;
    arr->items[index] = arr->items[arr->count];
}
