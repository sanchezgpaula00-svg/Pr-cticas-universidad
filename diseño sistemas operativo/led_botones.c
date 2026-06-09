/*
 * Autor:       Paula Sánchez
 * Descripción: Módulo de kernel Linux para control de LEDs mediante botones
 *              y timer en Raspberry Pi (placa lab. DAC).
 *
 *              Registra un dispositivo misc (/dev/leds) para leer/escribir
 *              el estado de 6 LEDs. El botón 1 (GPIO 2) incrementa el valor
 *              representado en los LEDs; el botón 2 (GPIO 3) lo decrementa.
 *              Usa un timer para rehabilitar las IRQs tras el anti-rebote, y
 *              una variable global irqGlobal para saber qué IRQ reactivar.
 *
 *              GPIOs (BCM): Botones 2/3 · Speaker 4
 *              LEDs: Green 27/22 · Yellow 17/11 · Red 10/9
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
#include <linux/timer.h>
#include <linux/jiffies.h>

/* Declaración adelantada del timer handler */
static void timer_handler(unsigned long dato);
DEFINE_TIMER(mytimer, timer_handler, 0, 0);

#define DRIVER_AUTHOR "Daniela"
#define DRIVER_DESC   "Leer/escribir LEDs a través de un dispositivo. " \
                      "Botón 1 incrementa el valor; botón 2 lo decrementa."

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
/* Variables de interrupción                                                 */
/****************************************************************************/

static short int irq_BUTTON1 = 0;
static short int irq_BUTTON2 = 0;
static int irqGlobal = 0;   /* IRQ que disparó la última interrupción */
static unsigned long ticks_unsegundo;

#define GPIO_BUTTON1_DESC        "Boton 1"
#define GPIO_BUTTON1_DEVICE_DESC "Placa lab. DAC"
#define GPIO_BUTTON2_DESC        "Boton 2"
#define GPIO_BUTTON2_DEVICE_DESC "Placa lab. DAC"


/****************************************************************************/
/* LEDs: lectura/escritura mediante la API GPIO del kernel                  */
/****************************************************************************/

static void byte2leds(char ch)
{
    int i;
    int val = (int) ch;

    for (i = 0; i < 6; i++)
        gpio_set_value(LED_GPIOS[i], (val >> i) & 1);
}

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


/****************************************************************************/
/* Operaciones del dispositivo /dev/leds                                    */
/****************************************************************************/

static ssize_t leds_write(struct file *file, const char __user *buf,
                          size_t count, loff_t *ppos)
{
    char ch;

    if (copy_from_user(&ch, buf, 1))
        return -EFAULT;

    printk(KERN_INFO " (write) valor recibido: %d\n", (int) ch);
    byte2leds(ch);

    return 1;
}

static ssize_t leds_read(struct file *file, char __user *buf,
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
    .write = leds_write,
    .read  = leds_read,
};

static struct miscdevice leds_miscdev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "leds",
    .fops  = &leds_fops,
    .mode  = S_IRUGO | S_IWUGO,
};


/****************************************************************************/
/* Timer handler: rehabilita la IRQ que disparó el último evento            */
/****************************************************************************/

static void timer_handler(unsigned long dato)
{
    enable_irq(irqGlobal);
}


/****************************************************************************/
/* IRQ handlers                                                              */
/****************************************************************************/

/*
 * Botón 1: incrementa el valor de los LEDs.
 * Deshabilita su propia IRQ y programa el timer para rehabilitarla (~25ms).
 * Nota: due to switch bouncing, este handler puede dispararse varias veces
 * por pulsación; el timer actúa como anti-rebote por software.
 */
static irqreturn_t r_irq_handler1(int irq, void *dev_id, struct pt_regs *regs)
{
    int ch;

    disable_irq_nosync(irq);
    irqGlobal = irq;
    mod_timer(&mytimer, jiffies + msecs_to_jiffies(25));

    ch = (int) leds2byte();
    ch++;
    if (ch > 63) ch = 0;
    byte2leds((char) ch);

    return IRQ_HANDLED;
}

/*
 * Botón 2: decrementa el valor de los LEDs.
 * Misma lógica de anti-rebote que r_irq_handler1.
 */
