/*
 * Autor:       Paula Sánchez
 * Descripción: Módulo de kernel Linux para el control del altavoz y LEDs
 *              en la placa de laboratorio DAC con Raspberry Pi.
 *
 *              Registra un dispositivo misc (/dev/speaker) que permite desde
 *              espacio de usuario:
 *                - WRITE: recibe un byte, actualiza el estado de los 6 LEDs
 *                         (verde x2, amarillo x2, rojo x2) mediante byte2leds(),
 *                         y activa o desactiva el altavoz según el carácter
 *                         recibido ('0' = silencio, cualquier otro = sonido).
 *                - READ:  lee el estado actual de los 6 LEDs y lo devuelve
 *                         como un byte codificado con leds2byte().
 *
 *              GPIOs utilizados (numeración BCM):
 *                Botones:  2, 3  | Speaker: 4
 *                LEDs:     Green 27/22 · Yellow 17/11 · Red 10/9
 *
 * Asignatura: Diseño de Sistemas Operativos
 * Universidad de Málaga - ETSI Informática
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/miscdevice.h>   /* misc device */
#include <linux/fs.h>           /* file operations */
#include <linux/uaccess.h>      /* copy_to_user / copy_from_user */
#include <linux/wait.h>         /* wait_queue */
#include <linux/sched.h>        /* TASK_INTERRUPTIBLE */
#include <linux/delay.h>        /* udelay */
#include <linux/interrupt.h>
#include <linux/gpio.h>

#define DRIVER_AUTHOR "Andres Rodriguez - DAC"
#define DRIVER_DESC   "Ejemplo Driver para placa lab. DAC Rpi"

/* GPIOs (numeración BCM de Raspberry Pi) */
#define GPIO_BUTTON1  2
#define GPIO_BUTTON2  3
#define GPIO_SPEAKER  4
#define GPIO_GREEN1   27
#define GPIO_GREEN2   22
#define GPIO_YELLOW1  17
#define GPIO_YELLOW2  11
#define GPIO_RED1     10
#define GPIO_RED2      9

/* Array de GPIOs de los LEDs y sus descripciones */
static int LED_GPIOS[] = {
    GPIO_GREEN1, GPIO_GREEN2,
    GPIO_YELLOW1, GPIO_YELLOW2,
    GPIO_RED1, GPIO_RED2
};

static char *led_desc[] = {
    "GPIO_GREEN1",  "GPIO_GREEN2",
    "GPIO_YELLOW1", "GPIO_YELLOW2",
    "GPIO_RED1",    "GPIO_RED2"
};


/****************************************************************************/
/* Lectura/escritura de LEDs mediante la API GPIO del kernel                */
/****************************************************************************/

/*
 * Lee el estado actual de los 6 LEDs y lo empaqueta en un byte.
 * Bit i = estado del LED_GPIOS[i].
 */
static char leds2byte(void)
{
    char ch = 0;
    int i;

    for (i = 0; i < 6; i++) {
        int val = gpio_get_value(LED_GPIOS[i]);
        ch |= (val << i);
    }

    return ch;
}

/*
 * Desempaqueta un byte y establece el estado de cada LED.
 * Bit i → LED_GPIOS[i].
 */
static void byte2leds(char ch)
{
    int i;
    int val = (int) ch;

    for (i = 0; i < 6; i++)
        gpio_set_value(LED_GPIOS[i], (val >> i) & 1);
}


/****************************************************************************/
/* Operaciones del dispositivo /dev/speaker                                  */
/****************************************************************************/

/*
 * WRITE: recibe 1 byte desde espacio de usuario.
 *   - Actualiza los LEDs con ese byte.
 *   - '0' → apaga el altavoz; cualquier otro valor → enciende el altavoz.
 */
static ssize_t speaker_write(struct file *file, const char __user *buf,
                             size_t count, loff_t *ppos)
{
    char ch;

    if (copy_from_user(&ch, buf, 1))
        return -EFAULT;

    printk(KERN_INFO " (write) valor recibido: %d\n", (int) ch);

    byte2leds(ch);

    gpio_set_value(GPIO_SPEAKER, (ch == '0') ? 0 : 1);

    return 1;
}

