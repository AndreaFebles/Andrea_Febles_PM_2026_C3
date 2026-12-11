/*
 * Ajedrez en C puro - TUI para Windows (Code::Blocks + MinGW)
 * Compilar: gcc ajedrez.c -o ajedrez.exe   (o Build and run en Code::Blocks)
 *
 * Controles:
 *   Flechas / W A S D : mover cursor
 *   Enter / Espacio   : seleccionar pieza o confirmar movimiento
 *   Q                 : salir del juego
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <windows.h>
#include <conio.h>

#define FILAS 8
#define COLUMNAS 8

typedef enum { VACIO, PEON, TORRE, CABALLO, ALFIL, REINA, REY } TipoPieza;
typedef enum { NINGUNO = 0, BLANCA = 1, NEGRA = 2 } Color;

typedef struct {
    TipoPieza tipo;
    Color color;
    bool seHaMovido;
} Pieza;

/* Estado global */
Pieza tablero[FILAS][COLUMNAS];
int cursorFila = 0, cursorCol = 0;
int selFila = -1, selCol = -1;
bool haySeleccion = false;
Color turno = BLANCA;
int juegoEstado = 0;   /* 0 jugando, 1 blancas ganan, 2 negras ganan, 3 tablas, 99 salir */
char mensaje[120] = "¡Bienvenido! Blancas empiezan.";

int alFila = -1, alCol = -1;
Color alColor = NINGUNO;

HANDLE hConsola;
Pieza copiaTablero[FILAS][COLUMNAS];

/* ================= PROTOTIPOS ================= */

void gotoxy(int x, int y);
void setColor(int atributos);
void ocultarCursor(void);
void inicializarTablero(void);
char simboloPieza(Pieza p);
void dibujar(void);

bool dentro(int f, int c);
bool caminoDespejado(int f1, int c1, int f2, int c2);
bool movimientoPiezaValido(int f1, int c1, int f2, int c2);

void copiarTablero(Pieza dst[FILAS][COLUMNAS], Pieza src[FILAS][COLUMNAS]);
void aplicarMovimientoEn(int f1, int c1, int f2, int c2, Pieza t[FILAS][COLUMNAS]);
void encontrarReyEn(Pieza t[FILAS][COLUMNAS], Color c, int *f, int *col);
bool casillaAtacadaEn(Pieza t[FILAS][COLUMNAS], int f, int c, Color porQuien);
bool reyEnJaqueEn(Pieza t[FILAS][COLUMNAS], Color c);
bool movimientoPiezaValidoEn(Pieza t[FILAS][COLUMNAS], int f1, int c1, int f2, int c2);
bool caminoDespejadoEn(Pieza t[FILAS][COLUMNAS], int f1, int c1, int f2, int c2);
bool esMovimientoValidoPieza(int f1, int c1, int f2, int c2);
bool reyEnJaque(void);
bool reyEnJaqueDespuesDe(int f1, int c1, int f2, int c2);
bool movimientoEsLegal(int f1, int c1, int f2, int c2);
bool hayMovimientosLegales(Color c);

void ejecutarMovimientoReal(int f1, int c1, int f2, int c2);
void verificarEstadoJuego(void);
void seleccionar(int f, int c);
void leerEntrada(void);

/* ================= Utilidades de consola TUI ================= */

void gotoxy(int x, int y) {
    COORD c = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(hConsola, c);
}

void setColor(int atributos) {
    SetConsoleTextAttribute(hConsola, (WORD)atributos);
}

void ocultarCursor(void) {
    CONSOLE_CURSOR_INFO cci;
    cci.dwSize = 20;
    cci.bVisible = FALSE;
    SetConsoleCursorInfo(hConsola, &cci);
}

/* ================= Inicialización ================= */

