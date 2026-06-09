/* unofficial gameplaySP kai
 *
 * Copyright (C) 2006 Exophase <exophase@gmail.com>
 * Copyright (C) 2007 takka <takka@tfact.net>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public Licens e as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

/******************************************************************************
 * gui.c
 * GUI handling
 ******************************************************************************/

/******************************************************************************
 * Header includes
 ******************************************************************************/
#include "common.h"
#include "runtime_log.h"

/******************************************************************************
 * Macro definitions
 ******************************************************************************/
#define STATUS_ROWS 0
#define CURRENT_DIR_ROWS 1
#define FILE_LIST_POSITION 10
#define DIR_LIST_POSITION 360
#define PAGE_SCROLL_NUM 5

#define GPSP_CONFIG_FILENAME "gpsp.cfg"

#define GAMEPAD_MENU_WIDTH 15


#define GPSP_CONFIG_HEADER     "gpSP"
#define GPSP_CONFIG_HEADER_U32 0x50537067
const u32 gpsp_config_ver = 0x00010000;
gpsp_config_t g_gpsp_config;

#define GAME_CONFIG_HEADER     "gcfg"
#define GAME_CONFIG_HEADER_U32 0x67666367
const u32 game_config_ver = 0x00010000;
game_config_t g_game_config;

#define MAKE_MENU(name, init_function, passive_function)                      \
  MENU_TYPE name##_menu =                                                     \
  {                                                                           \
    init_function,                                                            \
    passive_function,                                                         \
    name##_options,                                                           \
    sizeof(name##_options) / sizeof(MENU_OPTION_TYPE)                         \
  }                                                                           \

#define GAMEPAD_CONFIG_OPTION(display_string, number)                         \
{                                                                             \
  NULL,                                                                       \
  menu_fix_gamepad_help,                                                      \
  NULL,                                                                       \
  display_string,                                                             \
  gamepad_config_buttons,                                                     \
  gamepad_config_map + gamepad_config_line_to_button[number],                 \
  sizeof(gamepad_config_buttons) / sizeof(gamepad_config_buttons[0]),         \
  gamepad_help[gamepad_config_map[                                            \
   gamepad_config_line_to_button[number]]],                                   \
  number,                                                                     \
  STRING_SELECTION_TYPE                                                       \
}                                                                             \

#define ANALOG_CONFIG_OPTION(display_string, number)                          \
{                                                                             \
  NULL,                                                                       \
  menu_fix_analog_help,                                                       \
  NULL,                                                                       \
  display_string,                                                             \
  gamepad_config_buttons,                                                     \
  gamepad_config_map + analog_config_line_to_button[number],                  \
  sizeof(gamepad_config_buttons) / sizeof(gamepad_config_buttons[0]),         \
  gamepad_help[gamepad_config_map[                                            \
   analog_config_line_to_button[number]]],                                    \
  number,                                                                     \
  STRING_SELECTION_TYPE                                                       \
}                                                                             \

#define CHEAT_OPTION(number)                                                  \
{                                                                             \
  NULL,                                                                       \
  NULL,                                                                       \
  NULL,                                                                       \
  cheat_format_str[number],                                                   \
  enable_disable_options,                                                     \
  &(g_game_config.cheats_flag[number].cheat_active),                          \
  2,                                                                          \
  msg[MSG_CHEAT_MENU_HELP_0],                                                 \
  (number) % 10,                                                              \
  STRING_SELECTION_TYPE                                                       \
}                                                                             \

#define ACTION_OPTION(action_function, passive_function, display_string,      \
 help_string, line_number)                                                    \
{                                                                             \
  action_function,                                                            \
  passive_function,                                                           \
  NULL,                                                                       \
  display_string,                                                             \
  NULL,                                                                       \
  NULL,                                                                       \
  0,                                                                          \
  help_string,                                                                \
  line_number,                                                                \
  ACTION_TYPE                                                                 \
}                                                                             \

#define SUBMENU_OPTION(sub_menu, display_string, help_string, line_number)    \
{                                                                             \
  NULL,                                                                       \
  NULL,                                                                       \
  sub_menu,                                                                   \
  display_string,                                                             \
  NULL,                                                                       \
  NULL,                                                                       \
  sizeof(sub_menu) / sizeof(MENU_OPTION_TYPE),                                \
  help_string,                                                                \
  line_number,                                                                \
  SUBMENU_TYPE                                                                \
}                                                                             \

#define SELECTION_OPTION(passive_function, display_string, options,           \
 option_ptr, num_options, help_string, line_number, type)                     \
{                                                                             \
  NULL,                                                                       \
  passive_function,                                                           \
  NULL,                                                                       \
  display_string,                                                             \
  options,                                                                    \
  option_ptr,                                                                 \
  num_options,                                                                \
  help_string,                                                                \
  line_number,                                                                \
  type                                                                        \
}                                                                             \

#define ACTION_SELECTION_OPTION(action_function, passive_function,            \
 display_string, options, option_ptr, num_options, help_string, line_number,  \
 type)                                                                        \
{                                                                             \
  action_function,                                                            \
  passive_function,                                                           \
  NULL,                                                                       \
  display_string,                                                             \
  options,                                                                    \
  option_ptr,                                                                 \
  num_options,                                                                \
  help_string,                                                                \
  line_number,                                                                \
  type | ACTION_TYPE                                                          \
}                                                                             \

#define STRING_SELECTION_OPTION(passive_function, display_string, options,    \
 option_ptr, num_options, help_string, line_number)                           \
  SELECTION_OPTION(passive_function, display_string, options,                 \
   option_ptr, num_options, help_string, line_number, STRING_SELECTION_TYPE)  \

#define NUMERIC_SELECTION_OPTION(passive_function, display_string,            \
 option_ptr, num_options, help_string, line_number)                           \
  SELECTION_OPTION(passive_function, display_string, NULL, option_ptr,        \
   num_options, help_string, line_number, NUMBER_SELECTION_TYPE)              \

#define STRING_SELECTION_ACTION_OPTION(action_function, passive_function,     \
 display_string, options, option_ptr, num_options, help_string, line_number)  \
  ACTION_SELECTION_OPTION(action_function, passive_function,                  \
   display_string,  options, option_ptr, num_options, help_string,            \
   line_number, STRING_SELECTION_TYPE)                                        \

#define NUMERIC_SELECTION_ACTION_OPTION(action_function, passive_function,    \
 display_string, option_ptr, num_options, help_string, line_number)           \
  ACTION_SELECTION_OPTION(action_function, passive_function,                  \
   display_string,  NULL, option_ptr, num_options, help_string,               \
   line_number, NUMBER_SELECTION_TYPE)                                        \

#define NUMERIC_SELECTION_HIDE_OPTION(action_function,                        \
 passive_function, display_string, option_ptr, num_options, help_string,      \
 line_number)                                                                 \
  ACTION_SELECTION_OPTION(action_function, passive_function,                  \
   display_string, NULL, option_ptr, num_options, help_string,                \
   line_number, NUMBER_SELECTION_TYPE)                                        \

typedef enum
{
  NUMBER_SELECTION_TYPE = 0x01,
  STRING_SELECTION_TYPE = 0x02,
  SUBMENU_TYPE          = 0x04,
  ACTION_TYPE           = 0x08
} MENU_OPTION_TYPE_ENUM;

struct _MENU_OPTION_TYPE
{
  void (* action_function)();
  void (* passive_function)();
  struct _MENU_TYPE *sub_menu;
  char *display_string;
  void *options;
  u32 *current_option;
  u32 num_options;
  char *help_string;
  u32 line_number;
  MENU_OPTION_TYPE_ENUM option_type;
};

struct _MENU_TYPE
{
  void (* init_function)();
  void (* passive_function)();
  struct _MENU_OPTION_TYPE *options;
  u32 num_options;
};

typedef struct _MENU_OPTION_TYPE MENU_OPTION_TYPE;
typedef struct _MENU_TYPE MENU_TYPE;


typedef enum
{
  MAIN_MENU,
  GAMEPAD_MENU,
  SAVESTATE_MENU,
  FRAMESKIP_MENU,
  CHEAT_MENU,
  ADHOC_MENU,
  MISC_MENU
} MENU_ENUM;

/******************************************************************************
 * Global variables
 ******************************************************************************/
char g_default_rom_dir[MAX_PATH];
char g_default_save_dir[MAX_PATH];
char g_default_cfg_dir[MAX_PATH];
char g_default_ss_dir[MAX_PATH];
char g_default_cheat_dir[MAX_PATH];
u32 g_savestate_slot_num = 0;

/******************************************************************************
 * Local variables
 ******************************************************************************/
static char m_font[MAX_PATH];
static char s_font[MAX_PATH];
static u32 menu_cheat_page = 0;
static u32 gamepad_config_line_to_button[] = { 8, 6, 7, 9, 1, 2, 3, 0, 4, 5, 11, 10 };
static u32 analog_config_line_to_button[] = { 8, 6, 7, 9 };

typedef struct
{
  char *display_name;
  char *load_name;
  u32 raw_available;
  raw_fat_dir_entry raw_entry;
} file_browser_entry;

/******************************************************************************
 * Local function declarations
 ******************************************************************************/
static void get_savestate_snapshot(char *savestate_filename, u32 slot_num);
static void get_savestate_filename(u32 slot, char *name_buffer);
static int sort_file_entry_function(const void *dest_entry_ptr, const void *src_entry_ptr);
static u32 parse_line(char *current_line, char *current_str);
static void print_status(u32 mode);
static void get_timestamp_string(char *buffer, u16 msg_id, u16 year, u16 mon, u16 day, u16 wday, u16 hour, u16 min, u16 sec, u32 msec);
static void save_ss_bmp(u16 *image);
void _flush_cache();
void button_up_wait();
void init_gpsp_config();
static u32 directory_exists(char *path);
static u32 ensure_directory_exists(char *path);
static u32 filename_matches_wildcards(char *file_name, char **wildcards, s32 *ext_pos);
static void build_psp_dirent_name(char *buffer, u32 buffer_size,
 SceIoDirent *dirent, SceIoFatDirentPrivate *fat_dirent);
static char *duplicate_browser_name(char *name);
static void make_fallback_display_name(char *display_name, u32 display_name_size,
 char *primary_name, char *load_name);
static void build_child_path(char *output, u32 output_size, char *parent,
 char *child);
static void build_parent_path(char *path);

static int sort_file_entry_function(const void *dest_entry_ptr, const void *src_entry_ptr)
{
  const file_browser_entry *dest_entry = (const file_browser_entry *)dest_entry_ptr;
  const file_browser_entry *src_entry = (const file_browser_entry *)src_entry_ptr;

  if(src_entry->display_name[0] == '.')
    return 1;

  if(dest_entry->display_name[0] == '.')
    return -1;

  return strcasecmp(dest_entry->display_name, src_entry->display_name);
}

static u32 directory_exists(char *path)
{
  SceUID dir = sceIoDopen(path);

  if(dir >= 0)
  {
    sceIoDclose(dir);
    return 1;
  }

  return 0;
}

static u32 ensure_directory_exists(char *path)
{
  char temp_path[MAX_PATH];
  char *cursor;
  u32 length;

  if(path[0] == 0)
    return 0;

  if(directory_exists(path))
    return 1;

  snprintf(temp_path, sizeof(temp_path), "%s", path);
  length = strlen(temp_path);

  while(length > 1 && temp_path[length - 1] == '/')
    temp_path[--length] = 0;

  cursor = temp_path;
  while(*cursor)
  {
    if(*cursor == '/')
    {
      *cursor = 0;
      if(temp_path[0] != 0 && strcmp(temp_path, ".") &&
       !directory_exists(temp_path))
      {
        sceIoMkdir(temp_path, 0777);
      }
      *cursor = '/';
    }
    cursor++;
  }

  if(!directory_exists(temp_path))
    sceIoMkdir(temp_path, 0777);

  if(directory_exists(temp_path))
  {
    runtime_log_printf("directory ready path=%s", temp_path);
    return 1;
  }

  runtime_log_printf("directory create failed path=%s", temp_path);
  return 0;
}

