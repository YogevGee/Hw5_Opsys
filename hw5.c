#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "fs.h"

// 1. Define types required by fs.h
typedef unsigned int uint;
typedef unsigned short ushort;



// Global file descriptor for the image
int img_fd;
struct superblock sb;

// Read a specific block from the image
void read_block(uint block_num, void *buf) {
    if (lseek(img_fd, block_num * BSIZE, SEEK_SET) < 0) {
        perror("lseek");
        exit(1);
    }
    if (read(img_fd, buf, BSIZE) != BSIZE) {
        perror("read");
        exit(1);
    }
}

//  Read an inode given its number (inum)
void read_inode(uint inum, struct dinode *ip) {
    // 1. Calculate the block number containing this inode
    uint block_num = IBLOCK(inum, sb);
    
    // 2. Read that block into a temporary buffer
    char buf[BSIZE];
    read_block(block_num, buf);

    // 3. Extract the specific inode from the buffer
    struct dinode *dip = (struct dinode*)buf;
    *ip = dip[inum % IPB]; 
}

void ls_command() {
    struct dinode root_inode;
    read_inode(ROOTINO, &root_inode);

    struct dirent *de;
    char buf[BSIZE];
    struct dinode file_inode;

    // Iterate over direct blocks of the root directory
    for (int i = 0; i < NDIRECT; i++) {
        uint block_num = root_inode.addrs[i];
        
        // If the address is 0, this block is not used
        if (block_num == 0)
            continue;

        // Read the directory data block
        read_block(block_num, buf);
        de = (struct dirent *)buf;

        // Iterate over directory entries within this block
        for (int j = 0; j < BSIZE / sizeof(struct dirent); j++) {
            if (de[j].inum == 0)
                continue; // Empty directory entry

            // Read the inode for this specific file to get Type and Size
            read_inode(de[j].inum, &file_inode);

            // Print format: Name Type Inode Size
            printf("%s %d %d %d\n", de[j].name, file_inode.type, de[j].inum, file_inode.size);
        }
    }
}

void cp_command(char *xv6_name, char *linux_name) {
    struct dinode root_inode;
    read_inode(ROOTINO, &root_inode);

    struct dirent *de;
    char buf[BSIZE];
    int found = 0;
    uint target_inum = 0;

    // Search for the file in the root directory
    for (int i = 0; i < NDIRECT; i++) {
        uint block_num = root_inode.addrs[i];
        if (block_num == 0) continue;

        read_block(block_num, buf);
        de = (struct dirent *)buf;

        for (int j = 0; j < BSIZE / sizeof(struct dirent); j++) {
            if (de[j].inum == 0) continue;

            // Check if name matches
            if (strncmp(de[j].name, xv6_name, DIRSIZ) == 0) {
                target_inum = de[j].inum;
                found = 1;
                break;
            }
        }
        if (found) break;
    }
    if (!found) {
        // Exact error message required by the assignment
        fprintf(stderr, "File %s does not exist in the root directory\n", xv6_name);
        exit(1);
    }
    // Read the target file's inode
    struct dinode target_inode;
    read_inode(target_inum, &target_inode);

    // Open linux for writing
    int out_fd = open(linux_name, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (out_fd < 0) {
        perror("open linux file");
        exit(1);
    }

    // Write data blocks to linux file
    int bytes_left = target_inode.size;

    for(int i = 0; i < NDIRECT; i++){
        if(bytes_left <= 0) break;

        uint block_num = target_inode.addrs[i];
        if(block_num == 0) break; // shouldnt happend if size >0
        read_block(block_num, buf);

        // determine how much to write
        int bytes_to_write = (bytes_left < BSIZE) ? bytes_left : BSIZE;

        if(write(out_fd, buf, bytes_to_write) != bytes_to_write){
            perror("write to linux file");
            close(out_fd);
            exit(1);
        }
        bytes_left -= bytes_to_write;

    }
    close(out_fd);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <fs.img> <ls|cp> [args...]\n", argv[0]);
        exit(1);
    }

    // Open file system image
    img_fd = open(argv[1], O_RDONLY);
    if (img_fd < 0) {
        perror("open");
        exit(1);
    }

    // Read Superblock (Block 1)
    if (lseek(img_fd, 1 * BSIZE, SEEK_SET) < 0) {
        perror("lseek");
        exit(1);
    }
    if (read(img_fd, &sb, sizeof(sb)) != sizeof(sb)) {
        perror("read");
        exit(1);
    }

    // Dispatch commands
    if (strcmp(argv[2], "ls") == 0) {
        ls_command();
    } 
    else if (strcmp(argv[2], "cp") == 0) {
        if (argc < 5) {
            fprintf(stderr, "Usage: %s <fs.img> cp <src> <dest>\n", argv[0]);
            exit(1);
        }
        cp_command(argv[3], argv[4]);
    } else {
        fprintf(stderr, "Unknown command: %s\n", argv[2]);
        exit(1);
    }

    close(img_fd);
    return 0;
}