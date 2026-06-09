/*
 * Autor:       Paula Sánchez
 * Descripción: Módulo de kernel Linux para gestión de dos botones físicos
 *              mediante interrupciones GPIO en Raspberry Pi (BCM GPIO 2 y 3).
 *
 *              Registra un dispositivo misc (/dev/bloqueo) que bloquea al
 *              proceso lector hasta que se pulse cualquiera de los dos botones.
 *              Cada pulsación queda registrada en el array 'p[]' con un contador
 *              'cont'. Al desbloquearse, b_read imprime el historial de pulsaciones
 *              y devuelve "OK\n" al espacio de usuario.
 *              El acceso concurrente a la variable de condición está protegido
 *              por un semáforo binario.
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

#define DRIVER_AUTHOR "Aram Oganesyan - DAC"
#define DRIVER_DESC   "Ejemplo uso cola de bloqueo"

/* GPIOs de los botones (numeración BCM de Raspberry Pi) */
#define GPIO_BUTTON1 2
#define GPIO_BUTTON2 3

/* Cola de espera para bloqueo de procesos */
DECLARE_WAIT_QUEUE_HEAD(espera);

/* Semáforo para proteger el acceso a la variable de condición */
DEFINE_SEMAPHORE(semaforo);  /* inicializado a 1 (abierto) */

/* Condición de bloqueo: 1 = bloqueado, 0 = libre */
int bloqueo = 1;


/****************************************************************************/
/* Variables de interrupción                                                 */
/****************************************************************************/

static short int irq_BUTTON1 = 0;
static short int irq_BUTTON2 = 0;

/* Textos visibles en /proc/interrupts */
#define GPIO_BUTTON1_DESC        "Boton 1"
#define GPIO_BUTTON1_DEVICE_DESC "Placa lab. DAC"
#define GPIO_BUTTON2_DESC        "Boton 2"
#define GPIO_BUTTON2_DEVICE_DESC "Placa lab. DAC"

/* Historial de pulsaciones */
int p[20];
int cont = 0;


/****************************************************************************/
/* Manejadores de interrupción                                               */
/****************************************************************************/

/*
 * Nota: en código de producción estas operaciones deberían moverse
 * a un tasklet para no bloquear el contexto de interrupción.
 */

static irqreturn_t r_irq_handler1(int irq, void *dev_id, struct pt_regs *regs)
{
    down(&semaforo);
    bloqueo = 0;
    up(&semaforo);

    printk(KERN_INFO " (interrupcion boton1) despierta procesos\n");
    wake_up(&espera);

    p[cont] = 1;
    cont++;

    return IRQ_HANDLED;
}

static irqreturn_t r_irq_handler2(int irq, void *dev_id, struct pt_regs *regs)
{
    down(&semaforo);
    bloqueo = 0;
    up(&semaforo);

    printk(KERN_INFO " (interrupcion boton2) despierta procesos\n");
    wake_up(&espera);

    p[cont] = 2;
    cont++;

    return IRQ_HANDLED;
}


/****************************************************************************/
/* Configuración de interrupciones de ambos botones                         */
/****************************************************************************/

