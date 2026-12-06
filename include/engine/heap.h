#ifndef ENGINE_HEAP_H
#define ENGINE_HEAP_H

extern void *g_heapHead;

int Heap_Init(void *heap, void *buffer, unsigned int size);
void *Heap_Alloc(unsigned int size, unsigned int flags);
void Heap_Free(void *ptr);

void *Mem_Alloc(unsigned int size);
void Mem_Free(void *ptr);
void operator_delete(void *ptr);
void operator_delete_array(void *ptr);

void AtExit_RunHandlers(void);
int AtExit_Register(void (*fn)(void));

#endif
