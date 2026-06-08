/* Raw FAT reader backed by the rawfatms kernel PRX sector API. */

#include "common.h"
#include "raw_fat.h"
#include "rawfatms.h"

#define RAW_FAT_SECTOR_SIZE 512
#define RAW_FAT_TYPE_16 16
#define RAW_FAT_TYPE_32 32
#define RAW_FAT_ATTR_DIRECTORY 0x10
#define RAW_FAT_ATTR_LONG_NAME 0x0F
#define RAW_FAT_END_OF_CHAIN_16 0xFFF8
#define RAW_FAT_END_OF_CHAIN_32 0x0FFFFFF8
#define RAW_FAT_BAD_CLUSTER_16 0xFFF7
#define RAW_FAT_BAD_CLUSTER_32 0x0FFFFFF7
#define RAW_FAT_MAX_CLUSTER_STEPS 64
#define RAW_FAT_MAX_BROWSER_ENTRIES 512

typedef struct
{
  u32 mounted;
  u32 partition_lba;
  u32 fat_type;
  u32 bytes_per_sector;
  u32 sectors_per_cluster;
  u32 reserved_sectors;
  u32 fat_count;
  u32 root_entry_count;
  u32 sectors_per_fat;
  u32 total_sectors;
  u32 cluster_count;
  u32 root_cluster;
  u32 fat_start_lba;
  u32 root_dir_lba;
  u32 root_dir_sectors;
  u32 data_start_lba;
} raw_fat_volume;

typedef struct
{
  u32 active;
  char path[MAX_PATH];
  char name[MAX_FILE];
  u32 start_cluster;
  u32 size;
} raw_fat_selected_file;

static raw_fat_volume raw_volume;
static raw_fat_selected_file selected_file;
static u32 sector_log_budget;

static u16 read_le16(u8 *data)
{
  return data[0] | (data[1] << 8);
}

static u32 read_le32(u8 *data)
{
  return data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);
}

static s32 raw_read_sector(u32 sector, void *buffer)
{
  s32 result;

  if(sector_log_budget)
  {
    runtime_log_printf("raw_fat read_sector before lba=%u", sector);
    sector_log_budget--;
  }

  result = rawFatMsReadSector(sector, buffer);

  if(sector_log_budget)
    runtime_log_printf("raw_fat read_sector after lba=%u result=%d",
     sector, result);

  return result;
}

static u32 sector_is_fat_bpb(u8 *sector)
{
  u16 bytes_per_sector = read_le16(sector + 11);
  u8 sectors_per_cluster = sector[13];

  return (sector[510] == 0x55) && (sector[511] == 0xAA) &&
   (bytes_per_sector == RAW_FAT_SECTOR_SIZE) && (sectors_per_cluster != 0);
}

