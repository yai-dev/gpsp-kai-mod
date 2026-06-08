/* Runtime diagnostics logging. */

#include "common.h"
#include "runtime_log.h"
#include <stdarg.h>

static unsigned int runtime_log_enabled = 0;
static char runtime_log_path[MAX_PATH];

static void runtime_log_write_prefix(FILE *log_file)
{
  ScePspDateTime now;

  if(sceRtcGetCurrentClockLocalTime(&now) == 0)
  {
    fprintf(log_file, "%04d-%02d-%02d %02d:%02d:%02d ",
     now.year, now.month, now.day, now.hour, now.minute, now.second);
  }
}

void runtime_log_enable(const char *base_path, unsigned int enabled)
{
  FILE *log_file;

  runtime_log_enabled = enabled ? 1 : 0;
  if(!runtime_log_enabled)
    return;

  snprintf(runtime_log_path, sizeof(runtime_log_path), "%s/%s",
   base_path, RUNTIME_LOG_FILENAME);

  log_file = fopen(runtime_log_path, "w");
  if(log_file)
  {
    runtime_log_write_prefix(log_file);
    fprintf(log_file, "Runtime log enabled\n");
    fclose(log_file);
  }
}

unsigned int runtime_log_is_enabled(void)
{
  return runtime_log_enabled;
}

void runtime_log_printf(const char *format, ...)
{
  FILE *log_file;
  va_list args;

  if(!runtime_log_enabled)
    return;

  log_file = fopen(runtime_log_path, "a");
  if(!log_file)
    return;

  runtime_log_write_prefix(log_file);
  va_start(args, format);
  vfprintf(log_file, format, args);
  va_end(args);
  fprintf(log_file, "\n");
  fclose(log_file);
}

void runtime_log_bytes(const char *label, const void *data, unsigned int size)
{
  const unsigned char *bytes = (const unsigned char *)data;
  FILE *log_file;
  unsigned int i;

  if(!runtime_log_enabled)
    return;

  log_file = fopen(runtime_log_path, "a");
  if(!log_file)
    return;

  runtime_log_write_prefix(log_file);
  fprintf(log_file, "%s bytes:", label);
  for(i = 0; i < size; i++)
    fprintf(log_file, " %02X", bytes[i]);
  fprintf(log_file, "\n");
  fclose(log_file);
}
