struct EntityArray {
    int capacity;
    void **items;
    int count;
};

void EntityArray_Push(struct EntityArray *arr, void *entity)
{
    if (arr->count < arr->capacity) {
        arr->items[arr->count] = entity;
        arr->count++;
    }
}
