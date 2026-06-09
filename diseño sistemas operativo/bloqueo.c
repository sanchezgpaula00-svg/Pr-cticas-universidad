/*
 * Autor:       Paula Sánchez
 * Descripción: Módulo de kernel Linux para la gestión de bloqueo mediante cola de espera
 *              e interrupciones GPIO en Raspberry Pi.
 *
 *              El módulo registra un dispositivo misc (/dev/bloqueo) que bloquea al proceso
 *              que lo lee hasta que se pulse el botón físico conectado al GPIO 2 (BCM).
 *              Cuando se detecta el flanco de bajada en el botón, el manejador de interrupción
 *              cambia la condición de bloqueo y despierta a los procesos en espera mediante
 *              una cola de espera (wait_queue). El acceso concurrente a la variable de condición
 *              está protegido por un semáforo.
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

/* Número de GPIO del botón (numeración BCM de Raspberry Pi) */
#define GPIO_BUTTON1 2

/* Cola de espera para bloqueo de procesos */
DECLARE_WAIT_QUEUE_HEAD(espera);

/* Semáforo para controlar el acceso a la variable de condición */
DEFINE_SEMAPHORE(semaforo);  /* semáforo inicializado a 1 (abierto) */

/* Condición de bloqueo: 1 = bloqueado, 0 = libre */
int bloqueo = 1;


/****************************************************************************/
/* Variables de interrupción                                                 */
/****************************************************************************/

static short int irq_BUTTON1 = 0;

/* Texto visible en /proc/interrupts */
#define GPIO_BUTTON1_DESC        "Boton 1"
#define GPIO_BUTTON1_DEVICE_DESC "Placa lab. DAC"


/****************************************************************************/
/* Manejador de interrupción - se dispara al pulsar el botón                */
/****************************************************************************/

static irqreturn_t r_irq_handler1(int irq, void *dev_id, struct pt_regs *regs)
{
    /*
     * Nota: en código de producción, las operaciones de este handler
     * deberían moverse a un tasklet para no bloquear la interrupción.
     */
    down(&semaforo);    /* adquirimos el semáforo */
    bloqueo = 0;        /* cambiamos la condición a "no bloqueo" */
    up(&semaforo);      /* liberamos el semáforo */

    printk(KERN_INFO " (interrupcion) despierta procesos\n");
    wake_up(&espera);   /* despierta a todos los procesos en espera */

    return IRQ_HANDLED;
}


/****************************************************************************/
/* Configuración de la interrupción del botón 1                             */
/****************************************************************************/

static int r_int_config(void)
{
    int res = 0;

    if ((res = gpio_request(GPIO_BUTTON1, GPIO_BUTTON1_DESC))) {
        printk(KERN_ERR "GPIO request failure: %s\n", GPIO_BUTTON1_DESC);
        return res;
    }

    if ((res = gpio_set_debounce(GPIO_BUTTON1, 200))) {
        printk(KERN_ERR "GPIO set_debounce failure: %s, error: %d\n",
               GPIO_BUTTON1_DESC, res);
        printk(KERN_ERR "errno: 524 => ENOTSUPP, Operation is not supported\n");
        /* No retornamos error: algunos SoC no soportan debounce por hardware */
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
        printk(KERN_ERR "IRQ request failure\n");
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
    int len;

    len = (count < 3) ? count : 3;

    /* Evitamos lecturas repetidas en la misma apertura */
    if (*ppos == 0)
        *ppos += len;
    else
        return 0;

    /* Adquirimos el semáforo para acceder a la variable de condición */
    if (down_interruptible(&semaforo))
        return -ERESTARTSYS;

    /* Bucle de bloqueo: esperamos hasta que bloqueo == 0 */
    while (bloqueo) {
        up(&semaforo);  /* liberamos el lock antes de dormir */

        printk(KERN_INFO " (read) comienza bloqueo\n");

        if (wait_event_interruptible(espera, !bloqueo))
            return -ERESTARTSYS;

        if (down_interruptible(&semaforo))
            return -ERESTARTSYS;
    }

    printk(KERN_INFO " (read) fin bloqueo\n");

    bloqueo = 1;    /* restablecemos la condición de bloqueo para la siguiente lectura */
    up(&semaforo);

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
