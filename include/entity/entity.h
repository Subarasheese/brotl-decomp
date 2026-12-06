#ifndef ENTITY_ENTITY_H
#define ENTITY_ENTITY_H

#include "engine/rect.h"

typedef struct EntityBase EntityBase;

typedef struct EntityArray {
    int capacity;
    EntityBase **items;
    int count;
} EntityArray;

typedef struct EntityManager {
    EntityArray *pendingAdd;
    EntityArray *active;
} EntityManager;

extern unsigned int g_frameCounter;
extern Rect *g_cameraViewportRect;

void Entity_GetWorldBounds(Rect *outRect, EntityBase *entity);
void Entity_AddCenterOffset(EntityBase *entity, int *outVec);
int Entity_IsOnScreen(EntityBase *entity);
int Entity_CheckAABBOverlap(EntityBase *a, EntityBase *b);

void ActorEntity_Init(EntityBase *entity, int a, int b);
void ActorEntity_Destroy(EntityBase *entity, int flags);

EntityArray *EntityArray_Init(EntityArray *arr, int capacity);
void EntityArray_Destroy(EntityArray *arr, int flags);
void EntityArray_Clear(EntityArray *arr);
void EntityArray_Push(EntityArray *arr, EntityBase *entity);
void EntityArray_RemoveAt(EntityArray *arr, int index);
int EntityArray_Remove(EntityArray *arr, EntityBase *entity);
void EntityArray_DeleteAll(EntityArray *arr);

void EntityManager_Destroy(EntityManager *mgr, int flags);
void EntityManager_QueueAdd(EntityManager *mgr, EntityBase *entity);
void EntityManager_DeleteAllEntities(EntityManager *mgr);
int EntityManager_IsEmpty(EntityManager *mgr);
void EntityManager_DispatchAll(EntityManager *mgr, void *event);
void EntityManager_UpdateStride(EntityManager *mgr, int stride);
void EntityManager_Tick(EntityManager *mgr, int stride);

#endif