static u32 mount_from_bpb(u8 *sector, u32 partition_lba)
{
  u32 total_sectors;
  u32 data_sectors;
  u32 cluster_count;
  u32 sectors_per_fat_16;
  u32 metadata_sectors;

  memset(&raw_volume, 0, sizeof(raw_volume));

  raw_volume.partition_lba = partition_lba;
  raw_volume.bytes_per_sector = read_le16(sector + 11);
  raw_volume.sectors_per_cluster = sector[13];
  raw_volume.reserved_sectors = read_le16(sector + 14);
  raw_volume.fat_count = sector[16];
  raw_volume.root_entry_count = read_le16(sector + 17);

  total_sectors = read_le16(sector + 19);
  if(total_sectors == 0)
    total_sectors = read_le32(sector + 32);

  sectors_per_fat_16 = read_le16(sector + 22);
  raw_volume.sectors_per_fat = sectors_per_fat_16;
  if(raw_volume.sectors_per_fat == 0)
    raw_volume.sectors_per_fat = read_le32(sector + 36);

  if(raw_volume.bytes_per_sector != RAW_FAT_SECTOR_SIZE ||
   raw_volume.sectors_per_cluster == 0 || raw_volume.fat_count == 0 ||
   raw_volume.sectors_per_fat == 0 || total_sectors == 0)
    return 0;

  raw_volume.root_dir_sectors =
   ((raw_volume.root_entry_count * 32) +
   (raw_volume.bytes_per_sector - 1)) / raw_volume.bytes_per_sector;

  metadata_sectors = raw_volume.reserved_sectors +
   (raw_volume.fat_count * raw_volume.sectors_per_fat) +
   raw_volume.root_dir_sectors;
  if(total_sectors <= metadata_sectors)
    return 0;

  raw_volume.fat_start_lba = raw_volume.partition_lba +
   raw_volume.reserved_sectors;
  raw_volume.root_dir_lba = raw_volume.fat_start_lba +
   (raw_volume.fat_count * raw_volume.sectors_per_fat);
  raw_volume.data_start_lba = raw_volume.root_dir_lba +
   raw_volume.root_dir_sectors;

  data_sectors = total_sectors - metadata_sectors;
  cluster_count = data_sectors / raw_volume.sectors_per_cluster;
  if(cluster_count == 0)
    return 0;

  raw_volume.total_sectors = total_sectors;
  raw_volume.cluster_count = cluster_count;

  if(cluster_count < 65525)
  {
    raw_volume.fat_type = RAW_FAT_TYPE_16;
    raw_volume.root_cluster = 0;
  }
  else
  {
    raw_volume.fat_type = RAW_FAT_TYPE_32;
    raw_volume.root_cluster = read_le32(sector + 44);
    if(raw_volume.root_cluster < 2 ||
     raw_volume.root_cluster >= (raw_volume.cluster_count + 2))
      return 0;
  }

  raw_volume.mounted = 1;
  runtime_log_printf("raw_fat mount ok partition=%u fat=%u spc=%u clusters=%u root=%u",
   raw_volume.partition_lba, raw_volume.fat_type,
   raw_volume.sectors_per_cluster, raw_volume.cluster_count,
   raw_volume.root_cluster);
  return 1;
}

static u32 raw_fat_mount(void)
{
  u8 sector[RAW_FAT_SECTOR_SIZE];
  u32 partition_lba;

  if(raw_volume.mounted)
    return 1;

  runtime_log_printf("raw_fat mount before init");
  if(rawFatMsInit() < 0)
  {
    runtime_log_printf("raw_fat mount failed init");
    return 0;
  }

  if(raw_read_sector(0, sector) < 0)
  {
    runtime_log_printf("raw_fat mount failed read sector0");
    return 0;
  }

  if(sector_is_fat_bpb(sector))
    return mount_from_bpb(sector, 0);

  partition_lba = read_le32(sector + 446 + 8);
  runtime_log_printf("raw_fat mount mbr partition_lba=%u type=%02X",
   partition_lba, sector[446 + 4]);
  if(partition_lba == 0)
    return 0;

  if(raw_read_sector(partition_lba, sector) < 0)
  {
    runtime_log_printf("raw_fat mount failed read bpb lba=%u",
     partition_lba);
    return 0;
  }

  if(!sector_is_fat_bpb(sector))
  {
    runtime_log_printf("raw_fat mount failed invalid bpb lba=%u",
     partition_lba);
    return 0;
  }

  return mount_from_bpb(sector, partition_lba);
}

static u32 cluster_is_valid(u32 cluster)
{
  return cluster >= 2 && cluster < (raw_volume.cluster_count + 2);
}

static u32 cluster_to_sector(u32 cluster)
{
  return raw_volume.data_start_lba +
   ((cluster - 2) * raw_volume.sectors_per_cluster);
}

static u32 cluster_is_eoc(u32 cluster)
{
  if(raw_volume.fat_type == RAW_FAT_TYPE_16)
    return cluster >= RAW_FAT_END_OF_CHAIN_16;

  return cluster >= RAW_FAT_END_OF_CHAIN_32;
}

static u32 fat_next_cluster(u32 cluster)
{
  u8 sector[RAW_FAT_SECTOR_SIZE];
  u32 fat_offset;
  u32 fat_sector;
  u32 entry_offset;
  u32 next_cluster;

  if(!cluster_is_valid(cluster))
    return 0;

  if(raw_volume.fat_type == RAW_FAT_TYPE_16)
    fat_offset = cluster * 2;
  else
    fat_offset = cluster * 4;

  fat_sector = raw_volume.fat_start_lba +
   (fat_offset / raw_volume.bytes_per_sector);
  entry_offset = fat_offset % raw_volume.bytes_per_sector;

  if(raw_read_sector(fat_sector, sector) < 0)
    return 0;

  if(raw_volume.fat_type == RAW_FAT_TYPE_16)
    next_cluster = read_le16(sector + entry_offset);
  else
    next_cluster = read_le32(sector + entry_offset) & 0x0FFFFFFF;

  if(raw_volume.fat_type == RAW_FAT_TYPE_16)
  {
    if(next_cluster == RAW_FAT_BAD_CLUSTER_16)
      return 0;
  }
  else if(next_cluster == RAW_FAT_BAD_CLUSTER_32)
    return 0;

  return next_cluster;
}

