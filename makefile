CC = gcc
CFLAGS = -ansi -pedantic -Wall -I$(HOME)/local/include
LDFLAGS = -L$(HOME)/local/lib -Wl,-rpath,$(HOME)/local/lib
LDLIBS = -lpng -lz -lm
OBJS = main.o image.o #lzw.o

stegim.exe: $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o stegim.exe $(OBJS) $(LDLIBS)

main.o: main.c image.h #lzw.h
image.o: image.c image.h
#lzw.o: lzw.c lzw.h

clean:
	rm -f $(OBJS) stegim.exe