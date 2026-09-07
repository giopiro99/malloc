NAME    = malloc

SRC_DIR = src
OBJ_DIR = obj

# Definisci le tue cartelle
SRC_DIRS = $(SRC_DIR) $(SRC_DIR)/core $(SRC_DIR)/utils $(SRC_DIR)/debug

# Cerca tutti i .c in quelle cartelle
SRCS    = main.c $(foreach dir, $(SRC_DIRS), $(wildcard $(dir)/*.c))

# Trasforma i percorsi .c in obj/.o (es: src/core/file.c -> obj/src/core/file.o)
OBJS    = $(patsubst %.c, $(OBJ_DIR)/%.o, $(SRCS))

CC      = cc
CFLAGS  = -Wall -Werror -Wextra -g3

VAL     = valgrind --leak-check=full --track-origins=yes

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

# Crea dinamicamente le sottocartelle dentro obj/ usando $(dir $@)
$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(NAME)
	./$(NAME)

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -rf $(NAME)

re: fclean all

debug: CFLAGS += -g3 -DDEBUG
debug: re

val: debug
	$(VAL) ./$(NAME)

.PHONY: all clean fclean re run debug val