void inicializarTablero(void) {
    for (int f = 0; f < FILAS; f++)
        for (int c = 0; c < COLUMNAS; c++)
            tablero[f][c] = (Pieza){ VACIO, NINGUNO, false };

    /* Negras arriba */
    tablero[0][0] = (Pieza){ TORRE, NEGRA, false };
    tablero[0][1] = (Pieza){ CABALLO, NEGRA, false };
    tablero[0][2] = (Pieza){ ALFIL, NEGRA, false };
    tablero[0][3] = (Pieza){ REINA, NEGRA, false };
    tablero[0][4] = (Pieza){ REY, NEGRA, false };
    tablero[0][5] = (Pieza){ ALFIL, NEGRA, false };
    tablero[0][6] = (Pieza){ CABALLO, NEGRA, false };
    tablero[0][7] = (Pieza){ TORRE, NEGRA, false };
    for (int c = 0; c < COLUMNAS; c++)
        tablero[1][c] = (Pieza){ PEON, NEGRA, false };

    /* Blancas abajo */
    for (int c = 0; c < COLUMNAS; c++)
        tablero[6][c] = (Pieza){ PEON, BLANCA, false };
    tablero[7][0] = (Pieza){ TORRE, BLANCA, false };
    tablero[7][1] = (Pieza){ CABALLO, BLANCA, false };
    tablero[7][2] = (Pieza){ ALFIL, BLANCA, false };
    tablero[7][3] = (Pieza){ REINA, BLANCA, false };
    tablero[7][4] = (Pieza){ REY, BLANCA, false };
    tablero[7][5] = (Pieza){ ALFIL, BLANCA, false };
    tablero[7][6] = (Pieza){ CABALLO, BLANCA, false };
    tablero[7][7] = (Pieza){ TORRE, BLANCA, false };
}

/* ================= Dibujo ================= */

char simboloPieza(Pieza p) {
    switch (p.tipo) {
        case PEON:  return p.color == BLANCA ? 'P' : 'p';
        case TORRE: return p.color == BLANCA ? 'R' : 'r';
        case CABALLO: return p.color == BLANCA ? 'N' : 'n';
        case ALFIL: return p.color == BLANCA ? 'B' : 'b';
        case REINA: return p.color == BLANCA ? 'Q' : 'q';
        case REY:   return p.color == BLANCA ? 'K' : 'k';
        default:    return ' ';
    }
}

void dibujar(void) {
    system("cls");

    setColor(7);
    gotoxy(0, 0);
    printf("   a b c d e f g h\n");

    for (int f = 0; f < FILAS; f++) {
        gotoxy(0, 1 + f);
        setColor(7);
        printf("%d ", 8 - f);

        for (int c = 0; c < COLUMNAS; c++) {
            int x = 3 + c * 2;
            gotoxy(x, 1 + f);

            Pieza p = tablero[f][c];
            bool esCursor = (f == cursorFila && c == cursorCol);
            bool esSeleccionada = (haySeleccion && f == selFila && c == selCol);
            bool esDestinoValido = (haySeleccion &&
                                    esMovimientoValidoPieza(selFila, selCol, f, c) &&
                                    !reyEnJaqueDespuesDe(selFila, selCol, f, c));

            if (esCursor || esSeleccionada)
                setColor(FOREGROUND_INTENSITY | FOREGROUND_GREEN | FOREGROUND_RED);
            else if (esDestinoValido)
                setColor(FOREGROUND_GREEN);
            else
                setColor(((f + c) % 2 == 0) ? 7 : 8);

            if (p.tipo != VACIO) {
                setColor(p.color == BLANCA ? 15 : 8);
                printf("%c ", simboloPieza(p));
            } else {
                if (esDestinoValido)
                    printf("* ");
                else
                    printf("  ");
            }
        }
    }

    gotoxy(0, 10);
    setColor(7);
    printf("Turno: %s\n", turno == BLANCA ? "Blancas" : "Negras");
    printf("%s\n", mensaje);
    printf("Controles: Flechas/WASD mover | Enter/Espacio seleccionar | Q salir\n");
}

/* ================= Lógica de movimiento ================= */

bool dentro(int f, int c) {
    return f >= 0 && f < FILAS && c >= 0 && c < COLUMNAS;
}

bool caminoDespejado(int f1, int c1, int f2, int c2) {
    int df = (f2 > f1) ? 1 : (f2 < f1) ? -1 : 0;
    int dc = (c2 > c1) ? 1 : (c2 < c1) ? -1 : 0;
    int f = f1 + df, c = c1 + dc;
    while (f != f2 || c != c2) {
        if (tablero[f][c].tipo != VACIO) return false;
        f += df;
        c += dc;
    }
    return true;
}

