#pragma once

// Pass only the public API across the DLL boundary. The two cores own
// separate scratch buffers and never share an active simulation pointer.
typedef struct {
    unsigned contextBytes, worldBytes, historyBytes;
    int (*init)(void *, unsigned, unsigned);
    unsigned (*rules)(const void *);
    void (*startHistory)(void *, LLHistory *);
    void (*advance)(void *, LLHistory *, int);
    void (*raw)(void *, int);
    int (*valid)(void *);
    unsigned (*worldHash)(const void *);
    unsigned (*tideHash)(const void *);
    unsigned (*socialHash)(const void *);
    int (*shoreHashes)(const void *, LLShoreHashes *);
    int (*blueprintHash)(const void *, unsigned *);
    int (*tasteHash)(const void *, unsigned *);
} Candidate;

#ifdef PARITY_EXPORT
#define PARITY_API __declspec(dllexport)
#else
#define PARITY_API __declspec(dllimport)
#endif
PARITY_API const Candidate *candidate_api(void);
PARITY_API int sha256(const void *data, unsigned size, char hex[65]);
