/*
 * Autor:       Paula Sánchez
 * Descripción: Programa de prueba de sonido para el dispositivo /dev/speaker
 *              en Raspberry Pi. Escribe directamente sobre el device driver del
 *              altavoz para generar tonos a distintas frecuencias mediante
 *              modulación manual de la señal (toneManual). Reproduce la primera
 *              sección del tema principal de Star Wars como demostración.
 *
 * Compilar:    gcc prueba_speaker.c -o prueba -lwiringPi
 *
 * Asignatura: Diseño de Sistemas Operativos
 * Universidad de Málaga - ETSI Informática
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <fcntl.h>
#include <wiringPi.h>

#define DEVICE     "/dev/speaker"
#define LOW_LEVEL  '0'
#define HIGH_LEVEL '1'

int fd_speaker;

/* Frecuencias de las notas musicales (Hz) */
const int c    = 261;
const int d    = 294;
const int e    = 329;
const int f    = 349;
const int g    = 391;
const int gS   = 415;
const int a    = 440;
const int aS   = 455;
const int b    = 466;
const int cH   = 523;
const int cSH  = 554;
const int dH   = 587;
const int dSH  = 622;
const int eH   = 659;
const int fH   = 698;
const int fSH  = 740;
const int gH   = 784;
const int gSH  = 830;
const int aH   = 880;


/*
 * Escribe el estado (HIGH/LOW) en el device del altavoz.
 */
void escribe_altavoz(int state)
{
    char c = state ? HIGH_LEVEL : LOW_LEVEL;
    write(fd_speaker, &c, 1);
}

/*
 * Genera un tono a la frecuencia indicada (Hz) durante 'duration' milisegundos,
 * modulando manualmente la señal cuadrada.
 * Nota: los 50 µs descontados compensan el tiempo del resto del cuerpo del bucle.
 */
void toneManual(int frequency, int duration)
{
    unsigned long period = 1000000 / frequency;
    unsigned long length;
    int state = 0;

    for (length = 0; length < (unsigned long) duration * 1000; length += period) {
        state = !state;
        escribe_altavoz(state);
        delayMicroseconds(period - 50);
    }
}

/*
 * Reproduce una nota durante 'duration' ms y añade una pausa corta al final.
 */
void beep(int note, int duration)
{
    toneManual(note, duration);
    delay(20);
}

/*
 * Primera sección musical (tema principal de Star Wars).
 */
void firstSection(void)
{
    beep(a,  500);
    beep(a,  500);
    beep(a,  500);
    beep(f,  350);
    beep(cH, 150);
    beep(a,  500);
    beep(f,  350);
    beep(cH, 150);
    beep(a,  650);
    delay(500);

    beep(eH, 500);
    beep(eH, 500);
    beep(eH, 500);
    beep(fH, 350);
    beep(cH, 150);
    beep(gS, 500);
    beep(f,  350);
    beep(cH, 150);
    beep(a,  650);
    delay(500);
}


/****************************************************************************/
/* Main                                                                      */
/****************************************************************************/

int main(int argc, char **argv)
{
    printf("\n");
    printf("Raspberry Pi - prueba de música en /dev/speaker\n");
    printf("================================================\n\n");

    /* Si se pasa cualquier argumento, se eleva la prioridad de planificación
     * a tiempo real (SCHED_FIFO) para mejorar la precisión del timing. */
    if (argc > 1) {
        struct sched_param sp;
        sp.sched_priority = 85;
        pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp);
    }

    printf("Abriendo device %s\n", DEVICE);
    fd_speaker = open(DEVICE, O_WRONLY);
    if (fd_speaker < 0) {
        printf("ERROR al abrir el device...\n");
        exit(-1);
    }

    firstSection();

    exit(0);
}