bool movimientoPiezaValido(int f1, int c1, int f2, int c2) {
    if (!dentro(f1, c1) || !dentro(f2, c2)) return false;
    Pieza origen = tablero[f1][c1];
    Pieza destino = tablero[f2][c2];
    if (origen.tipo == VACIO) return false;
    if (destino.tipo != VACIO && destino.color == origen.color) return false;

    int df = abs(f2 - f1);
    int dc = abs(c2 - c1);

    switch (origen.tipo) {
        case PEON: {
            int dir = (origen.color == BLANCA) ? -1 : 1;
            int filaInicial = (origen.color == BLANCA) ? 6 : 1;
            if (c1 == c2) {
                if (destino.tipo != VACIO) return false;
                if (f2 == f1 + dir) return true;
                if (f1 == filaInicial && f2 == f1 + 2 * dir &&
                    tablero[f1 + dir][c1].tipo == VACIO &&
                    destino.tipo == VACIO) return true;
                return false;
            } else {
                if (dc == 1 && f2 == f1 + dir && destino.tipo != VACIO &&
                    destino.color != origen.color) return true;
                if (dc == 1 && f2 == f1 + dir && destino.tipo == VACIO) {
                    if (alColor != NINGUNO && alColor != origen.color &&
                        alFila == f1 && abs(alCol - c1) == 1 && alCol == c2)
                        return true;
                }
                return false;
            }
        }
        case TORRE:
            if (f1 != f2 && c1 != c2) return false;
            return caminoDespejado(f1, c1, f2, c2);
        case CABALLO:
            return (df == 1 && dc == 2) || (df == 2 && dc == 1);
        case ALFIL:
            if (df != dc) return false;
            return caminoDespejado(f1, c1, f2, c2);
        case REINA:
            if (f1 != f2 && c1 != c2 && df != dc) return false;
            return caminoDespejado(f1, c1, f2, c2);
        case REY:
            if (df <= 1 && dc <= 1) return true;
            if (df == 0 && dc == 2 && !origen.seHaMovido) {
                if (c2 == 6) {
                    Pieza torre = tablero[f1][7];
                    if (torre.tipo == TORRE && torre.color == origen.color && !torre.seHaMovido &&
                        tablero[f1][5].tipo == VACIO && tablero[f1][6].tipo == VACIO)
                        return true;
                } else if (c2 == 2) {
                    Pieza torre = tablero[f1][0];
                    if (torre.tipo == TORRE && torre.color == origen.color && !torre.seHaMovido &&
                        tablero[f1][3].tipo == VACIO && tablero[f1][2].tipo == VACIO &&
                        tablero[f1][1].tipo == VACIO)
                        return true;
                }
            }
            return false;
        default:
            return false;
    }
}

/* Simulación sobre tablero copia */
void copiarTablero(Pieza dst[FILAS][COLUMNAS], Pieza src[FILAS][COLUMNAS]) {
    memcpy(dst, src, sizeof(Pieza) * FILAS * COLUMNAS);
}

void aplicarMovimientoEn(int f1, int c1, int f2, int c2, Pieza t[FILAS][COLUMNAS]) {
    Pieza origen = t[f1][c1];
    Pieza destino = t[f2][c2];

    t[f2][c2] = origen;
    t[f1][c1] = (Pieza){ VACIO, NINGUNO, false };
    t[f2][c2].seHaMovido = true;

    if (origen.tipo == PEON && c1 != c2 && destino.tipo == VACIO) {
        t[f1][c2] = (Pieza){ VACIO, NINGUNO, false };
    }

    if (origen.tipo == PEON && (f2 == 0 || f2 == 7))
        t[f2][c2].tipo = REINA;

    if (origen.tipo == REY && abs(c2 - c1) == 2) {
        if (c2 == 6) {
            t[f2][5] = t[f2][7];
            t[f2][7] = (Pieza){ VACIO, NINGUNO, false };
            t[f2][5].seHaMovido = true;
        } else if (c2 == 2) {
            t[f2][3] = t[f2][0];
            t[f2][0] = (Pieza){ VACIO, NINGUNO, false };
            t[f2][3].seHaMovido = true;
        }
    }
}

void encontrarReyEn(Pieza t[FILAS][COLUMNAS], Color c, int *f, int *col) {
    for (int i = 0; i < FILAS; i++)
        for (int j = 0; j < COLUMNAS; j++)
            if (t[i][j].tipo == REY && t[i][j].color == c) {
                *f = i;
                *col = j;
                return;
            }
}

bool casillaAtacadaEn(Pieza t[FILAS][COLUMNAS], int f, int c, Color porQuien) {
    for (int i = 0; i < FILAS; i++) {
        for (int j = 0; j < COLUMNAS; j++) {
            Pieza p = t[i][j];
            if (p.tipo != VACIO && p.color == porQuien) {
                if (movimientoPiezaValidoEn(t, i, j, f, c))
                    return true;
            }
        }
    }
    return false;
}