static u32 utf16le_char_to_utf8(u16 value, char *output)
{
  if(value < 0x80)
  {
    output[0] = value;
    return 1;
  }
  else if(value < 0x800)
  {
    output[0] = 0xC0 | ((value >> 6) & 0x1F);
    output[1] = 0x80 | (value & 0x3F);
    return 2;
  }

  output[0] = 0xE0 | ((value >> 12) & 0x0F);
  output[1] = 0x80 | ((value >> 6) & 0x3F);
  output[2] = 0x80 | (value & 0x3F);
  return 3;
}

static void lfn_entry_to_utf8(u8 *entry, char *chunk, u32 chunk_size)
{
  static const u8 offsets[13] =
   { 1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30 };
  u32 i;
  u32 out_offset = 0;
  u16 value;
  char utf8_char[4];
  u32 utf8_length;

  chunk[0] = 0;

  for(i = 0; i < 13; i++)
  {
    value = read_le16(entry + offsets[i]);
    if(value == 0x0000 || value == 0xFFFF)
      break;

    utf8_length = utf16le_char_to_utf8(value, utf8_char);
    if((out_offset + utf8_length) >= chunk_size)
      break;

    memcpy(chunk + out_offset, utf8_char, utf8_length);
    out_offset += utf8_length;
  }

  chunk[out_offset] = 0;
}

static void short_entry_to_name(u8 *entry, char *name, u32 name_size)
{
  u32 offset = 0;
  u32 i;

  for(i = 0; i < 8 && entry[i] != ' '; i++)
  {
    if((offset + 1) < name_size)
      name[offset++] = entry[i];
  }

  if(entry[8] != ' ')
  {
    if((offset + 1) < name_size)
      name[offset++] = '.';

    for(i = 8; i < 11 && entry[i] != ' '; i++)
    {
      if((offset + 1) < name_size)
        name[offset++] = entry[i];
    }
  }

  name[offset] = 0;
}

static u32 entry_start_cluster(u8 *entry)
{
  return (read_le16(entry + 20) << 16) | read_le16(entry + 26);
}

static u8 ascii_tolower(u8 value)
{
  if(value >= 'A' && value <= 'Z')
    return value + ('a' - 'A');

  return value;
}

static u32 names_match(const char *left, const char *right)
{
  while(*left && *right)
  {
    if(ascii_tolower((u8)*left) != ascii_tolower((u8)*right))
      return 0;
    left++;
    right++;
  }

  return *left == *right;
}

static void reset_lfn_chunks(char chunks[20][64], u32 *chunk_count)
{
  memset(chunks, 0, 20 * 64);
  *chunk_count = 0;
}

static void build_lfn_name(char *name, u32 name_size, char chunks[20][64],
 u32 chunk_count)
{
  u32 i;

  name[0] = 0;
  for(i = 0; i < chunk_count; i++)
  {
    if((strlen(name) + strlen(chunks[i]) + 1) >= name_size)
      break;
    strcat(name, chunks[i]);
  }
}

static u32 raw_filename_matches_wildcards(char *file_name, char **wildcards)
{
  u32 i;
  u32 file_name_length = strlen(file_name);
  s32 ext_pos;

  if(!wildcards)
    return 1;

  if(file_name_length < 4)
    return 0;

  if(file_name[file_name_length - 4] == '.')
    ext_pos = file_name_length - 4;
  else if(file_name[file_name_length - 3] == '.')
    ext_pos = file_name_length - 3;
  else
    return 0;

  for(i = 0; wildcards[i] != NULL; i++)
  {
    if(!strcasecmp(file_name + ext_pos, wildcards[i]))
      return 1;
  }

  return 0;
}

