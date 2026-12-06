#ifndef DATASTRUCT_H
#define DATASTRUCT_H

#include <stddef.h>

/* ---------- Generic Stack (LIFO, linked list) ---------- */
struct SNode;                       /* hidden implementation */
typedef struct {
    struct SNode *top;
    size_t elemSize;
    int size;
} Stack;

void stackInit(Stack *s, size_t elemSize);
int  stackPush(Stack *s, const void *elem);   /* 1 = ok, 0 = alloc failure */
int  stackPop(Stack *s, void *out);           /* out may be NULL */
int  stackPeek(const Stack *s, void *out);
int  stackIsEmpty(const Stack *s);
int  stackSize(const Stack *s);
void stackToArray(const Stack *s, void *out); /* copies top first */
void stackClear(Stack *s);

/* ---------- Generic Queue (FIFO, linked list) ---------- */
struct QNode;
typedef struct {
    struct QNode *front, *rear;
    size_t elemSize;
    int size;
} Queue;

void queueInit(Queue *q, size_t elemSize);
int  enqueue(Queue *q, const void *elem);
int  dequeue(Queue *q, void *out);            /* out may be NULL */
int  queueIsEmpty(const Queue *q);
void queueClear(Queue *q);

#endif