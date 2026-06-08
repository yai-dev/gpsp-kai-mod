/* Raw FAT reader used as a ROM loading fallback for non-ASCII filenames. */

#ifndef RAW_FAT_H
#define RAW_FAT_H

typedef struct
{
  char display_name[MAX_FILE];
  char short_name[16];
  u32 start_cluster;
  u32 size;
  u8 attributes;
} raw_fat_dir_entry;

u32 raw_fat_list_directory(char *path, char **wildcards,
 raw_fat_dir_entry **entries, u32 *entry_count, u32 include_files,
 u32 include_dirs);
void raw_fat_run_diagnostic(void);
void raw_fat_free_entries(raw_fat_dir_entry *entries);
u32 raw_fat_select_file(char *path, raw_fat_dir_entry *entry);
void raw_fat_clear_selected_file(void);
u32 raw_fat_selected_file_matches(char *path, char *name);
u32 raw_fat_selected_file_size(void);
s32 raw_fat_read_selected_file(u32 offset, void *buffer, u32 size);

#endif
