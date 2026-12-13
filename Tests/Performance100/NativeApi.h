#pragma once
// One table per independently compiled core. A snapshot is always passed
// back to its own DLL. These are private interfaces of the test executable.
enum { ORDINARY, SOCIAL, WORKING };
typedef struct {
    unsigned int contextBytes,worldBytes,historyBytes;
    void (*start)(void *,LLHistory *,unsigned int,int);
    void (*raw)(void *,int);
    void (*history)(void *,LLHistory *,int);
    int (*valid)(void *);
    unsigned int (*world)(const void *);
    unsigned int (*tide)(const void *);
    unsigned int (*social)(const void *);
} NativeApi;
