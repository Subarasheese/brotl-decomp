struct EntityArray;

struct EntityManager {
    struct EntityArray *pendingAdd;
    struct EntityArray *active;
};

extern void EntityArray_Push(struct EntityArray *arr, void *entity);

void EntityManager_QueueAdd(struct EntityManager *mgr, void *entity)
{
    EntityArray_Push(mgr->pendingAdd, entity);
}
