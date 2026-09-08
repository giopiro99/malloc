NAME0 = test0_basic
NAME1 = test1_edge_case
NAME2 = test2_stress
NAME3 = test3_thread
NAME4 = test4_hexdump

CC = cc
CFLAGS = -I../includes
LDFLAGS = -L.. -lft_malloc
BIN_DIR = bin

all: $(BIN_DIR) $(BIN_DIR)/$(NAME0) $(BIN_DIR)/$(NAME1) $(BIN_DIR)/$(NAME2) $(BIN_DIR)/$(NAME3) $(BIN_DIR)/$(NAME4)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/$(NAME0): $(NAME0).c | $(BIN_DIR)
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

$(BIN_DIR)/$(NAME1): $(NAME1).c | $(BIN_DIR)
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

$(BIN_DIR)/$(NAME2): $(NAME2).c | $(BIN_DIR)
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

$(BIN_DIR)/$(NAME3): $(NAME3).c | $(BIN_DIR)
	$(CC) $(CFLAGS) $< $(LDFLAGS) -lpthread -o $@

$(BIN_DIR)/$(NAME4): $(NAME4).c | $(BIN_DIR)
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

t0: $(BIN_DIR)/$(NAME0)
	LD_LIBRARY_PATH=.. ./$<

t1: $(BIN_DIR)/$(NAME1)
	LD_LIBRARY_PATH=.. ./$<

t2: $(BIN_DIR)/$(NAME2)
	LD_LIBRARY_PATH=.. ./$<

t3: $(BIN_DIR)/$(NAME3)
	LD_LIBRARY_PATH=.. ./$<

t4: $(BIN_DIR)/$(NAME4)
	LD_LIBRARY_PATH=.. ./$<

clean:
	rm -rf $(BIN_DIR)

re: clean all

.PHONY: all clean re t0 t1 t2 t3 t4