static u32 filename_matches_wildcards(char *file_name, char **wildcards, s32 *ext_pos)
{
  u32 i;
  u32 file_name_length = strlen(file_name);

  *ext_pos = 0;
  if(file_name_length < 4)
    return 0;

  if(file_name[file_name_length - 4] == '.')
    *ext_pos = file_name_length - 4;
  else if(file_name[file_name_length - 3] == '.')
    *ext_pos = file_name_length - 3;
  else
    return 0;

  for(i = 0; wildcards[i] != NULL; i++)
  {
    if(!strcasecmp((file_name + *ext_pos), wildcards[i]))
      return 1;
  }

  return 0;
}

static u32 bounded_string_length(char *value, u32 max_length)
{
  u32 length;

  for(length = 0; length < max_length; length++)
  {
    if(value[length] == 0)
      break;
  }

  return length;
}

static u32 is_sjis_lead(u8 value)
{
  return ((value >= 0x81) && (value <= 0x9F)) ||
   ((value >= 0xE0) && (value <= 0xFC));
}

static u32 is_sjis_trail(u8 value)
{
  return (value >= 0x40) && (value <= 0xFC) && (value != 0x7F);
}

static u32 is_valid_sjis_fragment(char *value)
{
  u8 *current = (u8 *)value;

  while(*current)
  {
    if(*current < 0x80)
    {
      current++;
    }
    else if((*current >= 0xA1) && (*current <= 0xDF))
    {
      current++;
    }
    else if(is_sjis_lead(*current) && is_sjis_trail(*(current + 1)))
    {
      current += 2;
    }
    else
    {
      return 0;
    }
  }

  return 1;
}

static void append_name_fragment(char *buffer, u32 buffer_size, char *fragment)
{
  u32 buffer_length = strlen(buffer);
  u32 fragment_length = strlen(fragment);
  u32 copy_length;

  if(fragment_length == 0 || buffer_length >= (buffer_size - 1))
    return;

  if((buffer_length >= fragment_length) &&
   !memcmp(buffer + buffer_length - fragment_length, fragment, fragment_length))
    return;

  copy_length = buffer_size - buffer_length - 1;
  if(copy_length > fragment_length)
    copy_length = fragment_length;

  memcpy(buffer + buffer_length, fragment, copy_length);
  buffer[buffer_length + copy_length] = 0;
}

static void build_psp_dirent_name(char *buffer, u32 buffer_size,
 SceIoDirent *dirent, SceIoFatDirentPrivate *fat_dirent)
{
  u32 offset;
  u32 fragment_length;
  char *fragment;

  buffer[0] = 0;

  if(dirent->d_name[0])
    snprintf(buffer, buffer_size, "%s", dirent->d_name);

  for(offset = 0; offset < sizeof(fat_dirent->l_name); offset += fragment_length + 1)
  {
    fragment = fat_dirent->l_name + offset;
    fragment_length = bounded_string_length(fragment, sizeof(fat_dirent->l_name) - offset);

    if(fragment_length && is_valid_sjis_fragment(fragment))
      append_name_fragment(buffer, buffer_size, fragment);

    if(fragment_length == 0)
      continue;
  }

  if(buffer[0] == 0 && fat_dirent->s_name[0])
    snprintf(buffer, buffer_size, "%s", fat_dirent->s_name);
}

static char *duplicate_browser_name(char *name)
{
  u32 name_length = strlen(name);
  char *copy = (char *)malloc(name_length + 1);

  if(copy)
    memcpy(copy, name, name_length + 1);

  return copy;
}

static void make_fallback_display_name(char *display_name, u32 display_name_size,
 char *primary_name, char *load_name)
{
  if(primary_name[0])
    snprintf(display_name, display_name_size, "%s", primary_name);
  else
    snprintf(display_name, display_name_size, "%s", load_name);
}

static void build_child_path(char *output, u32 output_size, char *parent,
 char *child)
{
  u32 parent_length;
  u32 child_length;
  u32 output_offset;

  parent_length = strlen(parent);
  if(parent_length >= output_size)
    parent_length = output_size - 1;

  memcpy(output, parent, parent_length);
  output_offset = parent_length;

  if(output_offset && output[output_offset - 1] != '/' &&
   output_offset < (output_size - 1))
    output[output_offset++] = '/';

  child_length = strlen(child);
  if(child_length > (output_size - output_offset - 1))
    child_length = output_size - output_offset - 1;

  memcpy(output + output_offset, child, child_length);
  output[output_offset + child_length] = 0;
}

static void build_parent_path(char *path)
{
  char *slash;
  u32 length;

  length = strlen(path);
  while(length > 0 && path[length - 1] == '/')
  {
    path[length - 1] = 0;
    length--;
  }

  slash = strrchr(path, '/');
  if(!slash)
    return;

  if(slash == path)
  {
    path[1] = 0;
    return;
  }

  if((slash > path) && (slash[-1] == ':'))
  {
    slash[1] = 0;
    return;
  }

  *slash = 0;
}

/******************************************************************************
 * Global functions
 ******************************************************************************/