bool reyEnJaqueEn(Pieza t[FILAS][COLUMNAS], Color c) {
    int rf, rc;
    encontrarReyEn(t, c, &rf, &rc);
    Color enemigo = (c == BLANCA) ? NEGRA : BLANCA;
    return casillaAtacadaEn(t, rf, rc, enemigo);
}

bool movimientoPiezaValidoEn(Pieza t[FILAS][COLUMNAS], int f1, int c1, int f2, int c2) {
    if (!dentro(f1, c1) || !dentro(f2, c2)) return false;
    Pieza origen = t[f1][c1];
    Pieza destino = t[f2][c2];
    if (origen.tipo == VACIO) return false;
    if (destino.tipo != VACIO && destino.color == origen.color) return false;

    int df = abs(f2 - f1);
    int dc = abs(c2 - c1);

    switch (origen.tipo) {
        case PEON: {
            int dir = (origen.color == BLANCA) ? -1 : 1;
            int filaInicial = (origen.color == BLANCA) ? 6 : 1;
            if (c1 == c2) {
                if (destino.tipo != VACIO) return false;
                if (f2 == f1 + dir) return true;
                if (f1 == filaInicial && f2 == f1 + 2 * dir &&
                    t[f1 + dir][c1].tipo == VACIO && destino.tipo == VACIO) return true;
                return false;
            } else {
                if (dc == 1 && f2 == f1 + dir && destino.tipo != VACIO &&
                    destino.color != origen.color) return true;
                return false;
            }
        }
        case TORRE:
            if (f1 != f2 && c1 != c2) return false;
            return caminoDespejadoEn(t, f1, c1, f2, c2);
        case CABALLO:
            return (df == 1 && dc == 2) || (df == 2 && dc == 1);
        case ALFIL:
            if (df != dc) return false;
            return caminoDespejadoEn(t, f1, c1, f2, c2);
        case REINA:
            if (f1 != f2 && c1 != c2 && df != dc) return false;
            return caminoDespejadoEn(t, f1, c1, f2, c2);
        case REY:
            if (df <= 1 && dc <= 1) return true;
            return false;
        default:
            return false;
    }
}

bool caminoDespejadoEn(Pieza t[FILAS][COLUMNAS], int f1, int c1, int f2, int c2) {
    int df = (f2 > f1) ? 1 : (f2 < f1) ? -1 : 0;
    int dc = (c2 > c1) ? 1 : (c2 < c1) ? -1 : 0;
    int f = f1 + df, c = c1 + dc;
    while (f != f2 || c != c2) {
        if (t[f][c].tipo != VACIO) return false;
        f += df;
        c += dc;
    }
    return true;
}

bool esMovimientoValidoPieza(int f1, int c1, int f2, int c2) {
    return movimientoPiezaValidoEn(tablero, f1, c1, f2, c2);
}

bool reyEnJaque(void) {
    int rf, rc;
    encontrarReyEn(tablero, turno, &rf, &rc);
    Color enemigo = (turno == BLANCA) ? NEGRA : BLANCA;
    return casillaAtacadaEn(tablero, rf, rc, enemigo);
}

bool reyEnJaqueDespuesDe(int f1, int c1, int f2, int c2) {
    copiarTablero(copiaTablero, tablero);
    aplicarMovimientoEn(f1, c1, f2, c2, copiaTablero);
    Color c = copiaTablero[f2][c2].color;
    return reyEnJaqueEn(copiaTablero, c);
}

bool movimientoEsLegal(int f1, int c1, int f2, int c2) {
    if (!movimientoPiezaValido(f1, c1, f2, c2)) return false;
    return !reyEnJaqueDespuesDe(f1, c1, f2, c2);
}

bool hayMovimientosLegales(Color c) {
    for (int f1 = 0; f1 < FILAS; f1++)
        for (int c1 = 0; c1 < COLUMNAS; c1++)
            if (tablero[f1][c1].tipo != VACIO && tablero[f1][c1].color == c)
                for (int f2 = 0; f2 < FILAS; f2++)
                    for (int c2 = 0; c2 < COLUMNAS; c2++)
                        if (movimientoEsLegal(f1, c1, f2, c2))
                            return true;
    return false;
}

/* ================= Ejecución de turno ================= */

