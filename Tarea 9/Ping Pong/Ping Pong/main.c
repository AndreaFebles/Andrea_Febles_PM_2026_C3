/*
 * Ping Pong en C puro - TUI para Windows (sin librerías externas)
 * Compila con Code::Blocks + MinGW (GCC) sin instalar nada extra.
 * Requiere solo: windows.h y conio.h (ya incluidos en MinGW).
 *
 * Controles:
 *   Jugador 1: W / S
 *   Jugador 2: O / L
 *   Salir: Q
 *   Reiniciar (tras ganar): R
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>
#include <conio.h>

#define ANCHO  60
#define ALTO   20
#define ALTO_PALA 4
#define PUNTAJE_GANAR 5

typedef struct {
    int x, y, w, h, score;
} Pala;

typedef struct {
    int x, y, vx, vy;
} Pelota;

Pala j1, j2;
Pelota pelota;
int game_over = 0;
int ganador = 0;

HANDLE hConsola;

void gotoxy(int x, int y) {
    COORD c = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(hConsola, c);
}

void ocultar_cursor(void) {
    CONSOLE_CURSOR_INFO cci;
    cci.dwSize = 100;
    cci.bVisible = FALSE;
    SetConsoleCursorInfo(hConsola, &cci);
}

void color(int c) {
    SetConsoleTextAttribute(hConsola, c);
}

void inicializar(void) {
    hConsola = GetStdHandle(STD_OUTPUT_HANDLE);
    ocultar_cursor();
    system("cls");

    j1.x = 2;
    j1.y = ALTO / 2 - ALTO_PALA / 2;
    j1.w = 1;
    j1.h = ALTO_PALA;
    j1.score = 0;

    j2.x = ANCHO - 3;
    j2.y = ALTO / 2 - ALTO_PALA / 2;
    j2.w = 1;
    j2.h = ALTO_PALA;
    j2.score = 0;

    srand((unsigned int)time(NULL));
    pelota.x = ANCHO / 2;
    pelota.y = ALTO / 2;
    pelota.vx = (rand() % 2) ? 1 : -1;
    pelota.vy = (rand() % 3) - 1;
    if (pelota.vy == 0) pelota.vy = 1;
}

void reset_pelota(void) {
    pelota.x = ANCHO / 2;
    pelota.y = ALTO / 2;
    pelota.vx = (rand() % 2) ? 1 : -1;
    pelota.vy = (rand() % 3) - 1;
    if (pelota.vy == 0) pelota.vy = 1;
}

void entrada(void) {
    if (_kbhit()) {
        char tecla = _getch();
        switch (tecla) {
            case 'w': case 'W':
                if (j1.y > 1) j1.y--;
                break;
            case 's': case 'S':
                if (j1.y + j1.h < ALTO - 1) j1.y++;
                break;
            case 'o': case 'O':
                if (j2.y > 1) j2.y--;
                break;
            case 'l': case 'L':
                if (j2.y + j2.h < ALTO - 1) j2.y++;
                break;
            case 'q': case 'Q':
                game_over = 1;
                break;
            case 'r': case 'R':
                if (ganador) {
                    j1.score = 0;
                    j2.score = 0;
                    ganador = 0;
                    reset_pelota();
                }
                break;
        }
    }
}

void actualizar(void) {
    if (ganador) return;

    pelota.x += pelota.vx;
    pelota.y += pelota.vy;

    /* Rebote techo / suelo */
    if (pelota.y <= 1) {
        pelota.y = 2;
        pelota.vy = -pelota.vy;
    } else if (pelota.y >= ALTO - 2) {
        pelota.y = ALTO - 3;
        pelota.vy = -pelota.vy;
    }

    /* Colisión pala jugador 1 */
    if (pelota.x == j1.x + 1 &&
        pelota.y >= j1.y && pelota.y < j1.y + j1.h) {
        pelota.vx = -pelota.vx;
        pelota.x = j1.x + 2;
        int rel = pelota.y - j1.y;
        if (rel < j1.h / 2) pelota.vy = -1;
        else if (rel > j1.h / 2) pelota.vy = 1;
        else pelota.vy = 0;
    }

    /* Colisión pala jugador 2 */
    if (pelota.x == j2.x - 1 &&
        pelota.y >= j2.y && pelota.y < j2.y + j2.h) {
        pelota.vx = -pelota.vx;
        pelota.x = j2.x - 2;
        int rel = pelota.y - j2.y;
        if (rel < j2.h / 2) pelota.vy = -1;
        else if (rel > j2.h / 2) pelota.vy = 1;
        else pelota.vy = 0;
    }

    /* Goles */
    if (pelota.x <= 1) {
        j2.score++;
        if (j2.score >= PUNTAJE_GANAR) ganador = 2;
        else reset_pelota();
    } else if (pelota.x >= ANCHO - 2) {
        j1.score++;
        if (j1.score >= PUNTAJE_GANAR) ganador = 1;
        else reset_pelota();
    }
}

void dibujar(void) {
    system("cls");

    color(7); /* blanco */
    for (int x = 0; x < ANCHO; x++) {
        gotoxy(x, 0); putchar('#');
        gotoxy(x, ALTO - 1); putchar('#');
    }
    for (int y = 0; y < ALTO; y++) {
        gotoxy(0, y); putchar('#');
        gotoxy(ANCHO - 1, y); putchar('#');
    }

    /* Línea central */
    for (int y = 1; y < ALTO - 1; y += 2) {
        gotoxy(ANCHO / 2, y); putchar(':');
    }

    /* Paletas */
    color(3); /* cyan */
    for (int i = 0; i < j1.h; i++) {
        gotoxy(j1.x, j1.y + i); putchar('|');
    }
    for (int i = 0; i < j2.h; i++) {
        gotoxy(j2.x, j2.y + i); putchar('|');
    }

    /* Pelota */
    color(5 | FOREGROUND_INTENSITY); /* magenta brillante */
    gotoxy(pelota.x, pelota.y); putchar('O');

    /* Puntuación */
    color(7);
    gotoxy(ANCHO / 2 - 3, ALTO / 2 - 2); printf("%d", j1.score);
    gotoxy(ANCHO / 2 + 2, ALTO / 2 - 2); printf("%d", j2.score);

    /* Instrucciones */
    gotoxy(0, ALTO + 1); printf("J1: W/S  |  J2: O/L  |  Salir: Q");

    /* Pantalla de ganador */
    if (ganador) {
        color(7 | FOREGROUND_INTENSITY);
        gotoxy(ANCHO / 2 - 7, ALTO / 2); printf("¡GANADOR: JUGADOR %d!", ganador);
        gotoxy(ANCHO / 2 - 9, ALTO / 2 + 1); printf("Presiona R para reiniciar");
    }

    gotoxy(0, ALTO + 3);
}

int main(void) {
    inicializar();
    while (!game_over) {
        entrada();
        actualizar();
        dibujar();

    Sleep(60);
    }

    system("cls");
    printf("Gracias por jugar.\n");
    return 0;
}