/*--------------------------------------------------------
  Generic file load
--------------------------------------------------------*/
s32 load_file(char **wildcards, char *result,char *default_dir_name)
{
  SceUID current_dir;
  SceIoDirent current_file;
  SceIoFatDirentPrivate fat_dirent;
  char current_dir_name[MAX_PATH];
  char current_dir_short[81];
  u32 current_dir_length;
  u32 total_filenames_allocated;
  u32 total_dirnames_allocated;
  file_browser_entry *file_list;
  file_browser_entry *dir_list;
  u32 num_files;
  u32 num_dirs;
  char *file_name;
  char *match_name;
  char *load_name;
  s32 ext_pos = -1;
  s32 match_ext_pos = -1;
  s32 read_result;
  u32 matched_file;
  s32 return_value = 1;
  u32 current_file_selection;
  u32 current_file_scroll_value;
  u32 current_dir_selection;
  u32 current_dir_scroll_value;
  u32 current_file_in_scroll;
  u32 current_dir_in_scroll;
  u32 current_file_number, current_dir_number;
  u32 current_column = 0;
  u32 font_height;
  u32 file_list_rows;
  u32 repeat;
  u32 i;
  gui_action_type gui_action;
  char utf8[2048];
  char display_name[MAX_PATH];
  char reconstructed_name[MAX_PATH];
#ifdef ENABLE_RAW_FAT_BROWSER
  raw_fat_dir_entry *raw_entries;
  u32 raw_entry_count;
  raw_fat_dir_entry *raw_dir_entries;
  u32 raw_dir_entry_count;
#endif
  char next_dir_name[MAX_PATH];

  runtime_log_printf("load_file default_dir=%s main_path=%s",
   default_dir_name ? default_dir_name : "(null)", main_path);

  if (default_dir_name != NULL)
  {
    s32 chdir_result = chdir(default_dir_name);
    runtime_log_printf("load_file chdir(%s)=%d", default_dir_name, chdir_result);
  }
  getcwd(current_dir_name, MAX_PATH);

  while(return_value == 1)
  {
    if(quit_flag)
    {
      runtime_log_printf("quit requested from exit callback in file browser");
      quit(0);
    }

    current_file_selection = 0;
    current_file_scroll_value = 0;
    current_dir_selection = 0;
    current_dir_scroll_value = 0;
    current_file_in_scroll = 0;
    current_dir_in_scroll = 0;

    total_filenames_allocated = 32;
    total_dirnames_allocated = 32;
    file_list = (file_browser_entry *)malloc(sizeof(file_browser_entry) * 32);
    dir_list = (file_browser_entry *)malloc(sizeof(file_browser_entry) * 32);
    memset(file_list, 0, sizeof(file_browser_entry) * 32);
    memset(dir_list, 0, sizeof(file_browser_entry) * 32);

    num_files = 0;
    num_dirs = 0;
#ifdef ENABLE_RAW_FAT_BROWSER
    raw_entries = NULL;
    raw_dir_entries = NULL;
#endif
    font_height = fbm_getheight();
    file_list_rows = 259 / font_height;
    if(file_list_rows <= CURRENT_DIR_ROWS)
      file_list_rows = CURRENT_DIR_ROWS + 1;

    current_dir = sceIoDopen(current_dir_name);
    runtime_log_printf("file_browser scan dir=%s sceIoDopen=%d", current_dir_name, current_dir);

    while(current_dir >= 0)
    {
      if(quit_flag)
      {
        runtime_log_printf("quit requested from exit callback while scanning files");
        quit(0);
      }

      memset(&current_file, 0, sizeof(current_file));
      memset(&fat_dirent, 0, sizeof(fat_dirent));
      fat_dirent.size = sizeof(fat_dirent);
      current_file.d_private = &fat_dirent;

      read_result = sceIoDread(current_dir, &current_file);
      if(read_result <= 0)
      {
        runtime_log_printf("file_browser sceIoDread=%d end", read_result);
        break;
      }

      build_psp_dirent_name(reconstructed_name, sizeof(reconstructed_name),
       &current_file, &fat_dirent);

      file_name = reconstructed_name[0] ? reconstructed_name : current_file.d_name;
      match_name = file_name;
      load_name = file_name;
      matched_file = 0;

      if((file_name[0] != '.') || (file_name[1] == '.'))
      {
        if(current_file.d_stat.st_attr & FIO_SO_IFDIR)
        {
          dir_list[num_dirs].display_name = duplicate_browser_name(file_name);
          dir_list[num_dirs].load_name = duplicate_browser_name(file_name);

          if(dir_list[num_dirs].display_name && dir_list[num_dirs].load_name)
            num_dirs++;
          else
          {
            free(dir_list[num_dirs].display_name);
            free(dir_list[num_dirs].load_name);
            memset(&dir_list[num_dirs], 0, sizeof(file_browser_entry));
          }
        }
        else
        {
          if(filename_matches_wildcards(file_name, wildcards, &ext_pos))
          {
            match_name = file_name;
            load_name = file_name;
            matched_file = 1;
          }
          else if(filename_matches_wildcards(current_file.d_name, wildcards, &match_ext_pos))
          {
            match_name = current_file.d_name;
            load_name = current_file.d_name;
            ext_pos = match_ext_pos;
            matched_file = 1;
          }
          else if(filename_matches_wildcards(fat_dirent.s_name, wildcards, &match_ext_pos))
          {
            match_name = current_file.d_name[0] ? current_file.d_name : fat_dirent.s_name;
            load_name = fat_dirent.s_name;
            ext_pos = match_ext_pos;
            matched_file = 1;
          }

          if(matched_file)
          {
            make_fallback_display_name(display_name, sizeof(display_name),
             match_name, load_name);

            file_list[num_files].display_name = duplicate_browser_name(display_name);
            file_list[num_files].load_name = duplicate_browser_name(load_name);

            if(file_list[num_files].display_name && file_list[num_files].load_name)
            {
              num_files++;
            }
            else
            {
              free(file_list[num_files].display_name);
              free(file_list[num_files].load_name);
              file_list[num_files].display_name = NULL;
              file_list[num_files].load_name = NULL;
            }
          }
        }

        if(num_files == total_filenames_allocated)
        {
          file_list = (file_browser_entry *)realloc(file_list, sizeof(file_browser_entry) *
           total_filenames_allocated * 2);
          memset(file_list + total_filenames_allocated, 0,
           sizeof(file_browser_entry) * total_filenames_allocated);
          total_filenames_allocated *= 2;
        }

        if(num_dirs == total_dirnames_allocated)
        {
          dir_list = (file_browser_entry *)realloc(dir_list, sizeof(file_browser_entry) *
           total_dirnames_allocated * 2);
          memset(dir_list + total_dirnames_allocated, 0,
           sizeof(file_browser_entry) * total_dirnames_allocated);
          total_dirnames_allocated *= 2;
        }
      }
    }

    qsort((void *)file_list, num_files, sizeof(file_browser_entry), sort_file_entry_function);
    qsort((void *)dir_list, num_dirs, sizeof(file_browser_entry), sort_file_entry_function);
    runtime_log_printf("file_browser scan result files=%u dirs=%u", num_files, num_dirs);

    if(current_dir >= 0)
      sceIoDclose(current_dir);

#ifdef ENABLE_RAW_FAT_BROWSER
    show_progress_status(msg[MSG_SCAN_ROMS]);
    if(raw_fat_list_directory(current_dir_name, wildcards, &raw_entries,
     &raw_entry_count, 1, 0))
    {
      for(i = 0; i < num_files; i++)
      {
        free(file_list[i].display_name);
        free(file_list[i].load_name);
      }
      free(file_list);

      total_filenames_allocated = raw_entry_count ? raw_entry_count : 1;
      file_list = (file_browser_entry *)malloc(sizeof(file_browser_entry) *
       total_filenames_allocated);
      memset(file_list, 0, sizeof(file_browser_entry) * total_filenames_allocated);
      num_files = 0;

      for(i = 0; i < raw_entry_count; i++)
      {
        file_list[num_files].display_name =
         duplicate_browser_name(raw_entries[i].display_name);
        file_list[num_files].load_name =
         duplicate_browser_name(raw_entries[i].display_name);
        file_list[num_files].raw_available = 1;
        file_list[num_files].raw_entry = raw_entries[i];

        if(file_list[num_files].display_name && file_list[num_files].load_name)
          num_files++;
        else
        {
          free(file_list[num_files].display_name);
          free(file_list[num_files].load_name);
          memset(&file_list[num_files], 0, sizeof(file_browser_entry));
        }
      }

      raw_fat_free_entries(raw_entries);
      qsort((void *)file_list, num_files, sizeof(file_browser_entry),
       sort_file_entry_function);
      runtime_log_printf("file_browser using raw_fat files=%u", num_files);
    }

    if(raw_fat_list_directory(current_dir_name, wildcards, &raw_dir_entries,
     &raw_dir_entry_count, 0, 1))
    {
      for(i = 0; i < num_dirs; i++)
      {
        free(dir_list[i].display_name);
        free(dir_list[i].load_name);
      }
      free(dir_list);

      total_dirnames_allocated = raw_dir_entry_count ? raw_dir_entry_count : 1;
      dir_list = (file_browser_entry *)malloc(sizeof(file_browser_entry) *
       total_dirnames_allocated);
      memset(dir_list, 0, sizeof(file_browser_entry) * total_dirnames_allocated);
      num_dirs = 0;

      for(i = 0; i < raw_dir_entry_count; i++)
      {
        dir_list[num_dirs].display_name =
         duplicate_browser_name(raw_dir_entries[i].display_name);
        dir_list[num_dirs].load_name =
         duplicate_browser_name(raw_dir_entries[i].display_name);
        dir_list[num_dirs].raw_available = 1;
        dir_list[num_dirs].raw_entry = raw_dir_entries[i];

        if(dir_list[num_dirs].display_name && dir_list[num_dirs].load_name)
          num_dirs++;
        else
        {
          free(dir_list[num_dirs].display_name);
          free(dir_list[num_dirs].load_name);
          memset(&dir_list[num_dirs], 0, sizeof(file_browser_entry));
        }
      }

      raw_fat_free_entries(raw_dir_entries);
      qsort((void *)dir_list, num_dirs, sizeof(file_browser_entry),
       sort_file_entry_function);
      runtime_log_printf("file_browser using raw_fat dirs=%u", num_dirs);
    }
#endif

    current_dir_length = strlen(current_dir_name);

    if(current_dir_length > 80)
    {
      memcpy(current_dir_short, "...", 3);
      memcpy(current_dir_short + 3,
       current_dir_name + current_dir_length - 77, 77);
      current_dir_short[80] = 0;
    }
    else
    {
      memcpy(current_dir_short, current_dir_name,
       current_dir_length + 1);
    }

    repeat = 1;

    if(num_files == 0)
      current_column = 1;

  clear_screen(COLOR_BG);
  flip_screen();
  clear_screen(COLOR_BG);
  {
    while(repeat)
    {
      if(quit_flag)
      {
        runtime_log_printf("quit requested from exit callback in file browser menu");
        quit(0);
      }

      gui_action = get_gui_input();

      switch(gui_action)
      {
        case CURSOR_DOWN:
          if(current_column == 0)
          {
            if(current_file_selection < (num_files - 1))
            {
              current_file_selection++;
              if(current_file_in_scroll == (file_list_rows - CURRENT_DIR_ROWS - 1))
              {
                clear_screen(COLOR_BG);
                current_file_scroll_value++;
              }
              else
              {
                current_file_in_scroll++;
              }
            }
          }
          else
          {
            if(current_dir_selection < (num_dirs - 1))
            {
              current_dir_selection++;
              if(current_dir_in_scroll == (file_list_rows - CURRENT_DIR_ROWS - 1))
              {
                clear_screen(COLOR_BG);
                current_dir_scroll_value++;
              }
              else
              {
                current_dir_in_scroll++;
              }
            }
          }

          break;

        case CURSOR_RTRIGGER:
          if(current_column == 0)
          {
            if(num_files > PAGE_SCROLL_NUM)
            {
              if(current_file_selection < (num_files - PAGE_SCROLL_NUM))
              {
                current_file_selection += PAGE_SCROLL_NUM;
                if(current_file_in_scroll >= (file_list_rows - CURRENT_DIR_ROWS - PAGE_SCROLL_NUM))
                {
                  clear_screen(COLOR_BG);
                  current_file_scroll_value += PAGE_SCROLL_NUM;
                }
                else
                {
                  current_file_in_scroll += PAGE_SCROLL_NUM;
                }
              }
            }
          }
          else
          {
            if(num_dirs > PAGE_SCROLL_NUM)
            {
              if(current_dir_selection < (num_dirs - PAGE_SCROLL_NUM))
              {
                current_dir_selection += PAGE_SCROLL_NUM;
                if(current_dir_in_scroll >= (file_list_rows - CURRENT_DIR_ROWS - PAGE_SCROLL_NUM))
                {
                  clear_screen(COLOR_BG);
                  current_dir_scroll_value += PAGE_SCROLL_NUM;
                }
                else
                {
                  current_dir_in_scroll += PAGE_SCROLL_NUM;
                }
              }
            }
          }
          break;

        case CURSOR_UP:
          if(current_column == 0)
          {
            if(current_file_selection)
            {
              current_file_selection--;
              if(current_file_in_scroll == 0)
              {
                clear_screen(COLOR_BG);
                current_file_scroll_value--;
              }
              else
              {
                current_file_in_scroll--;
              }
            }
          }
          else
          {
            if(current_dir_selection)
            {
              current_dir_selection--;
              if(current_dir_in_scroll == 0)
              {
                clear_screen(COLOR_BG);
                current_dir_scroll_value--;
              }
              else
              {
                current_dir_in_scroll--;
              }
            }
          }
          break;

        case CURSOR_LTRIGGER:
          if(current_column == 0)
          {
            if(current_file_selection >= PAGE_SCROLL_NUM)
            {
              current_file_selection -= PAGE_SCROLL_NUM;
              if(current_file_in_scroll < PAGE_SCROLL_NUM)
              {
                clear_screen(COLOR_BG);
                current_file_scroll_value -= PAGE_SCROLL_NUM;
              }
              else
              {
                current_file_in_scroll -= PAGE_SCROLL_NUM;
              }
            }
          }
          else
          {
            if(current_dir_selection >= PAGE_SCROLL_NUM)
            {
              current_dir_selection -= PAGE_SCROLL_NUM;
              if(current_dir_in_scroll < PAGE_SCROLL_NUM)
              {
                clear_screen(COLOR_BG);
                current_dir_scroll_value -= PAGE_SCROLL_NUM;
              }
              else
              {
                current_dir_in_scroll -= PAGE_SCROLL_NUM;
              }
            }
          }
          break;

        case CURSOR_RIGHT:
          if(current_column == 0)
          {
            if(num_dirs != 0)
              current_column = 1;
          }
          break;

        case CURSOR_LEFT:
          if(current_column == 1)
          {
            if(num_files != 0)
              current_column = 0;
          }
          break;

        case CURSOR_SELECT:
          if(current_column == 1)
          {
            if(num_dirs != 0)
            {
              repeat = 0;
              if(!strcmp(dir_list[current_dir_selection].load_name, ".."))
                build_parent_path(current_dir_name);
              else
              {
                build_child_path(next_dir_name, sizeof(next_dir_name),
                 current_dir_name, dir_list[current_dir_selection].load_name);
                snprintf(current_dir_name, sizeof(current_dir_name), "%s",
                 next_dir_name);
              }
              chdir(current_dir_name);
              runtime_log_printf("file_browser enter dir=%s", current_dir_name);
            }
          }
          else
          {
            if(num_files != 0)
            {
              repeat = 0;
              return_value = 0;
              if(file_list[current_file_selection].raw_available)
                raw_fat_select_file(current_dir_name,
                 &file_list[current_file_selection].raw_entry);
              else
                raw_fat_clear_selected_file();
              strcpy(result, file_list[current_file_selection].load_name);
              strcpy(rom_path, current_dir_name);
              runtime_log_printf("file_browser selected file=%s path=%s raw=%u",
               result, rom_path, file_list[current_file_selection].raw_available);
            }
          }
          break;

        case CURSOR_BACK:

          if(!strcmp(current_dir_name, "ms0:/PSP"))
            break;

          repeat = 0;
          build_parent_path(current_dir_name);
          chdir(current_dir_name);
          runtime_log_printf("file_browser back dir=%s", current_dir_name);
          break;

        case CURSOR_EXIT:
          return_value = -1;
          repeat = 0;
          break;

        default:
          ;
          break;
      }
      print_status(1);
      PRINT_STRING_BG_SJIS(utf8, current_dir_short, COLOR_ROM_INFO, COLOR_BG, 0, (CURRENT_DIR_ROWS * font_height));
      PRINT_STRING_BG(msg[MSG_RETURN_MENU], COLOR_HELP_TEXT, COLOR_BG, 20, 260);

      for(i = 0, current_file_number = i + current_file_scroll_value;
       i < (file_list_rows - CURRENT_DIR_ROWS); i++, current_file_number++)
      {
        if(current_file_number < num_files)
        {
          if((current_file_number == current_file_selection) &&
           (current_column == 0))
          {
            PRINT_STRING_BG_SJIS(utf8, file_list[current_file_number].display_name, COLOR_ACTIVE_ITEM,
             COLOR_BG, FILE_LIST_POSITION, ((i + CURRENT_DIR_ROWS + 1) * font_height));
          }
          else
          {
            PRINT_STRING_BG_SJIS(utf8, file_list[current_file_number].display_name, COLOR_INACTIVE_ITEM,
             COLOR_BG, FILE_LIST_POSITION, ((i + CURRENT_DIR_ROWS + 1) * font_height));
          }
        }
      }

      for(i = 0, current_dir_number = i + current_dir_scroll_value;
       i < (file_list_rows - CURRENT_DIR_ROWS); i++, current_dir_number++)
      {
        if(current_dir_number < num_dirs)
        {
          if((current_dir_number == current_dir_selection) &&
           (current_column == 1))
          {
            PRINT_STRING_BG_SJIS(utf8, dir_list[current_dir_number].display_name, COLOR_ACTIVE_ITEM,
             COLOR_BG, DIR_LIST_POSITION, ((i + CURRENT_DIR_ROWS + 1) * font_height));
          }
          else
          {
            PRINT_STRING_BG_SJIS(utf8, dir_list[current_dir_number].display_name, COLOR_INACTIVE_ITEM,
             COLOR_BG, DIR_LIST_POSITION, ((i + CURRENT_DIR_ROWS + 1) * font_height));
          }
        }
      }
      scrollbar(2, 22, 7, 257, num_files, file_list_rows, current_file_scroll_value);

      flip_screen();
      clear_screen(COLOR_BG);
    }
  }
    for(i = 0; i < num_files; i++)
    {
      free(file_list[i].display_name);
      free(file_list[i].load_name);
    }
    free(file_list);

    for(i = 0; i < num_dirs; i++)
    {
      free(dir_list[i].display_name);
      free(dir_list[i].load_name);
    }
    free(dir_list);
  }

  chdir(main_path);

  clear_screen(COLOR_BG);
  flip_screen();
  return return_value;
}