/*
 * READ: devuelve 1 byte con el estado actual de los 6 LEDs codificado.
 */
static ssize_t speaker_read(struct file *file, char __user *buf,
                            size_t count, loff_t *ppos)
{
    char ch;

    if (*ppos == 0)
        *ppos += 1;
    else
        return 0;

    ch = leds2byte();

    printk(KERN_INFO " (read) valor entregado: %d\n", (int) ch);

    if (copy_to_user(buf, &ch, 1))
        return -EFAULT;

    return 1;
}

static const struct file_operations leds_fops = {
    .owner = THIS_MODULE,
    .write = speaker_write,
    .read  = speaker_read,
};


/****************************************************************************/
/* Estructura del dispositivo misc                                           */
/****************************************************************************/

static struct miscdevice leds_miscdev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "speaker",
    .fops  = &leds_fops,
    .mode  = S_IRUGO | S_IWUGO,
};


/****************************************************************************/
/* Registro del dispositivo                                                  */
/****************************************************************************/

static int r_dev_config(void)
{
    int ret = 0;

    ret = misc_register(&leds_miscdev);
    if (ret < 0)
        printk(KERN_ERR "misc_register failed\n");
    else
        printk(KERN_NOTICE "misc_register OK... leds_miscdev.minor=%d\n",
               leds_miscdev.minor);

    return ret;
}


/****************************************************************************/
/* Configuración de GPIOs                                                    */
/****************************************************************************/

static int r_GPIO_config(void)
{
    int i, res = 0;

    /* Inicializamos los 6 GPIOs de los LEDs como salida a nivel bajo */
    for (i = 0; i < 6; i++) {
        if ((res = gpio_request_one(LED_GPIOS[i], GPIOF_INIT_LOW, led_desc[i]))) {
            printk(KERN_ERR "GPIO request failure: LED GPIO %d %s\n",
                   LED_GPIOS[i], led_desc[i]);
            return res;
        }
    }

    /* Inicializamos el GPIO del altavoz como salida a nivel bajo */
    if ((res = gpio_request_one(GPIO_SPEAKER, GPIOF_INIT_LOW, "gpio_speaker"))) {
        printk(KERN_ERR "GPIO request failure: GPIO_SPEAKER\n");
        return res;
    }

    return res;
}


/****************************************************************************/
/* Limpieza del módulo                                                       */
/****************************************************************************/

static void r_cleanup(void)
{
    int i;

    printk(KERN_NOTICE "%s module cleaning up...\n", KBUILD_MODNAME);

    if (leds_miscdev.this_device)
        misc_deregister(&leds_miscdev);

    for (i = 0; i < 6; i++)
        gpio_free(LED_GPIOS[i]);

    gpio_free(GPIO_SPEAKER);

    printk(KERN_NOTICE "Done. Bye from %s module\n", KBUILD_MODNAME);
}


/****************************************************************************/
/* Inicialización del módulo                                                 */
/****************************************************************************/

static int r_init(void)
{
    int res = 0;

    printk(KERN_NOTICE "Hello, loading %s module!\n", KBUILD_MODNAME);

    printk(KERN_NOTICE "%s - devices config...\n", KBUILD_MODNAME);
    if ((res = r_dev_config())) {
        r_cleanup();
        return res;
    }

    printk(KERN_NOTICE "%s - GPIO config...\n", KBUILD_MODNAME);
    if ((res = r_GPIO_config())) {
        r_cleanup();
        return res;
    }

    return res;
}

module_init(r_init);
module_exit(r_cleanup);


/****************************************************************************/
/* Licencia y metadatos del módulo                                           */
/****************************************************************************/

MODULE_LICENSE("GPL");
MODULE_AUTHOR(DRIVER_AUTHOR);
MODULE_DESCRIPTION(DRIVER_DESC);
