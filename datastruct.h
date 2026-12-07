#ifndef DATASTRUCT_H
#define DATASTRUCT_H

#include <stddef.h>

struct SNode;
typedef struct {
    struct SNode *top;
    size_t elemSize;
    int size;
} Stack;

void stackInit(Stack *s, size_t elemSize);
int  stackPush(Stack *s, const void *elem);
int  stackPop(Stack *s, void *out);
int  stackPeek(const Stack *s, void *out);
int  stackIsEmpty(const Stack *s);
int  stackSize(const Stack *s);
void stackToArray(const Stack *s, void *out);
void stackClear(Stack *s);

struct QNode;
typedef struct {
    struct QNode *front, *rear;
    size_t elemSize;
    int size;
} Queue;

void queueInit(Queue *q, size_t elemSize);
int  enqueue(Queue *q, const void *elem);
int  dequeue(Queue *q, void *out);
int  queueIsEmpty(const Queue *q);
void queueClear(Queue *q);

#endif