const u32 gamepad_config_map_init[MAX_GAMEPAD_CONFIG_MAP] =
{
    BUTTON_ID_MENU,
    BUTTON_ID_A,
    BUTTON_ID_B,
    BUTTON_ID_FPS,
    BUTTON_ID_L,        /* [L] */
    BUTTON_ID_R,        /* [R] */
    BUTTON_ID_DOWN,
    BUTTON_ID_LEFT,
    BUTTON_ID_UP,
    BUTTON_ID_RIGHT,
    BUTTON_ID_SELECT,   /* [SELECT] */
    BUTTON_ID_START,    /* [START] */
    BUTTON_ID_UP,
    BUTTON_ID_DOWN,
    BUTTON_ID_LEFT,
    BUTTON_ID_RIGHT
};

/*--------------------------------------------------------
  Initialize game config
--------------------------------------------------------*/
void init_game_config()
{
  u32 i;
  g_game_config.frameskip_type = auto_frameskip;
  g_game_config.frameskip_value = 9;
  g_game_config.random_skip = NO;
  g_game_config.clock_speed_number = 9;
  g_game_config.audio_buffer_size_number = 2;
  g_game_config.update_backup_flag = NO;
  for(i = 0; i < MAX_CHEATS; i++)
  {
    g_game_config.cheats_flag[i].cheat_active = NO;
    g_game_config.cheats_flag[i].cheat_name[0] = '\0';
  }
  memcpy(g_game_config.gamepad_config_map, gamepad_config_map_init, sizeof(gamepad_config_map_init));
  g_game_config.use_default_gamepad_map = YES;
  g_game_config.allocate_sensor = NO;
}

/*--------------------------------------------------------
  Initialize gpSP config
--------------------------------------------------------*/
void init_gpsp_config()
{
  g_gpsp_config.screen_mode = fullscreen;
  g_gpsp_config.screen_scale = 100;
  g_gpsp_config.screen_filter = filter_bilinear;
  g_gpsp_config.screen_ratio = R4_3;
  g_gpsp_config.screen_interlace = PROGRESSIVE;
  g_gpsp_config.enable_audio = YES;
  g_gpsp_config.enable_analog = NO;
  g_gpsp_config.analog_sensitivity_level = 4;
  g_gpsp_config.enable_home = NO;
  memcpy(g_gpsp_config.gamepad_config_map, gamepad_config_map_init, sizeof(gamepad_config_map_init));
  memcpy(gamepad_config_map, g_gpsp_config.gamepad_config_map, sizeof(g_gpsp_config.gamepad_config_map));
  g_gpsp_config.language = 0;
  g_gpsp_config.emulate_core = ASM_CORE;
  g_gpsp_config.debug_flag = NO;
  g_gpsp_config.fake_fat = NO;
  g_gpsp_config.boot_mode = GAME_CART;
#if 0
  g_gpsp_config.solar_level = 0;
#endif
}

static void normalize_gpsp_config(void)
{
  if(g_gpsp_config.language == 11)
    g_gpsp_config.language = 1;
  else if(g_gpsp_config.language > 1)
    g_gpsp_config.language = 0;

  g_gpsp_config.fake_fat = NO;
}

/*--------------------------------------------------------
  Load game config file
  3/4 fix
--------------------------------------------------------*/
void load_game_config_file(void)
{
  char game_config_filename[MAX_FILE];
  char game_config_path[MAX_PATH];
  FILE_ID game_config_file;
  u32 header, ver;

  init_game_config();

  change_ext(gamepak_base_filename, game_config_filename, ".cfg");

  if (g_default_cfg_dir != NULL)
    sprintf(game_config_path, "%s/%s", g_default_cfg_dir, game_config_filename);
  else
    strcpy(game_config_path, game_config_filename);

  FILE_OPEN(game_config_file, game_config_path, READ);

  if(FILE_CHECK_VALID(game_config_file))
  {
    FILE_READ_VARIABLE(game_config_file, header);
    if(header == GAME_CONFIG_HEADER_U32)
    {
      FILE_READ_VARIABLE(game_config_file, ver);
      switch(ver)
      {
        case 0x10000: /* 1.0 */
          FILE_READ_VARIABLE(game_config_file, g_game_config);
          if(g_game_config.use_default_gamepad_map == YES)
            memcpy(gamepad_config_map, g_gpsp_config.gamepad_config_map, sizeof(g_gpsp_config.gamepad_config_map));
          else
            memcpy(gamepad_config_map, g_game_config.gamepad_config_map, sizeof(g_game_config.gamepad_config_map));
          break;
      }
    }
  }
  FILE_CLOSE(game_config_file);
}

/*--------------------------------------------------------
  Load gpSP config file
--------------------------------------------------------*/
s32 load_config_file()
{
  char gpsp_config_path[MAX_PATH];
  FILE_ID gpsp_config_file;
  u32 header, ver;

  init_gpsp_config();
  sprintf(gpsp_config_path, "%s/%s", main_path, GPSP_CONFIG_FILENAME);

  FILE_OPEN(gpsp_config_file, gpsp_config_path, READ);

  if(FILE_CHECK_VALID(gpsp_config_file))
  {
    FILE_READ_VARIABLE(gpsp_config_file, header);
    if(header != GPSP_CONFIG_HEADER_U32)
    {
      FILE_CLOSE(gpsp_config_file);
      return -1;
    }
    FILE_READ_VARIABLE(gpsp_config_file, ver);
    switch(ver)
    {
      case 0x10000: /* 1.0 */
        FILE_READ_VARIABLE(gpsp_config_file, g_gpsp_config);
        normalize_gpsp_config();
        break;
    }
    FILE_CLOSE(gpsp_config_file);
    memcpy(gamepad_config_map, g_gpsp_config.gamepad_config_map, sizeof(g_gpsp_config.gamepad_config_map));
    return 0;
  }
  FILE_CLOSE(gpsp_config_file);
  return -1;
}