static u32 raw_entry_matches_wildcards(raw_fat_dir_entry *entry,
 char **wildcards)
{
  return raw_filename_matches_wildcards(entry->display_name, wildcards) ||
   raw_filename_matches_wildcards(entry->short_name, wildcards);
}

static u32 append_dir_entry(raw_fat_dir_entry *entries, u32 max_entries,
 u32 *count, raw_fat_dir_entry *entry)
{
  if(entries)
  {
    if(*count >= max_entries)
      return 0;
    entries[*count] = *entry;
  }

  (*count)++;
  return 1;
}

static u32 scan_directory_sector(u8 *sector, const char *find_name,
 raw_fat_dir_entry *entries, u32 max_entries, u32 *count,
 raw_fat_dir_entry *found_entry, u32 *found, char chunks[20][64],
 u32 *chunk_count, u32 include_files, u32 include_dirs)
{
  u32 entry_index;
  u8 *entry;
  u8 attributes;
  u8 order;
  char long_name[MAX_FILE];
  raw_fat_dir_entry current_entry;

  for(entry_index = 0; entry_index < RAW_FAT_SECTOR_SIZE; entry_index += 32)
  {
    entry = sector + entry_index;
    if(entry[0] == 0x00)
      return 0;

    if(entry[0] == 0xE5)
    {
      reset_lfn_chunks(chunks, chunk_count);
      continue;
    }

    attributes = entry[11];
    if(attributes == RAW_FAT_ATTR_LONG_NAME)
    {
      order = entry[0] & 0x1F;
      if(order > 0 && order <= 20)
      {
        lfn_entry_to_utf8(entry, chunks[order - 1], 64);
        if(order > *chunk_count)
          *chunk_count = order;
      }
      continue;
    }

    if(attributes & 0x08)
    {
      reset_lfn_chunks(chunks, chunk_count);
      continue;
    }

    memset(&current_entry, 0, sizeof(current_entry));
    short_entry_to_name(entry, current_entry.short_name,
     sizeof(current_entry.short_name));
    build_lfn_name(long_name, sizeof(long_name), chunks, *chunk_count);
    if(long_name[0])
      snprintf(current_entry.display_name, sizeof(current_entry.display_name),
       "%s", long_name);
    else
      snprintf(current_entry.display_name, sizeof(current_entry.display_name),
       "%s", current_entry.short_name);

    current_entry.attributes = attributes;
    current_entry.start_cluster = entry_start_cluster(entry);
    current_entry.size = read_le32(entry + 28);

    if(find_name && (names_match(current_entry.display_name, find_name) ||
     names_match(current_entry.short_name, find_name)))
    {
      *found_entry = current_entry;
      *found = 1;
      return 0;
    }

    if((current_entry.attributes & RAW_FAT_ATTR_DIRECTORY) && include_dirs &&
     strcmp(current_entry.display_name, ".") &&
     strcmp(current_entry.display_name, ".."))
    {
      if(!append_dir_entry(entries, max_entries, count, &current_entry))
        return 0;
    }
    else if(include_files &&
     !(current_entry.attributes & RAW_FAT_ATTR_DIRECTORY))
    {
      if(!append_dir_entry(entries, max_entries, count, &current_entry))
        return 0;
    }

    reset_lfn_chunks(chunks, chunk_count);
  }

  return 1;
}

