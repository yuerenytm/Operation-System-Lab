#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define BLOCK_SIZE       64
#define NUM_BLOCKS       64
#define NUM_INODES       16
#define MAX_FILENAME     12
#define DIRECT_PTRS      4

typedef enum { TYPE_FREE, TYPE_FILE, TYPE_DIR } FileType;

// Directory Entry Structure (16 bytes)
typedef struct {
    int inode_num;
    char name[MAX_FILENAME];
} DirEntry;

// Inode Structure (32 bytes)
typedef struct {
    int id;
    FileType type;
    int size;
    int direct_blocks[DIRECT_PTRS];
} Inode;

// Block Structure
typedef struct {
    char data[BLOCK_SIZE];
} Block;

// Virtual Disk Memory Layout
char inode_bitmap[NUM_INODES];
char block_bitmap[NUM_BLOCKS];
Inode inode_table[NUM_INODES];
Block data_blocks[NUM_BLOCKS];

// Helper: Find a free slot in a bitmap
int find_free_slot(char *bitmap, int size) {
    for (int i = 0; i < size; i++) {
        if (bitmap[i] == 0) return i;
    }
    return -1;
}

// Initialize File System
void init_filesystem() {
    memset(inode_bitmap, 0, sizeof(inode_bitmap));
    memset(block_bitmap, 0, sizeof(block_bitmap));
    memset(data_blocks, 0, sizeof(data_blocks));

    for (int i = 0; i < NUM_INODES; i++) {
        inode_table[i].id = i;
        inode_table[i].type = TYPE_FREE;
        inode_table[i].size = 0;
        for (int j = 0; j < DIRECT_PTRS; j++) {
            inode_table[i].direct_blocks[j] = -1;
        }
    }

    // Setup Root Directory at Inode 0 and Data Block 0
    inode_bitmap[0] = 1;
    block_bitmap[0] = 1;
    
    inode_table[0].type = TYPE_DIR;
    inode_table[0].size = 0;
    inode_table[0].direct_blocks[0] = 0; // Block 0 stores directory entries

    // Initialize root directory block with empty entries (-1)
    DirEntry *dir = (DirEntry *)data_blocks[0].data;
    int max_entries = BLOCK_SIZE / sizeof(DirEntry);
    for (int i = 0; i < max_entries; i++) {
        dir[i].inode_num = -1;
    }
    printf("Simple File System initialized successfully.\n");
}

// Lookup a file name in the root directory
int lookup_file(const char *name) {
    DirEntry *dir = (DirEntry *)data_blocks[0].data;
    int max_entries = BLOCK_SIZE / sizeof(DirEntry);
    for (int i = 0; i < max_entries; i++) {
        if (dir[i].inode_num != -1 && strcmp(dir[i].name, name) == 0) {
            return dir[i].inode_num;
        }
    }
    return -1;
}

// Create an Empty File
bool create_file(const char *name) {
    if (strlen(name) >= MAX_FILENAME) {
        printf("Error: Filename too long (Max %d chars).\n", MAX_FILENAME - 1);
        return false;
    }
    if (lookup_file(name) != -1) {
        printf("Error: File '%s' already exists.\n", name);
        return false;
    }

    // Find free directory entry slot in Block 0
    DirEntry *dir = (DirEntry *)data_blocks[0].data;
    int max_entries = BLOCK_SIZE / sizeof(DirEntry);
    int dir_idx = -1;
    for (int i = 0; i < max_entries; i++) {
        if (dir[i].inode_num == -1) {
            dir_idx = i;
            break;
        }
    }
    if (dir_idx == -1) {
        printf("Error: Root directory block is full.\n");
        return false;
    }

    // Allocate Inode
    int free_inode = find_free_slot(inode_bitmap, NUM_INODES);
    if (free_inode == -1) {
        printf("Error: No free Inodes available.\n");
        return false;
    }

    // Configure Inode
    inode_bitmap[free_inode] = 1;
    inode_table[free_inode].type = TYPE_FILE;
    inode_table[free_inode].size = 0;

    // Add to Directory Entry
    dir[dir_idx].inode_num = free_inode;
    strncpy(dir[dir_idx].name, name, MAX_FILENAME);

    printf("File '%s' created successfully (Assigned Inode: %d).\n", name, free_inode);
    return true;
}

// Write Content to a File
bool write_file(const char *name, const char *content) {
    int ino = lookup_file(name);
    if (ino == -1) {
        printf("Error: File '%s' not found.\n", name);
        return false;
    }

    int len = strlen(content);
    int blocks_needed = (len + BLOCK_SIZE - 1) / BLOCK_SIZE;
    if (blocks_needed > DIRECT_PTRS) {
        printf("Error: File size exceeds direct block limits (Max %d bytes).\n", BLOCK_SIZE * DIRECT_PTRS);
        return false;
    }

    // Free previously allocated blocks for this file (Overwrite mode)
    for (int i = 0; i < DIRECT_PTRS; i++) {
        int b = inode_table[ino].direct_blocks[i];
        if (b != -1) {
            block_bitmap[b] = 0;
            inode_table[ino].direct_blocks[i] = -1;
        }
    }

    // Allocate new blocks and write content
    int content_ptr = 0;
    for (int i = 0; i < blocks_needed; i++) {
        int free_block = find_free_slot(block_bitmap, NUM_BLOCKS);
        if (free_block == -1) {
            printf("Error: Disk out of space.\n");
            return false;
        }
        block_bitmap[free_block] = 1;
        inode_table[ino].direct_blocks[i] = free_block;

        // Copy chunk to virtual data block
        memset(data_blocks[free_block].data, 0, BLOCK_SIZE);
        int chunk_size = (len - content_ptr > BLOCK_SIZE) ? BLOCK_SIZE : (len - content_ptr);
        memcpy(data_blocks[free_block].data, &content[content_ptr], chunk_size);
        content_ptr += chunk_size;
    }

    inode_table[ino].size = len;
    printf("Successfully wrote %d bytes to file '%s'.\n", len, name);
    return true;
}