/*--------------------------------------------------------
  Show menu
--------------------------------------------------------*/
u32 menu(u16 *original_screen)
{
  static u16 fallback_screen[240 * 160];
  static char cheat_format_str[MAX_CHEATS][41*4];
  gui_action_type gui_action;
  u32 i;
  u32 repeat = 1;
  u32 return_value = 0;
  u32 first_load = 0;
  char current_savestate_filename[MAX_FILE];
  char line_buffer[256];

  MENU_TYPE *current_menu;
  MENU_OPTION_TYPE *current_option;
  MENU_OPTION_TYPE *display_option;
  u32 current_option_num;
  u32 display_row;
  u32 font_height;

  runtime_log_printf("menu enter original_screen=%p game=%s large_fd=%d",
   original_screen, gamepak_filename, gamepak_file_large);
  if(!original_screen)
  {
    memset(fallback_screen, 0, sizeof(fallback_screen));
    original_screen = fallback_screen;
    runtime_log_printf("menu using fallback screen");
  }

  auto void choose_menu(MENU_TYPE *new_menu);
  auto void menu_exit();
  auto void menu_quit();
  auto void menu_load();
  auto void menu_restart();
  auto void menu_save_ss();
  auto void menu_change_state();
  auto void menu_save_state();
  auto void menu_load_state();
  auto void menu_load_state_file();
  auto void menu_load_cheat_file();
  auto void menu_fix_gamepad_help();
  auto void menu_fix_analog_help();
  auto void submenu_graphics_sound();
  auto void submenu_cheats();
  auto void submenu_misc();
  auto void submenu_gamepad();
  auto void submenu_analog();
  auto void submenu_savestate();
  auto void submenu_main();
  auto void run_menu_init(MENU_TYPE *target_menu);
  auto void run_menu_action(MENU_OPTION_TYPE *target_option);
  auto void menu_notice(char *text);
  auto void reload_cheats_page();
  auto void home_mode();
  auto void language_mode();
  auto void runtime_log_mode();
  auto void raw_fat_diagnostic_mode();
  auto void set_gamepad();
#ifdef USE_ADHOC
  auto void adhoc_connect_menu();
  auto void adhoc_disconnect_menu();
#endif

  char *gamepad_help[] =
  {
    msg[MSG_PAD_MENU_CFG_HELP_0],
    msg[MSG_PAD_MENU_CFG_HELP_1],
    msg[MSG_PAD_MENU_CFG_HELP_2],
    msg[MSG_PAD_MENU_CFG_HELP_3],
    msg[MSG_PAD_MENU_CFG_HELP_4],
    msg[MSG_PAD_MENU_CFG_HELP_5],
    msg[MSG_PAD_MENU_CFG_HELP_6],
    msg[MSG_PAD_MENU_CFG_HELP_7],
    msg[MSG_PAD_MENU_CFG_HELP_8],
    msg[MSG_PAD_MENU_CFG_HELP_9],
    msg[MSG_PAD_MENU_CFG_HELP_10],
    msg[MSG_PAD_MENU_CFG_HELP_11],
    msg[MSG_PAD_MENU_CFG_HELP_12],
    msg[MSG_PAD_MENU_CFG_HELP_13],
    msg[MSG_PAD_MENU_CFG_HELP_14],
    msg[MSG_PAD_MENU_CFG_HELP_15],
    msg[MSG_PAD_MENU_CFG_HELP_16],
    msg[MSG_PAD_MENU_CFG_HELP_17],
    msg[MSG_PAD_MENU_CFG_HELP_18],
    msg[MSG_PAD_MENU_CFG_HELP_19],
    msg[MSG_PAD_MENU_CFG_HELP_20],
    msg[MSG_PAD_MENU_CFG_HELP_21]
  };

  //Local functions
  void menu_exit()
  {
    if(!first_load)
      repeat = 0;
  }

  void menu_quit()
  {
    quit(0);
  }

  void menu_load()
  {
    char *file_ext[] = { ".gba", ".bin", ".zip", NULL };
    char load_filename[MAX_FILE];

    save_config_file();
    save_game_config_file();

      update_backup_force();

    if(load_file(file_ext, load_filename, g_default_rom_dir) != -1)
    {
       runtime_log_printf("menu load selected=%s rom_path=%s", load_filename, rom_path);
       if(load_gamepak(load_filename) == -1)
       {
         runtime_log_printf("menu load_gamepak failed selected=%s rom_path=%s", load_filename, rom_path);
         quit(0);
       }
       reset_gba();
       runtime_log_printf("menu load_gamepak success selected=%s", load_filename);
       return_value = 1;
       repeat = 0;
       reg[CHANGED_PC_STATUS] = 1;
    }
    else
    {
      runtime_log_printf("menu load_file cancelled or failed");
      choose_menu(current_menu);
    }
  }

  void menu_restart()
  {
    if(!first_load)
    {
      reset_gba();
      reg[CHANGED_PC_STATUS] = 1;
      return_value = 1;
      repeat = 0;
    }
  }

  void menu_save_ss()
  {
    if(!first_load)
      save_ss_bmp(original_screen);
  }

  void menu_change_state()
  {
    get_savestate_filename(g_savestate_slot_num, current_savestate_filename);
  }

  void menu_save_state()
  {
    menu_change_state();
    if(!first_load)
    {
      get_savestate_filename_noshot(g_savestate_slot_num, current_savestate_filename);
      runtime_log_printf("menu save_state selected filename=%s slot=%u",
       current_savestate_filename, (unsigned int)g_savestate_slot_num);
      save_state(current_savestate_filename, original_screen, g_savestate_slot_num);
      runtime_log_printf("menu save_state returned");
      pause_sound(1);
      clear_screen(COLOR_BG);
      blit_to_screen(original_screen, 240, 160, 230, 40);
    }
  }

  void menu_load_state()
  {
    menu_change_state();
    if(!first_load)
    {
      if (load_state(current_savestate_filename, g_savestate_slot_num) == 1)
      {
        return_value = 1;
        repeat = 0;
      }
      else
      {
        clear_screen(COLOR_BG);
        blit_to_screen(original_screen, 240, 160, 230, 40);
      }
    }
  }

  void menu_load_state_file()
  {
    char *file_ext[] = { ".svs", NULL };
    char load_filename[512];
    if(load_file(file_ext, load_filename, g_default_save_dir) != -1)
    {
      if (load_state(load_filename, g_savestate_slot_num) == 1)
      {
        return_value = 1;
        repeat = 0;
      }
      else
      {
        clear_screen(COLOR_BG);
        choose_menu(current_menu);
      }
    }
    else
    {
      choose_menu(current_menu);
    }
  }

  void menu_load_cheat_file()
  {
    char *file_ext[] = { ".cht", NULL };
    char load_filename[MAX_FILE];
    u32 i;

    if(load_file(file_ext, load_filename, g_default_cheat_dir) != -1)
    {
      add_cheats(load_filename);
      for(i = 0; i < MAX_CHEATS; i++)
      {
        if(i >= g_cheats_num)
        {
          sprintf(cheat_format_str[i], msg[MSG_CHEAT_MENU_NON_LOAD], i);
        }
        else
        {
          sprintf(cheat_format_str[i], msg[MSG_CHEAT_MENU_0], i, g_game_config.cheats_flag[i].cheat_name);
        }
      }
      choose_menu(current_menu);

    }
    else
    {
      choose_menu(current_menu);
    }
  }

  void menu_fix_gamepad_help()
  {
    current_option->help_string =
     gamepad_help[gamepad_config_map[gamepad_config_line_to_button[current_option_num]]];
  }

  void menu_fix_analog_help()
  {
    current_option->help_string =
     gamepad_help[gamepad_config_map[analog_config_line_to_button[current_option_num]]];
  }

  void submenu_graphics_sound()
  {

  }

  void submenu_cheats()
  {

  }

  void submenu_misc()
  {

  }

  void submenu_gamepad()
  {

  }

#ifdef USE_ADHOC
  void submenu_adhoc()
  {

  }

  void adhoc_connect_menu()
  {
    set_cpu_clock(g_game_config.clock_speed_number);
    adhoc_init(gamepak_title);
    adhoc_select();
  }

  void adhoc_disconnect_menu()
  {
    adhoc_exit();
  }

#endif

  void submenu_analog()
  {

  }

  void submenu_savestate()
  {
    PRINT_STRING_BG(msg[MSG_STATE_MENU_TITLE], COLOR_HELP_TEXT, COLOR_BG, 10, 70);
    menu_change_state();
  }

  void submenu_main()
  {
    get_savestate_filename_noshot(g_savestate_slot_num, current_savestate_filename);
  }

  char *yes_no_options[] =
  {
    msg[MSG_NO],
    msg[MSG_YES]
  };

  char *enable_disable_options[] =
  {
    msg[MSG_DISABLED],
    msg[MSG_ENABLED]
  };

  char *scale_options[] =
  {
    msg[MSG_SCALE_UNSCALED],
    msg[MSG_SCALE_SCALED],
    msg[MSG_SCALE_FULL],
    msg[MSG_SCN_OPT1],
    msg[MSG_SCN_OPT2]
  };

  char *frameskip_options[] = { msg[MSG_FS_AUTO], msg[MSG_FS_MANUAL], msg[MSG_FS_OFF] };
  char *frameskip_variation_options[] = { msg[MSG_FS_UNIFORM], msg[MSG_FS_RANDOM] };

  char *audio_buffer_options[] =
  {
    msg[MSG_SB_2048], msg[MSG_SB_3072], msg[MSG_SB_4096], msg[MSG_SB_5120], msg[MSG_SB_6144],
    msg[MSG_SB_7168], msg[MSG_SB_8192], msg[MSG_SB_9216], msg[MSG_SB_10240], msg[MSG_SB_11264], msg[MSG_SB_12288]
  };

  char *update_backup_options[] = { msg[MSG_BK_EXITONLY], msg[MSG_BK_AUTO] };

  char *clock_speed_options[] =
  {
    msg[MSG_CLK_33], msg[MSG_CLK_66], msg[MSG_CLK_100], msg[MSG_CLK_133], msg[MSG_CLK_166],
    msg[MSG_CLK_200], msg[MSG_CLK_233], msg[MSG_CLK_266], msg[MSG_CLK_300], msg[MSG_CLK_333]
  };

  char *gamepad_config_buttons[] =
  {
    msg[MSG_PAD_MENU_CFG_0],
    msg[MSG_PAD_MENU_CFG_1],
    msg[MSG_PAD_MENU_CFG_2],
    msg[MSG_PAD_MENU_CFG_3],
    msg[MSG_PAD_MENU_CFG_4],
    msg[MSG_PAD_MENU_CFG_5],
    msg[MSG_PAD_MENU_CFG_6],
    msg[MSG_PAD_MENU_CFG_7],
    msg[MSG_PAD_MENU_CFG_8],
    msg[MSG_PAD_MENU_CFG_9],
    msg[MSG_PAD_MENU_CFG_10],
    msg[MSG_PAD_MENU_CFG_11],
    msg[MSG_PAD_MENU_CFG_12],
    msg[MSG_PAD_MENU_CFG_13],
    msg[MSG_PAD_MENU_CFG_14],
    msg[MSG_PAD_MENU_CFG_15],
    msg[MSG_PAD_MENU_CFG_16],
    msg[MSG_PAD_MENU_CFG_17],
    msg[MSG_PAD_MENU_CFG_18],
    msg[MSG_PAD_MENU_CFG_19],
    msg[MSG_PAD_MENU_CFG_20],
    msg[MSG_PAD_MENU_CFG_21]
  };

  char *ratio_options[] = { msg[MSG_R_4_3], msg[MSG_R_16_9] };

  char *interlace_options[] = { msg[MSG_I_NON], msg[MSG_I_ON] };

  char *language_options[] =
  {
    "English",
    "Simplified Chinese"
  };

  char *boot_mode_options[] =
  {
      msg[MSG_BOOT_MODE_GAME_PAK],
      msg[MSG_BOOT_MODE_BIOS]
  };

#ifdef USE_C_CORE
  char *emulate_core_options[] =
  {
    "ASM CORE",
    "C CORE"
  };
#endif

  /*--------------------------------------------------------
     Graphics and sound options
  --------------------------------------------------------*/
  MENU_OPTION_TYPE graphics_sound_options[] =
  {
    /* 00 */ STRING_SELECTION_OPTION(NULL, msg[MSG_SCALE], scale_options, &g_gpsp_config.screen_mode, 5, msg[MSG_G_S_MENU_HELP_0], 0),
    /* 01 */ STRING_SELECTION_OPTION(NULL, msg[MSG_FILTER], yes_no_options, &g_gpsp_config.screen_filter, 2, msg[MSG_G_S_MENU_HELP_1], 1),
    /* 02 */ STRING_SELECTION_OPTION(NULL, msg[MSG_RATIO], ratio_options, &g_gpsp_config.screen_ratio, 2, msg[MSG_G_S_MENU_HELP_9], 2),
    /* 03 */ STRING_SELECTION_OPTION(NULL, msg[MSG_INTERLACE], interlace_options, &g_gpsp_config.screen_interlace, 2, msg[MSG_G_S_MENU_HELP_11], 3),
    /* 04 */
    /* 05 */ STRING_SELECTION_OPTION(NULL, msg[MSG_SKIP_TYPE], frameskip_options, &g_game_config.frameskip_type, 3, msg[MSG_G_S_MENU_HELP_2], 5),
    /* 06 */ NUMERIC_SELECTION_OPTION(NULL, msg[MSG_SKIP_VALUE], &g_game_config.frameskip_value, 100, msg[MSG_G_S_MENU_HELP_3], 6),
    /* 07 */ STRING_SELECTION_OPTION(NULL, msg[MSG_SKIP_RANDOM], frameskip_variation_options, &g_game_config.random_skip, 2, msg[MSG_G_S_MENU_HELP_4], 7),
    /* 08 */
    /* 09 */ STRING_SELECTION_OPTION(NULL, msg[MSG_AUDIO_ENABLE], yes_no_options, &g_gpsp_config.enable_audio, 2, msg[MSG_G_S_MENU_HELP_5], 9),
    /* 10 */ STRING_SELECTION_OPTION(NULL, msg[MSG_AUDIO_BUFFER], audio_buffer_options, &g_game_config.audio_buffer_size_number, 11, msg[MSG_G_S_MENU_HELP_6], 10),
    /* 11 */
    /* 12 */ ACTION_OPTION(menu_save_ss, NULL, msg[MSG_SCREEN_SHOT], msg[MSG_G_S_MENU_HELP_7], 12),
    /* 13 */
    /* 14 */NUMERIC_SELECTION_OPTION(NULL, msg[MSG_DISPLAY_SCALE], &g_gpsp_config.screen_scale, 201, msg[MSG_G_S_MENU_HELP_10], 14),
    /* 15 */
    /* 16 */ SUBMENU_OPTION(NULL, msg[MSG_MENU_RETURN_MAIN], msg[MSG_G_S_MENU_HELP_8], 16)
  };

  MAKE_MENU(graphics_sound, submenu_graphics_sound, NULL);

  /*--------------------------------------------------------
     Cheat options
  --------------------------------------------------------*/
  MENU_OPTION_TYPE cheats_options[] =
  {
    /* 00 */ CHEAT_OPTION((10 * menu_cheat_page) + 0),
    /* 01 */ CHEAT_OPTION((10 * menu_cheat_page) + 1),
    /* 02 */ CHEAT_OPTION((10 * menu_cheat_page) + 2),
    /* 03 */ CHEAT_OPTION((10 * menu_cheat_page) + 3),
    /* 04 */ CHEAT_OPTION((10 * menu_cheat_page) + 4),
    /* 05 */ CHEAT_OPTION((10 * menu_cheat_page) + 5),
    /* 06 */ CHEAT_OPTION((10 * menu_cheat_page) + 6),
    /* 07 */ CHEAT_OPTION((10 * menu_cheat_page) + 7),
    /* 08 */ CHEAT_OPTION((10 * menu_cheat_page) + 8),
    /* 09 */ CHEAT_OPTION((10 * menu_cheat_page) + 9),
    /* 10 */
    /* 11 */ NUMERIC_SELECTION_OPTION(reload_cheats_page, msg[MSG_CHEAT_MENU_5], &menu_cheat_page, MAX_CHEATS_PAGE, msg[MSG_CHEAT_MENU_HELP_5], 11),
    /* 12 */
    /* 13 */ ACTION_OPTION(menu_load_cheat_file, NULL, msg[MSG_CHEAT_MENU_1], msg[MSG_CHEAT_MENU_HELP_1], 13),
    /* 14 */
    /* 15 */
    /* 16 */ SUBMENU_OPTION(NULL, msg[MSG_CHEAT_MENU_4], msg[MSG_CHEAT_MENU_HELP_4], 16)
  };

  MAKE_MENU(cheats, submenu_cheats, NULL);

  /*--------------------------------------------------------
     Misc options
  --------------------------------------------------------*/
  MENU_OPTION_TYPE misc_options[] =
  {
    STRING_SELECTION_OPTION(NULL, msg[MSG_CHEAT_MENU_2], clock_speed_options, &g_game_config.clock_speed_number, 10, msg[MSG_CHEAT_MENU_HELP_2], 0),
    STRING_SELECTION_OPTION(NULL, msg[MSG_CHEAT_MENU_3], update_backup_options, &g_game_config.update_backup_flag, 2, msg[MSG_CHEAT_MENU_HELP_3], 1),
    STRING_SELECTION_OPTION(home_mode, msg[MSG_CHEAT_MENU_6], yes_no_options, &g_gpsp_config.enable_home, 2, msg[MSG_CHEAT_MENU_HELP_6], 2),

    STRING_SELECTION_OPTION(language_mode, msg[MSG_MISC_MENU_2], language_options, &g_gpsp_config.language, 2, msg[MSG_MISC_MENU_HELP_2], 4),

    STRING_SELECTION_OPTION(NULL, msg[MSG_MISC_MENU_4], boot_mode_options, &g_gpsp_config.boot_mode, 2, msg[MSG_MISC_MENU_HELP_4], 7),

#ifdef USE_C_CORE
    STRING_SELECTION_OPTION(NULL, msg[MSG_MISC_MENU_0], emulate_core_options, &g_gpsp_config.emulate_core , 2, msg[MSG_MISC_MENU_HELP_0], 9),
#endif

    STRING_SELECTION_OPTION(runtime_log_mode, msg[MSG_MISC_MENU_1], yes_no_options, &g_gpsp_config.debug_flag, 2, msg[MSG_MISC_MENU_HELP_1], 10),
    ACTION_OPTION(raw_fat_diagnostic_mode, NULL, "Raw FAT Diagnostic", "Write raw FAT probe details to gpsp-kai-mod.log.", 11),

#if 0
    NUMERIC_SELECTION_OPTION(NULL, msg[MSG_MISC_MENU_5], &g_gpsp_config.solar_level, 25, msg[MSG_MISC_MENU_HELP_5], 11), /* TODO */
#endif
    SUBMENU_OPTION(NULL, msg[MSG_CHEAT_MENU_4], msg[MSG_CHEAT_MENU_HELP_4], 16)
  };

  MAKE_MENU(misc, submenu_misc, NULL);

  /*--------------------------------------------------------
     Save state options
  --------------------------------------------------------*/
  MENU_OPTION_TYPE savestate_options[] =
  {
    NUMERIC_SELECTION_HIDE_OPTION(menu_load_state, menu_change_state, msg[MSG_STATE_MENU_0], &g_savestate_slot_num, 11, msg[MSG_STATE_MENU_HELP_0], 6),
    NUMERIC_SELECTION_HIDE_OPTION(menu_save_state, menu_change_state, msg[MSG_STATE_MENU_1], &g_savestate_slot_num, 11, msg[MSG_STATE_MENU_HELP_1], 7),

    NUMERIC_SELECTION_HIDE_OPTION(menu_load_state_file, menu_change_state, msg[MSG_STATE_MENU_2], &g_savestate_slot_num, 11, msg[MSG_STATE_MENU_HELP_2], 9),

    NUMERIC_SELECTION_OPTION(menu_change_state, msg[MSG_STATE_MENU_3], &g_savestate_slot_num, 11, msg[MSG_STATE_MENU_HELP_3], 11),



    SUBMENU_OPTION(NULL, msg[MSG_STATE_MENU_4], msg[MSG_STATE_MENU_HELP_4], 15)
  };

  MAKE_MENU(savestate, submenu_savestate, NULL);

  /*--------------------------------------------------------
     Gamepad options
  --------------------------------------------------------*/
  MENU_OPTION_TYPE gamepad_config_options[] =
  {
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_0], 0),
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_1], 1),
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_2], 2),
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_3], 3),
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_4], 4),
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_5], 5),
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_6], 6),
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_7], 7),
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_8], 8),
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_9], 9),
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_10], 10),
    GAMEPAD_CONFIG_OPTION(msg[MSG_PAD_MENU_11], 11),

    STRING_SELECTION_OPTION(set_gamepad, msg[MSG_PAD_MENU_12], yes_no_options, &g_game_config.use_default_gamepad_map, 2, msg[MSG_PAD_MENU_HELP_12], 13),

    SUBMENU_OPTION(NULL, msg[MSG_PAD_MENU_13], msg[MSG_PAD_MENU_HELP_13], 15)
  };

  MAKE_MENU(gamepad_config, submenu_gamepad, NULL);

  /*--------------------------------------------------------
     Analog pad options
  --------------------------------------------------------*/
  MENU_OPTION_TYPE analog_config_options[] =
  {
    ANALOG_CONFIG_OPTION(msg[MSG_A_PAD_MENU_0], 0),
    ANALOG_CONFIG_OPTION(msg[MSG_A_PAD_MENU_1], 1),
    ANALOG_CONFIG_OPTION(msg[MSG_A_PAD_MENU_2], 2),
    ANALOG_CONFIG_OPTION(msg[MSG_A_PAD_MENU_3], 3),



    STRING_SELECTION_OPTION(NULL, msg[MSG_A_PAD_MENU_4], yes_no_options, &g_gpsp_config.enable_analog, 2, msg[MSG_A_PAD_MENU_HELP_0], 7),
    NUMERIC_SELECTION_OPTION(NULL, msg[MSG_A_PAD_MENU_5], &g_gpsp_config.analog_sensitivity_level, 10, msg[MSG_A_PAD_MENU_HELP_1], 8),
    STRING_SELECTION_OPTION(NULL, msg[MSG_A_PAD_MENU_6], yes_no_options, &g_game_config.allocate_sensor, 2, msg[MSG_A_PAD_MENU_HELP_2], 9), /* TODO */

    STRING_SELECTION_OPTION(set_gamepad, msg[MSG_PAD_MENU_12], yes_no_options, &g_game_config.use_default_gamepad_map, 2, msg[MSG_PAD_MENU_HELP_12], 11),



    SUBMENU_OPTION(NULL, msg[MSG_A_PAD_MENU_7], msg[MSG_A_PAD_MENU_HELP_3], 15)
  };

  MAKE_MENU(analog_config, submenu_analog, NULL);