static u32 scan_directory(u32 start_cluster, u32 is_root,
 const char *find_name, raw_fat_dir_entry *entries, u32 max_entries,
 u32 *count, raw_fat_dir_entry *found_entry, u32 include_files,
 u32 include_dirs)
{
  u8 sector[RAW_FAT_SECTOR_SIZE];
  u32 sector_index;
  u32 cluster;
  u32 next_cluster;
  u32 found = 0;
  u32 cluster_steps = 0;
  char chunks[20][64];
  u32 chunk_count;

  reset_lfn_chunks(chunks, &chunk_count);

  if(count)
    *count = 0;

  runtime_log_printf("raw_fat scan begin root=%u cluster=%u find=%s files=%u dirs=%u",
   is_root, start_cluster, find_name ? find_name : "(list)", include_files,
   include_dirs);

  if(is_root && raw_volume.fat_type == RAW_FAT_TYPE_16)
  {
    for(sector_index = 0; sector_index < raw_volume.root_dir_sectors;
     sector_index++)
    {
      if(raw_read_sector(raw_volume.root_dir_lba + sector_index, sector) < 0)
        return 0;

      if(!scan_directory_sector(sector, find_name, entries, max_entries,
       count, found_entry, &found, chunks, &chunk_count, include_files,
       include_dirs))
        return find_name ? found : 1;
    }
    return found || (entries != NULL) || (count != NULL);
  }

  cluster = start_cluster;
  while(cluster_is_valid(cluster) && !cluster_is_eoc(cluster))
  {
    if(cluster_steps++ >= RAW_FAT_MAX_CLUSTER_STEPS)
    {
      runtime_log_printf("raw_fat scan abort cluster limit cluster=%u",
       cluster);
      return 0;
    }

    runtime_log_printf("raw_fat scan cluster step=%u cluster=%u sector=%u",
     cluster_steps, cluster, cluster_to_sector(cluster));

    for(sector_index = 0; sector_index < raw_volume.sectors_per_cluster;
     sector_index++)
    {
      if(raw_read_sector(cluster_to_sector(cluster) + sector_index,
       sector) < 0)
        return 0;

      if(!scan_directory_sector(sector, find_name, entries, max_entries,
       count, found_entry, &found, chunks, &chunk_count, include_files,
       include_dirs))
        return find_name ? found : 1;
    }

    next_cluster = fat_next_cluster(cluster);
    if(next_cluster == 0)
      return 0;
    if(!cluster_is_eoc(next_cluster) && !cluster_is_valid(next_cluster))
      return 0;
    cluster = next_cluster;
  }

  return found || (entries != NULL) || (count != NULL);
}

static void normalize_psp_path(const char *path, char *normalized,
 u32 normalized_size)
{
  if(!strncmp(path, "ms0:", 4))
    snprintf(normalized, normalized_size, "%s", path + 4);
  else
    snprintf(normalized, normalized_size, "%s", path);

  if(normalized[0] == '.')
    memmove(normalized, normalized + 1, strlen(normalized));

  if(normalized[0] != '/')
  {
    memmove(normalized + 1, normalized, strlen(normalized) + 1);
    normalized[0] = '/';
  }
}

static u32 find_directory_cluster(const char *path, u32 *cluster, u32 *is_root)
{
  char normalized[MAX_PATH];
  char component[MAX_FILE];
  char *current;
  char *slash;
  raw_fat_dir_entry found_entry;
  u32 component_length;

  normalize_psp_path(path, normalized, sizeof(normalized));
  *is_root = 1;
  *cluster = raw_volume.root_cluster;

  runtime_log_printf("raw_fat find path=%s normalized=%s", path, normalized);

  current = normalized;
  while(*current == '/')
    current++;

  while(*current)
  {
    slash = strchr(current, '/');
    if(slash)
      component_length = slash - current;
    else
      component_length = strlen(current);

    if(component_length >= sizeof(component))
      return 0;

    memcpy(component, current, component_length);
    component[component_length] = 0;

    if(component[0])
    {
      memset(&found_entry, 0, sizeof(found_entry));
      runtime_log_printf("raw_fat find component=%s root=%u cluster=%u",
       component, *is_root, *cluster);
      if(!scan_directory(*cluster, *is_root, component, NULL, 0, NULL,
       &found_entry, 0, 0))
      {
        runtime_log_printf("raw_fat find failed component=%s", component);
        return 0;
      }

      if(!(found_entry.attributes & RAW_FAT_ATTR_DIRECTORY))
      {
        runtime_log_printf("raw_fat find not dir component=%s attr=%02X",
         component, found_entry.attributes);
        return 0;
      }

      *cluster = found_entry.start_cluster;
      *is_root = 0;
      runtime_log_printf("raw_fat find ok component=%s cluster=%u",
       component, *cluster);
    }

    if(!slash)
      break;
    current = slash + 1;
  }

  return 1;
}

