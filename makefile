CC = gcc
CFLAGS = -wall -g
all: hw5

hw5: hw5.c fs.h
	$(CC) $(CFLAGS) -o hw5 hw5.c
clean:
	rm -f hw5 *.o