// Read Content from a File
void read_file(const char *name) {
    int ino = lookup_file(name);
    if (ino == -1) {
        printf("Error: File '%s' not found.\n", name);
        return;
    }

    if (inode_table[ino].size == 0) {
        printf("File '%s' is empty.\n", name);
        return;
    }

    printf("--- Content of '%s' ---\n", name);
    int bytes_to_read = inode_table[ino].size;
    for (int i = 0; i < DIRECT_PTRS; i++) {
        int b = inode_table[ino].direct_blocks[i];
        if (b != -1) {
            int chunk = (bytes_to_read > BLOCK_SIZE) ? BLOCK_SIZE : bytes_to_read;
            for (int j = 0; j < chunk; j++) {
                putchar(data_blocks[b].data[j]);
            }
            bytes_to_read -= chunk;
        }
    }
    printf("\n-----------------------\n");
}

// Delete a File
bool delete_file(const char *name) {
    int ino = lookup_file(name);
    if (ino == -1) {
        printf("Error: File '%s' not found.\n", name);
        return false;
    }

    // 1. Free Data Blocks in Block Bitmap
    for (int i = 0; i < DIRECT_PTRS; i++) {
        int b = inode_table[ino].direct_blocks[i];
        if (b != -1) {
            block_bitmap[b] = 0;
            inode_table[ino].direct_blocks[i] = -1;
        }
    }

    // 2. Free Inode in Inode Bitmap
    inode_bitmap[ino] = 0;
    inode_table[ino].type = TYPE_FREE;
    inode_table[ino].size = 0;

    // 3. Clear Directory Entry
    DirEntry *dir = (DirEntry *)data_blocks[0].data;
    int max_entries = BLOCK_SIZE / sizeof(DirEntry);
    for (int i = 0; i < max_entries; i++) {
        if (dir[i].inode_num == ino) {
            dir[i].inode_num = -1;
            memset(dir[i].name, 0, MAX_FILENAME);
            break;
        }
    }

    printf("File '%s' deleted successfully.\n", name);
    return true;
}

// Display Storage Status & Metadata
void show_storage_status() {
    printf("\n===== FILE SYSTEM STORAGE STATUS =====\n");
    
    // Count Free Resources
    int free_inodes = 0, free_blocks = 0;
    for (int i = 0; i < NUM_INODES; i++) if (inode_bitmap[i] == 0) free_inodes++;
    for (int i = 0; i < NUM_BLOCKS; i++) if (block_bitmap[i] == 0) free_blocks++;

    printf("Free Inodes: %d / %d | Free Blocks: %d / %d\n", free_inodes, NUM_INODES, free_blocks, NUM_BLOCKS);

    // List Files
    printf("\nFile List (Root Directory):\n");
    printf("Name\t\tInode\tSize (Bytes)\tAllocated Blocks\n");
    printf("------------------------------------------------------\n");
    DirEntry *dir = (DirEntry *)data_blocks[0].data;
    int max_entries = BLOCK_SIZE / sizeof(DirEntry);
    for (int i = 0; i < max_entries; i++) {
        if (dir[i].inode_num != -1) {
            int ino = dir[i].inode_num;
            printf("%-12s\t%d\t%d\t\t", dir[i].name, ino, inode_table[ino].size);
            for (int j = 0; j < DIRECT_PTRS; j++) {
                if (inode_table[ino].direct_blocks[j] != -1) {
                    printf("%d ", inode_table[ino].direct_blocks[j]);
                }
            }
            printf("\n");
        }
    }
    printf("======================================================\n\n");
}

int main() {
    init_filesystem();
    int choice;
    char name[MAX_FILENAME];
    char content[256];

    do {
        printf("--- SFS Shell Menu ---\n");
        printf("1. Create File\n2. Write File\n3. Read File\n4. Delete File\n5. Show Storage Status\n0. Exit\n");
        printf("Enter command: ");
        if (scanf("%d", &choice) != 1) break;

        switch (choice) {
            case 1:
                printf("Enter filename: ");
                scanf("%s", name);
                create_file(name);
                break;
            case 2:
                printf("Enter filename: ");
                scanf("%s", name);
                printf("Enter text content (no spaces): ");
                scanf("%s", content);
                write_file(name, content);
                break;
            case 3:
                printf("Enter filename: ");
                scanf("%s", name);
                read_file(name);
                break;
            case 4:
                printf("Enter filename: ");
                scanf("%s", name);
                delete_file(name);
                break;
            case 5:
                show_storage_status();
                break;
            case 0:
                printf("Exiting System.\n");
                break;
            default:
                printf("Invalid command.\n");
        }
        printf("\n");
    } while (choice != 0);

    return 0;
}