u32 raw_fat_list_directory(char *path, char **wildcards,
 raw_fat_dir_entry **entries, u32 *entry_count, u32 include_files,
 u32 include_dirs)
{
  raw_fat_dir_entry *raw_entries;
  raw_fat_dir_entry *filtered_entries;
  u32 raw_count = 0;
  u32 filtered_count = 0;
  u32 cluster;
  u32 is_root;
  u32 i;

  *entries = NULL;
  *entry_count = 0;
  sector_log_budget = 160;

  runtime_log_printf("raw_fat list before path=%s max=%u files=%u dirs=%u",
   path, RAW_FAT_MAX_BROWSER_ENTRIES, include_files, include_dirs);

  if(!raw_fat_mount())
  {
    runtime_log_printf("raw_fat list mount failed path=%s", path);
    return 0;
  }

  if(!find_directory_cluster(path, &cluster, &is_root))
  {
    runtime_log_printf("raw_fat list find failed path=%s", path);
    return 0;
  }

  raw_entries = (raw_fat_dir_entry *)malloc(sizeof(raw_fat_dir_entry) *
   RAW_FAT_MAX_BROWSER_ENTRIES);
  if(!raw_entries)
    return 0;

  if(!scan_directory(cluster, is_root, NULL, raw_entries,
   RAW_FAT_MAX_BROWSER_ENTRIES, &raw_count, NULL, include_files,
   include_dirs))
  {
    runtime_log_printf("raw_fat list scan failed path=%s", path);
    free(raw_entries);
    return 0;
  }

  if(raw_count == 0)
  {
    runtime_log_printf("raw_fat list after path=%s entries=0", path);
    free(raw_entries);
    return 1;
  }

  filtered_entries = (raw_fat_dir_entry *)malloc(sizeof(raw_fat_dir_entry) *
   raw_count);
  if(!filtered_entries)
  {
    free(raw_entries);
    return 0;
  }

  for(i = 0; i < raw_count; i++)
  {
    if(include_files && !include_dirs &&
     !raw_entry_matches_wildcards(&raw_entries[i], wildcards))
      continue;

    filtered_entries[filtered_count++] = raw_entries[i];
  }

  free(raw_entries);

  if(filtered_count == 0)
  {
    free(filtered_entries);
    runtime_log_printf("raw_fat list after path=%s entries=0", path);
    return 1;
  }

  *entries = filtered_entries;
  *entry_count = filtered_count;
  runtime_log_printf("raw_fat list after path=%s entries=%u", path,
   filtered_count);
  return 1;
}

void raw_fat_free_entries(raw_fat_dir_entry *entries)
{
  free(entries);
}

u32 raw_fat_select_file(char *path, raw_fat_dir_entry *entry)
{
  if(!entry)
    return 0;

  memset(&selected_file, 0, sizeof(selected_file));
  selected_file.active = 1;
  snprintf(selected_file.path, sizeof(selected_file.path), "%s", path);
  snprintf(selected_file.name, sizeof(selected_file.name), "%s",
   entry->display_name);
  selected_file.start_cluster = entry->start_cluster;
  selected_file.size = entry->size;

  runtime_log_printf("raw_fat selected path=%s name=%s short=%s cluster=%u size=%u",
   path, entry->display_name, entry->short_name, entry->start_cluster,
   entry->size);
  return 1;
}

void raw_fat_clear_selected_file(void)
{
  memset(&selected_file, 0, sizeof(selected_file));
}

u32 raw_fat_selected_file_matches(char *path, char *name)
{
  return selected_file.active && !strcmp(selected_file.path, path) &&
   !strcmp(selected_file.name, name);
}

u32 raw_fat_selected_file_size(void)
{
  return selected_file.size;
}

