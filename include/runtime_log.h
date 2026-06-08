/* Runtime diagnostics logging. */

#ifndef RUNTIME_LOG_H
#define RUNTIME_LOG_H

#define RUNTIME_LOG_FILENAME "gpsp-kai-mod.log"

void runtime_log_enable(const char *base_path, unsigned int enabled);
void runtime_log_printf(const char *format, ...);
void runtime_log_bytes(const char *label, const void *data, unsigned int size);
unsigned int runtime_log_is_enabled(void);

#endif
