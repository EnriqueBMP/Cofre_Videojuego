CC      = gcc
CFLAGS  = -Wall -Wextra -O2
LDFLAGS = -lpthread

all: servidor cliente race_condition

servidor: src/servidor.c
	$(CC) $(CFLAGS) -o src/servidor src/servidor.c $(LDFLAGS)
	@echo "[OK] servidor"

cliente: src/cliente.c
	$(CC) $(CFLAGS) -o src/cliente src/cliente.c
	@echo "[OK] cliente"

race_condition: src/race_condition.c
	$(CC) $(CFLAGS) -o src/race_condition src/race_condition.c $(LDFLAGS)
	@echo "[OK] race_condition"

clean:
	rm -f src/servidor src/cliente src/race_condition
	rm -f results/logs/*.log

.PHONY: all clean