s32 raw_fat_read_selected_file(u32 offset, void *buffer, u32 size)
{
  u8 sector[RAW_FAT_SECTOR_SIZE];
  u8 *output = (u8 *)buffer;
  u32 cluster;
  u32 cluster_size;
  u32 skip_clusters;
  u32 cluster_offset;
  u32 sector_offset;
  u32 byte_offset;
  u32 copy_size;
  u32 remaining;
  u32 next_cluster;
  u32 max_file_cluster_steps;
  u32 cluster_steps = 0;

  if(!selected_file.active || offset >= selected_file.size)
    return -1;

  if((offset + size) > selected_file.size)
    size = selected_file.size - offset;

  if(!raw_fat_mount())
    return -1;

  sector_log_budget = 0;
  cluster_size = raw_volume.bytes_per_sector * raw_volume.sectors_per_cluster;
  max_file_cluster_steps = (selected_file.size + cluster_size - 1) /
   cluster_size;
  if(max_file_cluster_steps == 0 ||
   max_file_cluster_steps > raw_volume.cluster_count)
    return -1;

  skip_clusters = offset / cluster_size;
  cluster_offset = offset % cluster_size;
  cluster = selected_file.start_cluster;
  if(!cluster_is_valid(cluster))
    return -1;

  while(skip_clusters--)
  {
    if(cluster_steps++ >= max_file_cluster_steps)
      return -1;

    next_cluster = fat_next_cluster(cluster);
    if(next_cluster == 0 || cluster_is_eoc(next_cluster) ||
     !cluster_is_valid(next_cluster))
      return -1;
    cluster = next_cluster;
  }

  remaining = size;
  while(remaining)
  {
    sector_offset = cluster_offset / raw_volume.bytes_per_sector;
    byte_offset = cluster_offset % raw_volume.bytes_per_sector;

    if(raw_read_sector(cluster_to_sector(cluster) + sector_offset,
     sector) < 0)
      return -1;

    copy_size = raw_volume.bytes_per_sector - byte_offset;
    if(copy_size > remaining)
      copy_size = remaining;

    memcpy(output, sector + byte_offset, copy_size);
    output += copy_size;
    remaining -= copy_size;
    cluster_offset += copy_size;

    if(cluster_offset >= cluster_size && remaining)
    {
      if(cluster_steps++ >= max_file_cluster_steps)
        return -1;

      next_cluster = fat_next_cluster(cluster);
      if(next_cluster == 0 || cluster_is_eoc(next_cluster) ||
       !cluster_is_valid(next_cluster))
        return -1;
      cluster = next_cluster;
      cluster_offset = 0;
    }
  }

  return size;
}

void raw_fat_run_diagnostic(void)
{
  u8 sector[RAW_FAT_SECTOR_SIZE];
  s32 result;
  u32 partition_lba;

  runtime_log_printf("raw_fat diagnostic begin");
  runtime_log_printf("raw_fat diagnostic before rawFatMsInit");
  result = rawFatMsInit();
  runtime_log_printf("raw_fat diagnostic after rawFatMsInit result=%d",
   result);

  if(result < 0)
  {
    runtime_log_printf("raw_fat diagnostic end: rawFatMsInit failed");
    return;
  }

  runtime_log_printf("raw_fat diagnostic before read sector 0");
  result = rawFatMsReadSector(0, sector);
  runtime_log_printf("raw_fat diagnostic after read sector 0 result=%d",
   result);

  if(result < 0)
  {
    runtime_log_printf("raw_fat diagnostic end: sector 0 read failed");
    return;
  }

  runtime_log_bytes("raw_fat diagnostic sector0", sector, 64);
  runtime_log_printf("raw_fat diagnostic sector0 signature=%02X%02X bps=%u spc=%u",
   sector[510], sector[511], read_le16(sector + 11), sector[13]);

  if(sector_is_fat_bpb(sector))
  {
    runtime_log_printf("raw_fat diagnostic sector0 looks like FAT BPB");
    runtime_log_printf("raw_fat diagnostic end");
    return;
  }

  partition_lba = read_le32(sector + 446 + 8);
  runtime_log_printf("raw_fat diagnostic mbr partition_lba=%u type=%02X",
   partition_lba, sector[446 + 4]);

  if(partition_lba == 0)
  {
    runtime_log_printf("raw_fat diagnostic end: no partition lba");
    return;
  }

  runtime_log_printf("raw_fat diagnostic before read partition bpb lba=%u",
   partition_lba);
  result = rawFatMsReadSector(partition_lba, sector);
  runtime_log_printf("raw_fat diagnostic after read partition bpb result=%d",
   result);

  if(result < 0)
  {
    runtime_log_printf("raw_fat diagnostic end: partition bpb read failed");
    return;
  }

  runtime_log_bytes("raw_fat diagnostic bpb", sector, 64);
  runtime_log_printf("raw_fat diagnostic bpb signature=%02X%02X bps=%u spc=%u is_bpb=%u",
   sector[510], sector[511], read_le16(sector + 11), sector[13],
   sector_is_fat_bpb(sector));
  runtime_log_printf("raw_fat diagnostic end");
}