void ejecutarMovimientoReal(int f1, int c1, int f2, int c2) {
    Pieza origen = tablero[f1][c1];
    Pieza destino = tablero[f2][c2];

    tablero[f2][c2] = origen;
    tablero[f1][c1] = (Pieza){ VACIO, NINGUNO, false };
    tablero[f2][c2].seHaMovido = true;

    if (origen.tipo == PEON && c1 != c2 && destino.tipo == VACIO) {
        tablero[f1][c2] = (Pieza){ VACIO, NINGUNO, false };
    }

    if (origen.tipo == PEON && (f2 == 0 || f2 == 7))
        tablero[f2][c2].tipo = REINA;

    if (origen.tipo == REY && abs(c2 - c1) == 2) {
        if (c2 == 6) {
            tablero[f2][5] = tablero[f2][7];
            tablero[f2][7] = (Pieza){ VACIO, NINGUNO, false };
            tablero[f2][5].seHaMovido = true;
        } else if (c2 == 2) {
            tablero[f2][3] = tablero[f2][0];
            tablero[f2][0] = (Pieza){ VACIO, NINGUNO, false };
            tablero[f2][3].seHaMovido = true;
        }
    }

    if (origen.tipo == PEON && abs(f2 - f1) == 2) {
        alFila = (f1 + f2) / 2;
        alCol = c1;
        alColor = origen.color;
    } else {
        alColor = NINGUNO;
    }
}

void verificarEstadoJuego(void) {
    if (reyEnJaque()) {
        if (!hayMovimientosLegales(turno)) {
            juegoEstado = (turno == BLANCA) ? 2 : 1;
            sprintf(mensaje, "¡JAQUE MATE! Gana %s", turno == BLANCA ? "Negras" : "Blancas");
        } else {
            sprintf(mensaje, "¡Jaque a %s!", turno == BLANCA ? "Blancas" : "Negras");
        }
    } else {
        if (!hayMovimientosLegales(turno)) {
            juegoEstado = 3;
            strcpy(mensaje, "¡AHOGADO! Tablas");
        } else {
            sprintf(mensaje, "Turno: %s", turno == BLANCA ? "Blancas" : "Negras");
        }
    }
}

/* ================= Entrada ================= */

void seleccionar(int f, int c) {
    Pieza p = tablero[f][c];

    if (!haySeleccion) {
        if (p.tipo != VACIO && p.color == turno) {
            selFila = f;
            selCol = c;
            haySeleccion = true;
        }
    } else {
        if (f == selFila && c == selCol) {
            haySeleccion = false;
        } else if (p.tipo != VACIO && p.color == turno) {
            selFila = f;
            selCol = c;
        } else {
            if (movimientoEsLegal(selFila, selCol, f, c)) {
                ejecutarMovimientoReal(selFila, selCol, f, c);
                haySeleccion = false;
                turno = (turno == BLANCA) ? NEGRA : BLANCA;
                verificarEstadoJuego();
            } else {
                strcpy(mensaje, "Movimiento invalido");
                haySeleccion = false;
            }
        }
    }
}

void leerEntrada(void) {
    if (!_kbhit()) return;

    int ch = _getch();

    if (ch == 0 || ch == 224) {
        ch = _getch();
        switch (ch) {
            case 72: if (cursorFila > 0) cursorFila--; break;
            case 80: if (cursorFila < 7) cursorFila++; break;
            case 75: if (cursorCol > 0) cursorCol--; break;
            case 77: if (cursorCol < 7) cursorCol++; break;
        }
        return;
    }

    switch (ch) {
        case 'w': case 'W': if (cursorFila > 0) cursorFila--; break;
        case 's': case 'S': if (cursorFila < 7) cursorFila++; break;
        case 'a': case 'A': if (cursorCol > 0) cursorCol--; break;
        case 'd': case 'D': if (cursorCol < 7) cursorCol++; break;
        case 13: case ' ':
            seleccionar(cursorFila, cursorCol);
            break;
        case 'q': case 'Q':
            juegoEstado = 99;
            break;
    }
}

/* ================= Main ================= */

int main(void) {
    hConsola = GetStdHandle(STD_OUTPUT_HANDLE);
    ocultarCursor();

    inicializarTablero();

    while (juegoEstado == 0) {
        dibujar();
        Sleep(50);
        leerEntrada();
    }

    dibujar();
    gotoxy(0, 13);
    setColor(7);
    if (juegoEstado == 1)
        printf("¡GANAN LAS BLANCAS!\n");
    else if (juegoEstado == 2)
        printf("¡GANAN LAS NEGRAS!\n");
    else if (juegoEstado == 3)
        printf("TABLAS\n");
    else
        printf("Juego terminado.\n");

    printf("Presione cualquier tecla para salir...\n");
    _getch();
    return 0;
}
