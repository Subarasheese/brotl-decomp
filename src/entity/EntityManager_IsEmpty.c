struct EntityArray {
    int capacity;
    void **items;
    int count;
};

struct EntityManager {
    struct EntityArray *pendingAdd;
    struct EntityArray *active;
};

int EntityManager_IsEmpty(const struct EntityManager *mgr)
{
    int empty = 0;
    if (mgr->active->count == 0 && mgr->pendingAdd->count == 0)
        empty = 1;
    return empty;
}
