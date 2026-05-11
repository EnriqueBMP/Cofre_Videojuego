# Proyecto SO - Cofre de Videojuego
**Universidad de las Américas Puebla — Sistemas Operativos — Primavera 2026**

Integrantes: Kaim Patricio / Enrique Bernal (184878)

---

## Descripción

Sistema que simula el acceso concurrente a un cofre de videojuego. Demuestra dos fenómenos de Sistemas Operativos:

- **Módulo 1:** Servidor TCP multihilo con `pthread_mutex_t` protegiendo un recurso compartido (el cofre).
- **Módulo 2:** Experimento que compara el comportamiento con y sin mutex (condición de carrera).

---

## Dependencias

```bash
sudo apt install gcc make
# (No se necesitan librerías externas; pthreads viene con glibc)
```

---

## Compilación

```bash
make
```

O manualmente:

```bash
cd src
gcc -Wall -O2 -o servidor      servidor.c      -lpthread
gcc -Wall -O2 -o cliente       cliente.c
gcc -Wall -O2 -o race_condition race_condition.c -lpthread
```

---

## Ejecución

### Módulo 1 — Servidor TCP con Mutex

**Terminal 1 (servidor):**
```bash
cd src
./servidor
```

**Terminal 2 (cliente):**
```bash
cd src
./cliente CONSULTAR 0 oro
./cliente TOMAR 20 oro
./cliente DEPOSITAR 5 gemas
./cliente TOMAR 9999 plata       # intento fallido
```

**Clientes concurrentes (Terminal 2):**
```bash
for i in 1 2 3 4 5 6; do ./cliente TOMAR 5 oro & done; wait
./cliente CONSULTAR 0 oro
```

Log generado en: `results/logs/servidor.log`

---

### Módulo 2 — Condición de Carrera

```bash
cd src
./race_condition
```

Ejecuta 8 hilos con y sin mutex haciendo 1000 operaciones cada uno.  
Log generado en: `results/logs/race_condition.log`

---

## Estructura del proyecto

```
project/
├── Makefile
├── README.md
├── src/
│   ├── servidor.c
│   ├── cliente.c
│   └── race_condition.c
├── scripts/
│   └── (scripts de demo)
└── results/
    ├── logs/
    ├── tables/
    └── screenshots/
```

---

## Resultados esperados

**Módulo 1:** El servidor acepta múltiples clientes simultáneos sin corrupción del estado del cofre. El mutex garantiza que solo un hilo modifica el cofre a la vez.

**Módulo 2:**
- Sin mutex: el valor final difiere del esperado (race condition).
- Con mutex: el valor final es exactamente el esperado.
