#include <stdlib.h>
#include <string.h>
#include "datastruct.h"

struct SNode { struct SNode *next; unsigned char data[]; };
struct QNode { struct QNode *next; unsigned char data[]; };

/* ---------- Stack ---------- */
void stackInit(Stack *s, size_t elemSize) {
    s->top = NULL; s->elemSize = elemSize; s->size = 0;
}

int stackPush(Stack *s, const void *elem) {
    struct SNode *n = malloc(sizeof *n + s->elemSize);
    if (!n) return 0;
    memcpy(n->data, elem, s->elemSize);
    n->next = s->top;
    s->top = n;
    s->size++;
    return 1;
}

int stackPop(Stack *s, void *out) {
    if (!s->top) return 0;
    struct SNode *n = s->top;
    if (out) memcpy(out, n->data, s->elemSize);
    s->top = n->next;
    free(n);
    s->size--;
    return 1;
}

int stackPeek(const Stack *s, void *out) {
    if (!s->top) return 0;
    memcpy(out, s->top->data, s->elemSize);
    return 1;
}

int stackIsEmpty(const Stack *s) { return s->top == NULL; }
int stackSize(const Stack *s)    { return s->size; }

void stackToArray(const Stack *s, void *out) {
    unsigned char *dst = out;
    for (struct SNode *n = s->top; n; n = n->next) {
        memcpy(dst, n->data, s->elemSize);
        dst += s->elemSize;
    }
}

void stackClear(Stack *s) { while (stackPop(s, NULL)); }

/* ---------- Queue ---------- */
void queueInit(Queue *q, size_t elemSize) {
    q->front = q->rear = NULL; q->elemSize = elemSize; q->size = 0;
}

int enqueue(Queue *q, const void *elem) {
    struct QNode *n = malloc(sizeof *n + q->elemSize);
    if (!n) return 0;
    memcpy(n->data, elem, q->elemSize);
    n->next = NULL;
    if (q->rear) q->rear->next = n; else q->front = n;
    q->rear = n;
    q->size++;
    return 1;
}

int dequeue(Queue *q, void *out) {
    if (!q->front) return 0;
    struct QNode *n = q->front;
    if (out) memcpy(out, n->data, q->elemSize);
    q->front = n->next;
    if (!q->front) q->rear = NULL;
    free(n);
    q->size--;
    return 1;
}

int queueIsEmpty(const Queue *q) { return q->front == NULL; }
void queueClear(Queue *q) { while (dequeue(q, NULL)); }
