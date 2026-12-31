CC = gcc
CFLAGS = -ansi -pedantic -Wall -Wextra -I$(HOME)/local/include
LDFLAGS = -L$(HOME)/local/lib -Wl,-rpath,$(HOME)/local/lib
LDLIBS = -lpng -lz -lm
OBJS = main.o steg.o image.o lzw.o payload.o crc32.o

stegim.exe: $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o stegim.exe $(OBJS) $(LDLIBS)

main.o: main.c steg.h
steg.o: steg.c steg.h image.h payload.h lzw.h crc32.h
image.o: image.c image.h
lzw.o: lzw.c lzw.h payload.h
payload.o: payload.c payload.h
crc32.o: crc32.c crc32.h

clean:
	rm -f $(OBJS) stegim.exe