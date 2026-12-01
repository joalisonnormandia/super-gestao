CC     = gcc
CFLAGS = -Wall -Wextra -O2
OBJ    = $(patsubst %.c,%.o,$(wildcard *.c))
ifeq ($(OS),Windows_NT)
  LIBS = -lws2_32
  EXE  = .exe
endif

supermercado$(EXE): $(OBJ)
	$(CC) -o $@ $^ $(LIBS)

%.o: %.c $(wildcard *.h)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o supermercado supermercado.exe