#ifdef USE_ADHOC
  /*--------------------------------------------------------
     Ad hoc options
  --------------------------------------------------------*/
  MENU_OPTION_TYPE adhoc_options[] =
  {
    ACTION_OPTION(adhoc_connect_menu, NULL, "adhoc connect", "adhoc connect", 0),
    ACTION_OPTION(adhoc_disconnect_menu, NULL, "adhoc disconnect", "adhoc disconnect", 1),














    SUBMENU_OPTION(NULL, "exit", "exit", 15)
  };

  MAKE_MENU(adhoc, submenu_adhoc, NULL);
#endif

  /*--------------------------------------------------------
     Main options
  --------------------------------------------------------*/
  MENU_OPTION_TYPE main_options[] =
  {
    ACTION_OPTION(menu_load, NULL, msg[MSG_MAIN_MENU_7], msg[MSG_MAIN_MENU_HELP_7], 0),
    ACTION_OPTION(menu_exit, NULL, msg[MSG_MAIN_MENU_9], msg[MSG_MAIN_MENU_HELP_9], 1),
    ACTION_OPTION(menu_restart, NULL, msg[MSG_MAIN_MENU_8], msg[MSG_MAIN_MENU_HELP_8], 2),

    NUMERIC_SELECTION_ACTION_OPTION(menu_load_state, NULL, msg[MSG_MAIN_MENU_1], &g_savestate_slot_num, 11, msg[MSG_MAIN_MENU_HELP_1], 4),
    NUMERIC_SELECTION_ACTION_OPTION(menu_save_state, NULL, msg[MSG_MAIN_MENU_2], &g_savestate_slot_num, 11, msg[MSG_MAIN_MENU_HELP_2], 5),
    SUBMENU_OPTION(&savestate_menu, msg[MSG_MAIN_MENU_3], msg[MSG_MAIN_MENU_HELP_3], 6),

    SUBMENU_OPTION(&cheats_menu, msg[MSG_MAIN_MENU_6], msg[MSG_MAIN_MENU_HELP_6], 8),

    SUBMENU_OPTION(&gamepad_config_menu, msg[MSG_MAIN_MENU_4], msg[MSG_MAIN_MENU_HELP_4], 10),
    SUBMENU_OPTION(&analog_config_menu, msg[MSG_MAIN_MENU_5], msg[MSG_MAIN_MENU_HELP_5], 11),
#ifdef USE_ADHOC
    SUBMENU_OPTION(&adhoc_menu, "adhoc", "adhoc", 12),
#endif
    SUBMENU_OPTION(&graphics_sound_menu, msg[MSG_MAIN_MENU_0], msg[MSG_MAIN_MENU_HELP_0], 13),
    SUBMENU_OPTION(&misc_menu, msg[MSG_MAIN_MENU_11], msg[MSG_MAIN_MENU_HELP_11], 14),


    ACTION_OPTION(menu_quit, NULL, msg[MSG_MAIN_MENU_10], msg[MSG_MAIN_MENU_HELP_10], 16)
  };

  MAKE_MENU(main, submenu_main, NULL);

  runtime_log_printf("menu setup complete");

  void run_menu_init(MENU_TYPE *target_menu)
  {
    if(target_menu == &main_menu)
      submenu_main();
    else if(target_menu == &graphics_sound_menu)
      submenu_graphics_sound();
    else if(target_menu == &cheats_menu)
      submenu_cheats();
    else if(target_menu == &misc_menu)
      submenu_misc();
    else if(target_menu == &gamepad_config_menu)
      submenu_gamepad();
    else if(target_menu == &analog_config_menu)
      submenu_analog();
    else if(target_menu == &savestate_menu)
      submenu_savestate();
#ifdef USE_ADHOC
    else if(target_menu == &adhoc_menu)
      submenu_adhoc();
#endif
  }

  void run_menu_action(MENU_OPTION_TYPE *target_option)
  {
    if(current_menu == &main_menu)
    {
      if(target_option == &main_options[0])
        menu_load();
      else if(target_option == &main_options[1])
        menu_exit();
      else if(target_option == &main_options[2])
        menu_restart();
      else if(target_option == &main_options[3])
        menu_load_state();
      else if(target_option == &main_options[4])
        menu_save_state();
#ifdef USE_ADHOC
      else if(target_option == &main_options[12])
        menu_quit();
#else
      else if(target_option == &main_options[11])
        menu_quit();
#endif
    }
    else if(current_menu == &savestate_menu)
    {
      if(target_option == &savestate_options[0])
        menu_load_state();
      else if(target_option == &savestate_options[1])
        menu_save_state();
      else if(target_option == &savestate_options[2])
        menu_load_state_file();
    }
    else if(current_menu == &graphics_sound_menu)
    {
      if(target_option == &graphics_sound_options[9])
        menu_save_ss();
    }
    else if(current_menu == &cheats_menu)
    {
      if(target_option == &cheats_options[11])
        menu_load_cheat_file();
    }
    else if(current_menu == &misc_menu)
    {
#ifdef USE_C_CORE
      if(target_option == &misc_options[8])
        raw_fat_diagnostic_mode();
#else
      if(target_option == &misc_options[7])
        raw_fat_diagnostic_mode();
#endif
    }
#ifdef USE_ADHOC
    else if(current_menu == &adhoc_menu)
    {
      if(target_option == &adhoc_options[0])
        adhoc_connect_menu();
      else if(target_option == &adhoc_options[1])
        adhoc_disconnect_menu();
    }
#endif
  }

  void choose_menu(MENU_TYPE *new_menu)
  {
    if(new_menu == NULL)
      new_menu = &main_menu;

    runtime_log_printf("menu choose begin menu=%p", new_menu);
    clear_screen(COLOR_BG);
    runtime_log_printf("menu choose after clear");
    blit_to_screen(original_screen, 240, 160, 230, 40);
    runtime_log_printf("menu choose after blit");

    current_menu = new_menu;

    current_option = new_menu->options;
    current_option_num = 0;
    run_menu_init(current_menu);
    runtime_log_printf("menu choose after init");
  }

  void reload_cheats_page()
  {
    for(i = 0; i<10; i++)
    {
      cheats_options[i].display_string = cheat_format_str[(10 * menu_cheat_page) + i];
      cheats_options[i].current_option = &(g_game_config.cheats_flag[(10 * menu_cheat_page) + i].cheat_active);
    }
  }

  void menu_notice(char *text)
  {
    gui_action_type notice_action = CURSOR_NONE;

    clear_screen(COLOR_BG);
    PRINT_STRING_BG(text, COLOR_HELP_TEXT, COLOR_BG, 30, 120);
    flip_screen();

    button_up_wait();
    while(notice_action == CURSOR_NONE)
    {
      notice_action = get_gui_input();
      sceKernelDelayThread(15000);
    }
    button_up_wait();
    clear_screen(COLOR_BG);
  }

  void home_mode()
  {
    sceImposeSetHomePopup(g_gpsp_config.enable_home);
  }

  void language_mode()
  {
    save_config_file();
    runtime_log_printf("language changed language=%u restart required",
     g_gpsp_config.language);
    menu_notice(msg[MSG_MISC_MENU_HELP_2]);
  }

  void runtime_log_mode()
  {
    runtime_log_enable(main_path, g_gpsp_config.debug_flag);
    if(g_gpsp_config.debug_flag)
      runtime_log_printf("runtime log enabled from menu");
    save_config_file();
  }

  void raw_fat_diagnostic_mode()
  {
    runtime_log_enable(main_path, YES);
    runtime_log_printf("raw_fat diagnostic requested from menu");
    raw_fat_run_diagnostic();
  }

  void set_gamepad()
  {
    if(g_game_config.use_default_gamepad_map == 1)
    {
      memcpy(g_game_config.gamepad_config_map, gamepad_config_map, sizeof(g_game_config.gamepad_config_map));
      memcpy(gamepad_config_map, g_gpsp_config.gamepad_config_map, sizeof(g_gpsp_config.gamepad_config_map));
    }
    else
    {
      memcpy(g_gpsp_config.gamepad_config_map, gamepad_config_map, sizeof(g_gpsp_config.gamepad_config_map));
      memcpy(gamepad_config_map, g_game_config.gamepad_config_map, sizeof(g_game_config.gamepad_config_map));
    }
  }

  // End of local function definitions


  pause_sound(1);

  button_up_wait();
  runtime_log_printf("menu after button_up_wait");

  video_resolution(FRAME_MENU);
  runtime_log_printf("menu after video_resolution");

  clear_screen(COLOR_BG);
  runtime_log_printf("menu after clear_screen");

  set_cpu_clock(10);
  runtime_log_printf("menu after set_cpu_clock");

  if(gamepak_filename[0] == 0)
  {
    first_load = 1;
    memset(original_screen, 0x00, 240 * 160 * 2);
    PRINT_STRING_EXT_BG(msg[MSG_NON_LOAD_GAME], 0xFFFF, 0x0000, 0, 75, original_screen, 240);
  }

  choose_menu(&main_menu);
  runtime_log_printf("menu after choose main");
  current_menu = &main_menu;

  for(i = 0; i < MAX_CHEATS; i++)
  {
    if(i >= g_cheats_num)
    {
      sprintf(cheat_format_str[i], msg[MSG_CHEAT_MENU_NON_LOAD], i);
    }
    else
    {
      sprintf(cheat_format_str[i], msg[MSG_CHEAT_MENU_0], i, g_game_config.cheats_flag[i].cheat_name);
    }
  }

  reload_cheats_page();
  runtime_log_printf("menu after reload cheats");

  run_menu_init(current_menu);
  runtime_log_printf("menu before loop");

  while(repeat)
  {
    if(quit_flag)
    {
      runtime_log_printf("quit requested from exit callback in menu");
      menu_quit();
    }

    print_status(0);
    blit_to_screen(original_screen, 240, 160, 230, 40);

    display_option = current_menu->options;

    font_height = fbm_getheight();
    for(i = 0, display_row = 0; i < current_menu->num_options; i++, display_option++, display_row++)
    {
      if(display_option->option_type & NUMBER_SELECTION_TYPE)
      {
        sprintf(line_buffer, display_option->display_string,
         *(display_option->current_option));
      }
      else

      if(display_option->option_type & STRING_SELECTION_TYPE)
      {
        sprintf(line_buffer, display_option->display_string,
         ((u32 *)display_option->options)[*(display_option->current_option)]);
      }
      else
      {
        strcpy(line_buffer, display_option->display_string);
      }

      if(display_option == current_option)
      {
        PRINT_STRING_BG(line_buffer, COLOR_ACTIVE_ITEM, COLOR_BG, 10,
         (display_row * font_height) + 40);
      }
      else
      {
        PRINT_STRING_BG(line_buffer, COLOR_INACTIVE_ITEM, COLOR_BG, 10,
         (display_row * font_height) + 40);
      }
    }

    PRINT_STRING_BG(current_option->help_string, COLOR_HELP_TEXT, COLOR_BG, 30, 210);

    gui_action = get_gui_input();
    if(gui_action != CURSOR_NONE)
    {
      runtime_log_printf("menu input action=%d option=%u type=%08X text=%s",
       gui_action, (unsigned int)current_option_num,
       (unsigned int)current_option->option_type,
       current_option->display_string ? current_option->display_string : "(null)");
    }

    switch(gui_action)
    {
      case CURSOR_DOWN:
        current_option_num = (current_option_num + 1) %
          current_menu->num_options;

        current_option = current_menu->options + current_option_num;
//        clear_help();
        break;

      case CURSOR_UP:
        if(current_option_num)
          current_option_num--;
        else
          current_option_num = current_menu->num_options - 1;

        current_option = current_menu->options + current_option_num;
//        clear_help();
        break;

      case CURSOR_RIGHT:
        if(current_option->option_type & (NUMBER_SELECTION_TYPE |
         STRING_SELECTION_TYPE))
        {
          *(current_option->current_option) =
           (*current_option->current_option + 1) %
           current_option->num_options;

          if(current_option->passive_function)
            current_option->passive_function();
        }
        break;

      case CURSOR_LEFT:
        if(current_option->option_type & (NUMBER_SELECTION_TYPE |
         STRING_SELECTION_TYPE))
        {
          u32 current_option_val = *(current_option->current_option);

          if(current_option_val)
            current_option_val--;
          else
            current_option_val = current_option->num_options - 1;

          *(current_option->current_option) = current_option_val;

          if(current_option->passive_function)
            current_option->passive_function();
        }
        break;

      case CURSOR_EXIT:
        if(current_menu == &main_menu)
          menu_exit();

        choose_menu(&main_menu);
        break;

      case CURSOR_SELECT:
        if(current_option->option_type & ACTION_TYPE)
        {
          runtime_log_printf("menu action begin option=%u text=%s",
           (unsigned int)current_option_num,
           current_option->display_string ? current_option->display_string : "(null)");
          run_menu_action(current_option);
          runtime_log_printf("menu action end option=%u",
           (unsigned int)current_option_num);
        }

        else if(current_option->option_type & SUBMENU_TYPE)
          choose_menu(current_option->sub_menu);
        break;

      case KEY_SELECT:
        break;

      default:
        ;
        break;
    }  // end switch
    run_menu_init(current_menu);
    flip_screen();
    clear_screen(COLOR_BG);
  }  // end while

  button_up_wait();

  clear_screen(0);
  flip_screen();
  clear_screen(0);
  flip_screen();

  video_resolution(FRAME_GAME);

  set_cpu_clock(g_game_config.clock_speed_number);

  pause_sound(0);
  real_frame_count = 0;
  virtual_frame_count = 0;
  return return_value;
}