static int r_int_config(void)
{
    int res = 0;

    /* --- Botón 1 --- */
    if ((res = gpio_request(GPIO_BUTTON1, GPIO_BUTTON1_DESC))) {
        printk(KERN_ERR "GPIO request failure: %s\n", GPIO_BUTTON1_DESC);
        return res;
    }

    if ((res = gpio_set_debounce(GPIO_BUTTON1, 200))) {
        printk(KERN_ERR "GPIO set_debounce failure: %s, error: %d\n",
               GPIO_BUTTON1_DESC, res);
        printk(KERN_ERR "errno: 524 => ENOTSUPP, Operation is not supported\n");
    }

    if ((irq_BUTTON1 = gpio_to_irq(GPIO_BUTTON1)) < 0) {
        printk(KERN_ERR "GPIO to IRQ mapping failure: %s\n", GPIO_BUTTON1_DESC);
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
        return res;
    }

    /* --- Botón 2 --- */
    if ((res = gpio_request(GPIO_BUTTON2, GPIO_BUTTON2_DESC))) {
        printk(KERN_ERR "GPIO request failure: %s\n", GPIO_BUTTON2_DESC);
        return res;
    }

    if ((res = gpio_set_debounce(GPIO_BUTTON2, 200))) {
        printk(KERN_ERR "GPIO set_debounce failure: %s, error: %d\n",
               GPIO_BUTTON2_DESC, res);
        printk(KERN_ERR "errno: 524 => ENOTSUPP, Operation is not supported\n");
    }

    if ((irq_BUTTON2 = gpio_to_irq(GPIO_BUTTON2)) < 0) {
        printk(KERN_ERR "GPIO to IRQ mapping failure: %s\n", GPIO_BUTTON2_DESC);
        return irq_BUTTON2;
    }

    printk(KERN_NOTICE " Mapped int %d for button2 in gpio %d\n",
           irq_BUTTON2, GPIO_BUTTON2);

    if ((res = request_irq(irq_BUTTON2,
                           (irq_handler_t) r_irq_handler2,
                           IRQF_TRIGGER_FALLING,
                           GPIO_BUTTON2_DESC,
                           GPIO_BUTTON2_DEVICE_DESC))) {
        printk(KERN_ERR "IRQ request failure (button2)\n");
        return res;
    }

    return res;
}


/****************************************************************************/
/* Operaciones del dispositivo de caracteres                                 */
/****************************************************************************/

static ssize_t b_read(struct file *file, char __user *buf,
                      size_t count, loff_t *ppos)
{
    char *respuesta = "OK\n";
    int len, i;

    len = (count < 3) ? count : 3;

    if (*ppos == 0)
        *ppos += len;
    else
        return 0;

    /* Adquirimos el semáforo para leer la variable de condición */
    if (down_interruptible(&semaforo))
        return -ERESTARTSYS;

    /* Bucle de bloqueo: esperamos hasta que algún botón cambie bloqueo a 0 */
    while (bloqueo) {
        up(&semaforo);

        printk(KERN_INFO " (read) comienza bloqueo\n");

        if (wait_event_interruptible(espera, !bloqueo))
            return -ERESTARTSYS;

        if (down_interruptible(&semaforo))
            return -ERESTARTSYS;
    }

    printk(KERN_INFO " (read) fin bloqueo\n");

    bloqueo = 1;  /* restablecemos la condición para la siguiente lectura */
    up(&semaforo);

    /* Imprimimos el historial de pulsaciones en el log del kernel */
    for (i = 0; i < cont; i++)
        printk(KERN_INFO "pulsacion[%d] = %d\n", i, p[i]);

    if (copy_to_user(buf, respuesta, len))
        return -EFAULT;

    return len;
}

static const struct file_operations b_fops = {
    .owner = THIS_MODULE,
    .read  = b_read,
};


/****************************************************************************/
/* Estructura del dispositivo misc                                           */
/****************************************************************************/

static struct miscdevice b_miscdev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "bloqueo",
    .fops  = &b_fops,
    .mode  = S_IRUGO | S_IWUGO,
};


/****************************************************************************/
/* Registro del dispositivo                                                  */
/****************************************************************************/

static int r_dev_config(void)
{
    int ret = 0;

    ret = misc_register(&b_miscdev);
    if (ret < 0)
        printk(KERN_ERR "misc_register failed\n");
    else
        printk(KERN_NOTICE "misc_register OK... b_miscdev.minor=%d\n",
               b_miscdev.minor);

    return ret;
}


/****************************************************************************/
/* Limpieza del módulo                                                       */
/****************************************************************************/

static void r_cleanup(void)
{
    printk(KERN_NOTICE "%s module cleaning up...\n", KBUILD_MODNAME);

    if (b_miscdev.this_device)
        misc_deregister(&b_miscdev);

    if (irq_BUTTON1)
        free_irq(irq_BUTTON1, GPIO_BUTTON1_DEVICE_DESC);
    gpio_free(GPIO_BUTTON1);

    if (irq_BUTTON2)
        free_irq(irq_BUTTON2, GPIO_BUTTON2_DEVICE_DESC);
    gpio_free(GPIO_BUTTON2);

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

    printk(KERN_NOTICE "%s - INT config...\n", KBUILD_MODNAME);
    if ((res = r_int_config())) {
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