static irqreturn_t r_irq_handler2(int irq, void *dev_id, struct pt_regs *regs)
{
    int ch;

    disable_irq_nosync(irq);
    irqGlobal = irq;
    mod_timer(&mytimer, jiffies + msecs_to_jiffies(25));

    ch = (int) leds2byte();
    if (ch > 0) ch--;
    byte2leds((char) ch);

    return IRQ_HANDLED;
}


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
/* Configuración de GPIOs de los LEDs                                       */
/****************************************************************************/

static int r_GPIO_config(void)
{
    int i, res = 0;

    for (i = 0; i < 6; i++) {
        if ((res = gpio_request_one(LED_GPIOS[i], GPIOF_INIT_LOW, led_desc[i]))) {
            printk(KERN_ERR "GPIO request failure: LED GPIO %d %s\n",
                   LED_GPIOS[i], led_desc[i]);
            return res;
        }
        gpio_direction_output(LED_GPIOS[i], 0);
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

    if (irq_BUTTON1)
        free_irq(irq_BUTTON1, GPIO_BUTTON1_DEVICE_DESC);
    gpio_free(GPIO_BUTTON1);

    if (irq_BUTTON2)
        free_irq(irq_BUTTON2, GPIO_BUTTON2_DEVICE_DESC);
    gpio_free(GPIO_BUTTON2);

    del_timer(&mytimer);

    printk(KERN_NOTICE "Bye, exiting %s module!\n", KBUILD_MODNAME);
}


/****************************************************************************/
/* Inicialización del módulo                                                 */
/****************************************************************************/

static int r_init(void)
{
    int res = 0;

    ticks_unsegundo = msecs_to_jiffies(1000);

    printk(KERN_NOTICE "Hello, loading %s module! ticks/s: %u\n",
           KBUILD_MODNAME, (unsigned) ticks_unsegundo);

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

    /* --- Botón 1 --- */
    if ((res = gpio_request(GPIO_BUTTON1, GPIO_BUTTON1_DESC))) {
        printk(KERN_ERR "GPIO request failure: %s\n", GPIO_BUTTON1_DESC);
        r_cleanup();
        return res;
    }

    if ((irq_BUTTON1 = gpio_to_irq(GPIO_BUTTON1)) < 0) {
        printk(KERN_ERR "GPIO to IRQ mapping failure: %s\n", GPIO_BUTTON1_DESC);
        r_cleanup();
        return irq_BUTTON1;
    }

    printk(KERN_NOTICE " Mapped int %d for button1 in gpio %d\n",
           irq_BUTTON1, GPIO_BUTTON1);

    if ((res = request_irq(irq_BUTTON1,
                           (irq_handler_t) r_irq_handler1,
                           IRQF_TRIGGER_FALLING,
                           GPIO_BUTTON1_DESC,
                           GPIO_BUTTON1_DEVICE_DESC))) {
        printk(KERN_ERR "IRQ request failure (button1)\n");
        r_cleanup();
        return res;
    }

    /* --- Botón 2 --- */
    if ((res = gpio_request(GPIO_BUTTON2, GPIO_BUTTON2_DESC))) {
        printk(KERN_ERR "GPIO request failure: %s\n", GPIO_BUTTON2_DESC);
        r_cleanup();
        return res;
    }

    if ((irq_BUTTON2 = gpio_to_irq(GPIO_BUTTON2)) < 0) {
        printk(KERN_ERR "GPIO to IRQ mapping failure: %s\n", GPIO_BUTTON2_DESC);
        r_cleanup();
        return irq_BUTTON2;  /* CORREGIDO: el original devolvía irq_BUTTON1 */
    }

    printk(KERN_NOTICE " Mapped int %d for button2 in gpio %d\n",
           irq_BUTTON2, GPIO_BUTTON2);

    if ((res = request_irq(irq_BUTTON2,
                           (irq_handler_t) r_irq_handler2,
                           IRQF_TRIGGER_FALLING,
                           GPIO_BUTTON2_DESC,
                           GPIO_BUTTON2_DEVICE_DESC))) {
        printk(KERN_ERR "IRQ request failure (button2)\n");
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
