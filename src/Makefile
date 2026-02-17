CC = gcc
CFLAGS = -Wall -Wextra -g
LDFLAGS =
SRC_DIR = .
OBJ_DIR = .
BIN = client

SRCS = $(SRC_DIR)/client.c $(SRC_DIR)/helpers.c $(SRC_DIR)/requests.c $(SRC_DIR)/buffer.c
OBJS = $(SRCS:.c=.o)

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $(BIN) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ_DIR)/*.o $(BIN)

.PHONY: all clean