#include<stdlib.h>
#include<stdio.h>
#include<stdbool.h>
#include<string.h>


unsigned long long binario_a_decimal(char *cadenaBinaria, int longitud) {
	unsigned long long decimal = 0;
	int potencia = 1;
	char caracterActual;
	int i;
	for (i = longitud; i >= 0; i--) {
		caracterActual = cadenaBinaria[i];
		if (caracterActual == '1') {
			decimal += potencia;
		}
		potencia = potencia * 2;
	}
	return decimal;
}

void decimal_a_binario(unsigned long long decimal) {
	int x, i;
	unsigned long long binario[8];
	binario[0] = 0;

	for (i = 0; i < 8; i++) {
		binario[i] = decimal % 2;
		decimal = decimal / 2;
		if (decimal == 0) {
			break;
		}
	}
	for (x = i; x >= 0; x--) {
		printf("%lld", binario[x]);

	}

}

int main() {
	setvbuf(stdout, NULL, _IONBF, 0);	//Para que el scanf() no de problemas

	char datobinario1[50], datobinario2[50];
	unsigned int d1, d2, resultado;
	int opcion, formato;
	char simbolo;
	unsigned long long r1, r2, res;

	printf(
			"Seleccione el formato para empezar: \n   	Binario->0  \n		  Hexadecimal->1\n");
	scanf("%d", &formato);
	while (formato != 0 && formato != 1) {
		printf(
				"Error: formato no valido. Intentelo de nuevo: \n   	Binario->0  \n		  Hexadecimal->1\n");
		scanf("%d", &formato);

	}

	while (true) {
		printf("--------MENU CALCULADORA--------\n\n");
		printf("0.-Salir\n");
		printf("1.-OR Logico\n");
		printf("2.-AND Logico\n");
		printf("3.-XOR Logico\n");
		printf("4.-<< (desplazamiento a la izquierda)\n");
		printf("5.->> (desplazamiento a la derecha)\n");
		printf("6.-Cambio de formato (0->Binario, 1-> Hexadecimal\n");
		printf("7.-Habilitar memoria\n");
		printf("8.-Deshabilitar memoria\n");
		printf("9.-Borrar memoria\n");
		printf("10.-Mostar contenido de la memoria\n");

		//El programa muestra las opciones que presenta la calculadora simple
		//*La opcion 6: al seleccionar un formato, todos los operandos se interpretan en ese nuevo formato, al igual que los resultados

		//Las opciones 7,8,9 y 10 no estan implementadas

		fflush(stdin);
		scanf("%d", &opcion);

		switch (opcion) {
		case 0:  //Salir
			fflush(stdin);
			char s;
			printf("¿Esta seguro de que desea salir? Introduzca s/n: ");
			do {
				scanf("%c", &s);
				if (s == 's' || s == 'S') {
					return 0;
				} else {
					break;
				}
			} while (s != 's' && s != 'S' && s != 'n' && s != 'N');

			break;

		case 1:
			//OR Logico
			printf("Introduce la operacion OR(|): \n");
			if (formato == 0) {
				scanf("%s %c %s", &datobinario1, &simbolo, &datobinario2);
				r1 = binario_a_decimal(datobinario1, strlen(datobinario1));
				r2 = binario_a_decimal(datobinario2, strlen(datobinario2));

				res = r1 | r2;
				printf("Resultado (en binario): ");
				decimal_a_binario(res);
				printf("\n\n");

			} else if (formato == 1) {
				scanf("%x %c %x", &d1, &simbolo, &d2);
				resultado = d1 | d2;
				printf("Resultado (en hexadecimal): %x\n", resultado);
				printf("\n\n");
			}
			break;


		case 2:
			//And logico
			printf("Introduce la operacion AND(&): \n");
			if (formato == 0) {
				scanf("%s %c %s", &datobinario1, &simbolo, &datobinario2);
				r1 = binario_a_decimal(datobinario1, strlen(datobinario1));
				r2 = binario_a_decimal(datobinario2, strlen(datobinario2));

				res = r1 & r2;
				printf("Resultado (en binario): ");
				decimal_a_binario(res);
				printf("\n\n");

			} else if (formato == 1) {
				scanf("%x %c %x", &d1, &simbolo, &d2);
				resultado = d1 & d2;
				printf("Resultado (en hexadecimal): %x\n", resultado);
				printf("\n\n");
			}
			break;
		case 3://XOR logico
			printf("Introduce la operacion OR(|): \n");
			if (formato == 0) {
				scanf("%s %c %s", &datobinario1, &simbolo, &datobinario2);
				r1 = binario_a_decimal(datobinario1, strlen(datobinario1));
				r2 = binario_a_decimal(datobinario2, strlen(datobinario2));

				res = r1 ^ r2;
				printf("Resultado (en binario): ");
				decimal_a_binario(res);
				printf("\n\n");

			} else if (formato == 1) {
				scanf("%x %c %x", &d1, &simbolo, &d2);
				resultado = d1 ^ d2;
				printf("Resultado (en hexadecimal): %x\n", resultado);
				printf("\n\n");
			}
			break;
		case 4://desplazamiento izquierda <<
			printf("Introduce la operacion OR(|): \n");
			if (formato == 0) {
				scanf("%s %c %s", &datobinario1, &simbolo, &datobinario2);
				r1 = binario_a_decimal(datobinario1, strlen(datobinario1));
				r2 = binario_a_decimal(datobinario2, strlen(datobinario2));

				res = r1 << r2;
				printf("Resultado (en binario): ");
				decimal_a_binario(res);
				printf("\n\n");

			} else if (formato == 1) {
				scanf("%x %c %x", &d1, &simbolo, &d2);
				resultado = d1 << d2;
				printf("Resultado (en hexadecimal): %x\n", resultado);
				printf("\n\n");
			}
			break;
		case 5:
			//desplazamiento derecha >>
			printf("Introduce la operacion OR(|): \n");
			if (formato == 0) {
				scanf("%s %c %s", &datobinario1, &simbolo, &datobinario2);
				r1 = binario_a_decimal(datobinario1, strlen(datobinario1));
				r2 = binario_a_decimal(datobinario2, strlen(datobinario2));

				res = r1 >> r2;
				printf("Resultado (en binario): ");
				decimal_a_binario(res);
				printf("\n\n");

			} else if (formato == 1) {
				scanf("%x %c %x", &d1, &simbolo, &d2);
				resultado = d1 >> d2;
				printf("Resultado (en hexadecimal): %x\n", resultado);
				printf("\n\n");
			}
			break;
		case 6:
			//cambio de formato
			printf(
					"Seleccione el nuevo formato\n   	Binario->0  \n		  Hexadecimal->1\n");
			scanf("%d", &formato);
			break;
		case 7:
			//Habilitar memoria
			break;
		case 8:
			//Deshabilitar memoria
			break;
		case 9:
			//Borrar memoria
			break;
		case 10:
			//Mostrar memoria
			break;
		default:
			printf("Fallo de elección\n");
			break;
		}
	}
}
