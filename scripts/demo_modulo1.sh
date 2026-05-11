#!/bin/bash
cd "$(dirname "$0")/../src"
echo "=== DEMO MODULO 1: Servidor TCP Multihilo con Mutex ==="
pkill -f "./servidor" 2>/dev/null; sleep 0.3
./servidor &
SERVER_PID=$!
echo "[*] Servidor iniciado (PID=$SERVER_PID)"
sleep 0.5

echo -n "Estado inicial:            "; ./cliente CONSULTAR 0 oro
echo -n "TOMAR 20 oro:              "; ./cliente TOMAR 20 oro
echo -n "TOMAR 50 plata:            "; ./cliente TOMAR 50 plata
echo -n "DEPOSITAR 5 gemas:         "; ./cliente DEPOSITAR 5 gemas
echo ""
echo "--- 6 clientes concurrentes tomando oro ---"
for i in 1 2 3 4 5 6; do ./cliente TOMAR 5 oro & done; wait
echo -n "Estado tras concurrencia:  "; ./cliente CONSULTAR 0 oro
echo ""
echo "--- Intento de tomar mas de lo disponible ---"
./cliente TOMAR 9999 plata
echo ""
kill $SERVER_PID 2>/dev/null
echo "[*] Log guardado en results/logs/servidor.log"
