#pragma once

// One clock per DLL. No engine containers cross the module boundary.
typedef struct {
    void (*open)(unsigned seed,unsigned rule);
    void (*seek)(int tick);
    void (*verify)(const void *data,const LLHistory *notes,int present);
    void (*close)(void);
} ReturnClock;