void button_up_wait()
{
  SceCtrlData ctrl_data;
  sceKernelDelayThread(10);

  while(sceCtrlPeekBufferPositive(&ctrl_data, 1), (((g_use_home == 1) ? (ctrl_data.Buttons | readHomeButton()) : (ctrl_data.Buttons)) & 0x1F3F9) != 0)
  {
    sceKernelDelayThread(10);
  }
}


u32 load_dircfg(char *file_name)
{
  int loop;
  int next_line;
  char current_line[256];
  char current_str[256];
  FILE *msg_file;
  char msg_path[MAX_PATH];

  sprintf(msg_path, "%s/%s", main_path, file_name);

  msg_file = fopen(msg_path, "r");

  next_line = 0;
  if(msg_file)
  {
    loop = 0;
    while(fgets(current_line, 256, msg_file))
    {
      if(parse_line(current_line, current_str) != -1)
      {
        switch(loop)
        {
          case 0:
            if(ensure_directory_exists(current_str))
              strcpy(g_default_rom_dir,current_str);
            else
            {
              g_default_rom_dir[0] = '\0';
              runtime_log_printf("directory missing rom=%s", current_str);
            }
            loop++;
            break;

          case 1:
            if(ensure_directory_exists(current_str))
              strcpy(g_default_save_dir,current_str);
            else
            {
              g_default_save_dir[0] = '\0';
              runtime_log_printf("directory missing save=%s", current_str);
            }
            loop++;
            break;

          case 2:
            if(ensure_directory_exists(current_str))
              strcpy(g_default_cfg_dir,current_str);
            else
            {
              g_default_cfg_dir[0] = '\0';
              runtime_log_printf("directory missing cfg=%s", current_str);
            }
            loop++;
            break;

          case 3:
            if(ensure_directory_exists(current_str))
              strcpy(g_default_ss_dir,current_str);
            else
            {
              g_default_ss_dir[0] = '\0';
              runtime_log_printf("directory missing screenshot=%s", current_str);
            }
            loop++;
            break;

          case 4:
            if(ensure_directory_exists(current_str))
              strcpy(g_default_cheat_dir,current_str);
            else
            {
              g_default_cheat_dir[0] = '\0';
              runtime_log_printf("directory missing cheat=%s", current_str);
            }
            loop++;
            break;
        }
      }
    }

    fclose(msg_file);
    if (loop == 5)
    {
      return 0;
    }
    else
    {
      return -1;
    }
  }
  fclose(msg_file);
  return -1;
}

u32 load_fontcfg(char *file_name)
{
  int loop;
  int next_line;
  char current_line[256];
  char current_str[256];
  FILE *msg_file;
  char msg_path[MAX_PATH];

  sprintf(msg_path, "%s/%s", main_path, file_name);

  m_font[0] = '\0';
  s_font[0] = '\0';

  msg_file = fopen(msg_path, "rb");

  next_line = 0;
  if(msg_file)
  {
    loop = 0;
    while(fgets(current_line, 256, msg_file))
    {
      if(parse_line(current_line, current_str) != -1)
      {
        switch(loop)
        {
          case 0:
            strcpy(m_font, current_str);
            loop++;
            break;
          case 1:
            strcpy(s_font, current_str);
            loop++;
            break;
        }
      }
    }

    fclose(msg_file);
    if (loop > 0)
      return 0;
    else
      return -1;
  }
  fclose(msg_file);
  return -1;
}

u32 load_msgcfg(char *file_name)
{
  int loop;
  int next_line;
  char current_line[256];
  char current_str[256];
  FILE *msg_file;
  char msg_path[MAX_PATH];
  u32 offset;

  sprintf(msg_path, "%s/%s", main_path, file_name);

  msg_file = fopen(msg_path, "rb");

  next_line = 0;
  offset = 0;
  if(msg_file)
  {
    loop = 0;
    while(fgets(current_line, 256, msg_file))
    {
      if(parse_line(current_line, current_str) != -1)
      {
        if (loop <= (MSG_END + 1 + next_line)) {
          if (next_line == 0)
          {
            msg[loop] = &msg_data[offset];
            next_line = 1;
            loop++;
          }
          strcpy(&msg_data[offset], current_str);
          offset = offset + strlen(current_str);
        }
      }
      else
      {
        next_line = 0;
        offset++;
      }
    }

    fclose(msg_file);
    if (loop == (MSG_END))
    {
      return 0;
    }
    else
    {
      return -1;
    }
  }
  fclose(msg_file);
  return -1;
}

/*--------------------------------------------------------
  Load font
--------------------------------------------------------*/
u32 load_font()
{
    return fbm_init(m_font,s_font);
}

void get_savestate_filename_noshot(u32 slot, char *name_buffer)
{
  char savestate_ext[16];

  sprintf(savestate_ext, "_%d.svs", (int)slot);
  change_ext(gamepak_base_filename, name_buffer, savestate_ext);
}

