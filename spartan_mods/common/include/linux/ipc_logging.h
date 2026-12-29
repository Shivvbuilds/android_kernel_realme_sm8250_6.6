#ifndef _SPARTAN_IPC_LOGGING_H
#define _SPARTAN_IPC_LOGGING_H
static inline void *ipc_log_context_create(int pages, const char *name, u32 opts) { return NULL; }
static inline void ipc_log_context_destroy(void *ctxt) {}
#define ipc_log_string(ctxt, fmt, ...) do {} while (0)
#endif
