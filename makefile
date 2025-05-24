CC = gcc
HEADERS = ./headers
SOURCES = src
CFLAGS = -Wall -Wextra -g -lcrypto -lssl -pthread -I $(HEADERS)
EXEC = AP2P

SRC_FILES := $(wildcard $(SOURCES)/*.c)
OBJ := $(patsubst $(SOURCES)/%.c,$(SOURCES)/%.o,$(SRC_FILES))
DEPS := $(patsubst $(SOURCES)/%.c,$(HEADERS)/%.h,$(SRC_FILES))

.PHONY: all run clean

all : $(EXEC)

run : $(EXEC)
	./$(EXEC)

$(SOURCES)/%.o: $(SOURCES)/%.c $(DEPS)
	$(CC) -c $< -o $@ $(CFLAGS)

$(EXEC): $(OBJ)
	$(CC) $^ -o $@ $(CFLAGS)

clean:
	rm -f $(EXEC) $(SOURCES)/*.o
	rm -f *.pem