/*--------------------------------------------------------
  Write game config file
--------------------------------------------------------*/
s32 save_game_config_file()
{
  char game_config_filename[MAX_FILE];
  char game_config_path[MAX_PATH];
  FILE_ID game_config_file;

  if(gamepak_filename[0] == 0) return -1;

  change_ext(gamepak_base_filename, game_config_filename, ".cfg");

  if (g_default_cfg_dir != NULL)
    sprintf(game_config_path, "%s/%s", g_default_cfg_dir, game_config_filename);
  else
    strcpy(game_config_path, game_config_filename);

  if(g_game_config.use_default_gamepad_map == 0)
    memcpy(g_game_config.gamepad_config_map, gamepad_config_map, sizeof(g_game_config.gamepad_config_map));

  FILE_OPEN(game_config_file, game_config_path, WRITE);
  if(FILE_CHECK_VALID(game_config_file))
  {
    FILE_WRITE(game_config_file, (int *)GAME_CONFIG_HEADER, sizeof(u32));
    FILE_WRITE_VARIABLE(game_config_file, game_config_ver);
    FILE_WRITE_VARIABLE(game_config_file, g_game_config);
    FILE_CLOSE(game_config_file);
    return 0;
  }
  FILE_CLOSE(game_config_file);
  return -1;
}

/*--------------------------------------------------------
  Write gpSP config file
--------------------------------------------------------*/
s32 save_config_file()
{
  char gpsp_config_path[MAX_PATH];
  FILE_ID gpsp_config_file;

  sprintf(gpsp_config_path, "%s/%s", main_path, GPSP_CONFIG_FILENAME);

  save_game_config_file();

  if(g_game_config.use_default_gamepad_map == 1)
    memcpy(g_gpsp_config.gamepad_config_map, gamepad_config_map, sizeof(g_gpsp_config.gamepad_config_map));

  FILE_OPEN(gpsp_config_file, gpsp_config_path, WRITE);
  if(FILE_CHECK_VALID(gpsp_config_file))
  {
    FILE_WRITE(gpsp_config_file, (int *)GPSP_CONFIG_HEADER, sizeof(u32));
    FILE_WRITE_VARIABLE(gpsp_config_file, gpsp_config_ver);
    FILE_WRITE_VARIABLE(gpsp_config_file, g_gpsp_config);
    FILE_CLOSE(gpsp_config_file);
    return 0;
  }
  FILE_CLOSE(gpsp_config_file);
  return -1;
}

/******************************************************************************
 * Local functions
 ******************************************************************************/
static void get_savestate_snapshot(char *savestate_filename, u32 slot_num)
  {
    static u16 snapshot_buffer[240 * 160];
    char savestate_timestamp_string[80];
    char savestate_path[MAX_PATH];
    static char old_savestate_path[MAX_PATH];
    FILE_ID savestate_file;
    static u64 savestate_time_flat;
    u64 local_time;
    int wday;
    ScePspDateTime current_time;
    static u32 valid_flag;

    if (g_default_save_dir != NULL) {
      sprintf(savestate_path, "%s/%s", g_default_save_dir, savestate_filename);
    }
    else
      {
        strcpy(savestate_path, savestate_filename);
      }

    if (slot_num != MEM_STATE_NUM)
    {
      if(strcmp(savestate_path, old_savestate_path) != 0)
      {
        FILE_OPEN(savestate_file, savestate_path, READ);
        strcpy(old_savestate_path, savestate_path);
        if(FILE_CHECK_VALID(savestate_file))
        {
          char str[4];
          FILE_READ_ARRAY(savestate_file, str);
          if(memcmp(str, g_state_str, 4) == 0)
            FILE_SEEK(savestate_file, 8, SEEK_SET);
          else
            FILE_SEEK(savestate_file, 0, SEEK_SET);
          FILE_READ_ARRAY(savestate_file, snapshot_buffer);
          FILE_READ_VARIABLE(savestate_file, savestate_time_flat);
          FILE_CLOSE(savestate_file);
          valid_flag = 1;
        }
        else
          valid_flag = 0;
      }
    }
    else
    {
      if (mem_save_flag == 1)
      {
        g_state_buffer_ptr = savestate_write_buffer;
        if(memcmp(g_state_buffer_ptr, g_state_str, 4) == 0)
        {
          g_state_buffer_ptr += 8;
          FILE_READ_MEM_ARRAY(g_state_buffer_ptr, snapshot_buffer);
          FILE_READ_MEM_VARIABLE(g_state_buffer_ptr, savestate_time_flat);
          valid_flag = 1;
        }
      }
      else
        valid_flag = 0;
    }

    if (valid_flag == 1)
      {
        sceRtcConvertUtcToLocalTime(&savestate_time_flat, &local_time);

        sceRtcSetTick(&current_time, &local_time);
        wday = sceRtcGetDayOfWeek(current_time.year, current_time.month, current_time.day);
        get_timestamp_string(savestate_timestamp_string, MSG_STATE_MENU_DATE_FMT_0, current_time.year, current_time.month, current_time.day,
            wday, current_time.hour, current_time.minute, current_time.second, 0);

        savestate_timestamp_string[40] = 0;

        PRINT_STRING_BG(savestate_timestamp_string, COLOR_HELP_TEXT, COLOR_BG, 10, 40);
      }
    else
      {
        memset(snapshot_buffer, 0, 240 * 160 * 2);
        PRINT_STRING_EXT_BG(msg[MSG_STATE_MENU_STATE_NONE], 0xFFFF, 0x0000, 0, 65, snapshot_buffer, 240);
        get_timestamp_string(savestate_timestamp_string, MSG_STATE_MENU_DATE_NONE_0, 0, 0, 0, 0, 0, 0, 0, 0);
        PRINT_STRING_BG(savestate_timestamp_string, COLOR_HELP_TEXT, COLOR_BG, 10, 40);
      }
    blit_to_screen(snapshot_buffer, 240, 160, 230, 40);
  }

static void get_savestate_filename(u32 slot, char *name_buffer)
{
  char savestate_ext[16];

  sprintf(savestate_ext, "_%d.svs", (int)slot);
  change_ext(gamepak_base_filename, name_buffer, savestate_ext);

  get_savestate_snapshot(name_buffer, g_savestate_slot_num);
}

static u32 parse_line(char *current_line, char *current_str)
{
  char *line_ptr;
  char *line_ptr_new;

  line_ptr = current_line;
  /* NULL or comment or other */
  if((current_line[0] == 0) || (current_line[0] == '#') || (current_line[0] != '!'))
    return -1;

  line_ptr++;

  line_ptr_new = strchr(line_ptr, '\r');
  while (line_ptr_new != NULL)
  {
    *line_ptr_new = '\n';
    line_ptr_new = strchr(line_ptr, '\r');
  }

  line_ptr_new = strchr(line_ptr, '\n');
  if (line_ptr_new == NULL)
    return -1;

  *line_ptr_new = 0;

  // "\n" to '\n'
  line_ptr_new = strstr(line_ptr, "\\n");
  while (line_ptr_new != NULL)
  {
    *line_ptr_new = '\n';
    memmove((line_ptr_new + 1), (line_ptr_new + 2), (strlen(line_ptr_new + 2) + 1));
    line_ptr_new = strstr(line_ptr_new, "\\n");
  }

  strcpy(current_str, line_ptr);
  return 0;
}

static void print_status(u32 mode)
{
  char print_buffer_1[256];
  char print_buffer_2[256];
  char utf8[2048];
  ScePspDateTime current_time;

  sceRtcGetCurrentClockLocalTime(&current_time);
  int wday = sceRtcGetDayOfWeek(current_time.year, current_time.month , current_time.day);

  get_timestamp_string(print_buffer_1, MSG_MENU_DATE_FMT_0, current_time.year, current_time.month , current_time.day, wday,
    current_time.hour, current_time.minute, current_time.second, 0);
  sprintf(print_buffer_2,"%s%s", msg[MSG_MENU_DATE], print_buffer_1);
  PRINT_STRING_BG(print_buffer_2, COLOR_HELP_TEXT, COLOR_BG, 10, 0);

  sprintf(print_buffer_1, msg[MSG_MENU_BATTERY], scePowerGetBatteryLifePercent(), scePowerGetBatteryLifeTime());
  PRINT_STRING_BG(print_buffer_1, COLOR_HELP_TEXT, COLOR_BG, 229, 0);

  sprintf(print_buffer_1, "MAX ROM BUF: %02d MB Ver: v%s",
      (int)(gamepak_ram_buffer_size/1024/1024), PROJECT_VERSION);
  PRINT_STRING_BG(print_buffer_1, COLOR_HELP_TEXT, COLOR_BG, 229, 10);

  if (mode == 0)
  {
    strncpy(print_buffer_1, gamepak_filename, 80);
    PRINT_STRING_BG_SJIS(utf8, print_buffer_1, COLOR_ROM_INFO, COLOR_BG, 10, 20);
    sprintf(print_buffer_1, "%s  %s  %s  %0X", gamepak_title, gamepak_code, gamepak_maker, (unsigned int)gamepak_crc32);
    PRINT_STRING_BG(print_buffer_1, COLOR_ROM_INFO, COLOR_BG, 10, 10);
  }
}

static void get_timestamp_string(char *buffer, u16 msg_id, u16 year, u16 mon, u16 day, u16 wday, u16 hour, u16 min, u16 sec, u32 msec)
{
  char *weekday_strings[] =
  {
    msg[MSG_WDAY_0], msg[MSG_WDAY_1], msg[MSG_WDAY_2], msg[MSG_WDAY_3],
    msg[MSG_WDAY_4], msg[MSG_WDAY_5], msg[MSG_WDAY_6], ""
  };

  switch(date_format)
  {
    case PSP_SYSTEMPARAM_DATE_FORMAT_YYYYMMDD:
      sprintf(buffer, msg[msg_id    ], year, mon, day, weekday_strings[wday], hour, min, sec, msec / 1000);
      break;
    case PSP_SYSTEMPARAM_DATE_FORMAT_MMDDYYYY:
      sprintf(buffer, msg[msg_id + 1], mon, day, year, weekday_strings[wday], hour, min, sec, msec / 1000);
      break;
    case PSP_SYSTEMPARAM_DATE_FORMAT_DDMMYYYY:
      sprintf(buffer, msg[msg_id + 2], day, mon, year, weekday_strings[wday], hour, min, sec, msec / 1000);
      break;
  }
}

static void save_ss_bmp(u16 *image)
{
  static unsigned char header[] = {
      'B', 'M', 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x00, 0x28, 0x00,
      0x00, 0x00, 240, 0x00, 0x00, 0x00, 160, 0x00, 0x00, 0x00, 0x01, 0x00, 0x18, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00
	  };

  char ss_filename[MAX_FILE];
  char timestamp[MAX_FILE];
  char save_ss_path[MAX_PATH];
  ScePspDateTime current_time;
  u8 *rgb_data = (u8 *)UNIVERSAL_VRAM_ADDR;
  u8 x,y;
  u16 col;
  u8 r,g,b;

  sceRtcGetCurrentClockLocalTime(&current_time);

  change_ext(gamepak_base_filename, ss_filename, "_");

  get_timestamp_string(timestamp, MSG_SS_FMT_0, current_time.year, current_time.month, current_time.day, 7,
    current_time.hour, current_time.minute, current_time.second, current_time.microsecond);

  if (g_default_ss_dir != NULL) {
    sprintf(save_ss_path, "%s/%s%s.bmp", g_default_ss_dir, ss_filename, timestamp);
  }
  else
  {
    sprintf(save_ss_path, "%s_%s.bmp", ss_filename, timestamp);
  }

  for(y = 0; y < 160; y++)
  {
    for(x = 0; x < 240; x++)
    {
      col = image[x + y * 240];
      r = (col >> 10) & 0x1F;
      g = (col >> 5) & 0x1F;
      b = (col) & 0x1F;

      rgb_data[(159-y)*240*3+x*3+2] = b * 255 / 31;
      rgb_data[(159-y)*240*3+x*3+1] = g * 255 / 31;
      rgb_data[(159-y)*240*3+x*3+0] = r * 255 / 31;
    }
  }

    FILE *ss = fopen( save_ss_path, "wb" );
    if( ss == NULL ) return;

    fwrite( header, sizeof(header), 1, ss );
    fwrite( rgb_data, 240*160*3, 1, ss);
    fclose( ss );
}

void _flush_cache()
{
//    sceKernelDcacheWritebackAll();
    invalidate_all_cache();
}
