ifeq ($(HOSTTYPE),)
HOSTTYPE := $(shell uname -m)_$(shell uname -s)
endif

NAME    = libft_malloc_$(HOSTTYPE).so
SYMLINK = libft_malloc.so

SRC_DIR = src
OBJ_DIR = obj

SRC_DIRS = $(SRC_DIR) $(SRC_DIR)/core $(SRC_DIR)/utils $(SRC_DIR)/debug

SRCS    = $(foreach dir, $(SRC_DIRS), $(wildcard $(dir)/*.c))

OBJS    = $(patsubst %.c, $(OBJ_DIR)/%.o, $(SRCS))

CC      = cc
CFLAGS  = -Wall -Werror -Wextra -g3 -fPIC -pthread

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) -shared $(OBJS) -o $(NAME)
	ln -sf $(NAME) $(SYMLINK)

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

test: all
	@$(MAKE) -C test

t0: all
	@$(MAKE) -C test t0

t1: all
	@$(MAKE) -C test t1

t2: all
	@$(MAKE) -C test t2

t3: all
	@$(MAKE) -C test t3

t4: all
	@$(MAKE) -C test t4

clean:
	@$(MAKE) -C test clean
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -rf $(NAME) $(SYMLINK)

re: fclean all

.PHONY: all clean fclean re