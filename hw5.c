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

    // TODO: Iterate over root_inode.addrs[], cast to struct dirent, and print
    printf("Listing root directory...\n"); 
}

void cp_command(char *xv6_name, char *linux_name) {
    struct dinode root_inode;
    read_inode(ROOTINO, &root_inode);

    // TODO: Find xv6_name in root_inode, get its inode, and write data to linux_name
    printf("Copying %s to %s...\n", xv6_name, linux_name);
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