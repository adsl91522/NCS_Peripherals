/*
 * Browan Communications Inc.
 *
 * Sensirion PYD1698: PIR sensor
 */
#include <logging/log.h>
#include <zephyr.h>
#include <device.h>
#include <drivers/counter.h>
#include <sys/printk.h>
#include <drivers/gpio.h>

enum {
    MODE_IDLE,
    MODE_CONFIG,
    MODE_READOUT,
};

enum {
    GPIO_LOHI = 0,
    GPIO_HILO = 1
};

typedef void (*osjobcb_t) (void);

static struct {
    unsigned int mode;
    int n;

    unsigned int config;
    unsigned int status;

    //osjob_t* job;
    osjobcb_t cb;
} state;

static const struct device *gpio0;
static const struct device *counter_dev;
#define TIMER DT_LABEL(DT_NODELABEL(rtc0))

LOG_MODULE_REGISTER(PIR, LOG_LEVEL_INF);
//LOG_MODULE_REGISTER(PIR, 0);

#define MIN_PERIOD	10	// 25.0 us
#define MAX_PERIOD	15	// 37.5 us
#define BIT_PERIOD	2	// must be less than MIN_PERIOD
#define GPIO_PIR_DLINK 26
#define GPIO_PIR_SERIN 27
#define ALARM_CHANNEL_ID 0

void pir_tim_irq (const struct device *counter_dev,
				      uint8_t chan_id, uint32_t ticks,
				      void *user_data);

static void tmr_start (void) {
    //hal_disableSleep(HAL_SLEEP_MEDIUM);
    //TIMx_enable();		// enable peripheral clock
    //TIMx->PSC = 80;		// 32MHz / 80 = 400kHz
    //TIMx->SR = 0;		// clear IRQ flags
    //TIMx->DIER = TIM_DIER_UIE;	// enable update interrupt
    //NVIC_EnableIRQ(TIMx_IRQn);	// enable interrupt in NVIC
    counter_start(counter_dev);
}

static void tmr_stop (void) {
    //TIMx->DIER = 0;		// disable all interrupts
    //NVIC_DisableIRQ(TIMx_IRQn);	// enable interrupt in NVIC
    //TIMx_disable();		// stop peripheral clock
    //hal_enableSleep(HAL_SLEEP_MEDIUM);
    counter_stop(counter_dev);
}

static void tmr_set (unsigned int cycle_us) {
    //TIMx->CNT = 0;				// reset counter
    //TIMx->ARR = cycles;				// set auto-reload register
    //TIMx->CR1 = TIM_CR1_CEN | TIM_CR1_OPM;	// enable timer, one-shot mode
//LOG_INF("tmr_set");
    //counter_start(counter_dev);
    struct counter_alarm_cfg alarm_cfg;
    int err;

    alarm_cfg.flags = 0;
    alarm_cfg.ticks = counter_us_to_ticks(counter_dev, cycle_us);
    alarm_cfg.callback = pir_tim_irq;
    alarm_cfg.user_data = &alarm_cfg;
    err = counter_set_channel_alarm(counter_dev, ALARM_CHANNEL_ID,
					&alarm_cfg);
    if (-EINVAL == err) {
        LOG_INF("Alarm settings invalid");
    } else if (-ENOTSUP == err) {
        LOG_INF("Alarm setting request not supported");
    } else if (err != 0) {
        LOG_INF("Error");
    }
}

static void idle_serin (void) {
    //CFG_PIN(GPIO_PIR_SERIN, GPIOCFG_MODE_INP | GPIOCFG_PUPD_PDN);
    gpio_pin_configure(gpio0, GPIO_PIR_SERIN, GPIO_INPUT | GPIO_PULL_DOWN);//p0.27
}

static void reset_dlink (void) {
    //SET_PIN(GPIO_PIR_DLINK, 0);
    //CFG_PIN(GPIO_PIR_DLINK, GPIOCFG_MODE_OUT | GPIOCFG_OSPEED_10MHz | GPIOCFG_OTYPE_PUPD | GPIOCFG_PUPD_NONE);
    //for (int i = 0; i < 5; i++) __NOP();
    //CFG_PIN_DEFAULT(GPIO_PIR_DLINK);

    //gpio_pin_set(gpio0, GPIO_PIR_DLINK,0);
    //gpio_pin_configure(gpio0, GPIO_PIR_DLINK, GPIO_OUTPUT | GPIO_PUSH_PULL);
    //for (int i = 0; i < 5; i++) __NOP();
    //gpio_pin_configure(gpio0, GPIO_PIR_DLINK, GPIO_OUTPUT | GPIO_LINE_OPEN_SOURCE);
    //gpio_pin_configure(gpio0, GPIO_PIR_DLINK, GPIO_OUTPUT );

    gpio_pin_set(gpio0, GPIO_PIR_DLINK,0);
    gpio_pin_configure(gpio0, GPIO_PIR_DLINK, GPIO_OUTPUT | GPIO_PUSH_PULL);
    for (int i = 0; i < 5; i++) __NOP();
    gpio_pin_configure(gpio0, GPIO_PIR_DLINK, GPIO_INPUT);
}

static inline void addbit (unsigned int* pval, unsigned int bit) {
    unsigned int v = *pval << 1;
    if (bit) {
	v |= 1;
    }
    *pval = v;
}

static void do_callback (void) {
LOG_INF("do_callback");
    //if (state.job) {
    //os_setCallback(state.job, state.cb);
    //} else {
    //state.cb(NULL);
    //}
    state.cb();
}

int TXN_PIN (int pin, int type, int duration, unsigned int config) {

    int val;
    //gpio_begin(port);
    //val = HW_GET_PIN(GPIOx(port), pin);
    //HW_SET_PIN(GPIOx(port), pin, type);
    //HW_CFG_PIN(GPIOx(port), pin, GPIOCFG_MODE_OUT | GPIOCFG_OSPEED_400kHz | GPIOCFG_OTYPE_PUPD | GPIOCFG_PUPD_NONE);
    //for (int i = 0; i < duration; i++) __NOP();
    //HW_SET_PIN(GPIOx(port), pin, type ^ 1);
    //for (int i = 0; i < duration; i++) __NOP();
    //HW_CFG_PIN(GPIOx(port), pin, config);
    //gpio_end(port);

    val = gpio_pin_get(gpio0,pin);
    gpio_pin_set(gpio0,pin,type);
    gpio_pin_configure(gpio0, pin, GPIO_OUTPUT | GPIO_PUSH_PULL);
    for (int i = 0; i < duration; i++) __NOP();
    gpio_pin_set(gpio0,pin,type ^ 1);
    for (int i = 0; i < duration; i++) __NOP();
    gpio_pin_configure(gpio0, pin, config);
    return val;
}
uint16_t irq_count1 = 0;
uint16_t irq_count2 = 0;
uint16_t irq_count3 = 0;
void pir_tim_irq (const struct device *counter_dev,
				      uint8_t chan_id, uint32_t ticks,
				      void *user_data) {
//LOG_INF("pir_tim_irq");
    if (state.mode == MODE_CONFIG) {
	if (state.n > 0) {
//LOG_INF("pir_tim_irq 1");
	    // L-H
	    //SET_PIN(GPIO_PIR_SERIN, 0);
	    //SET_PIN(GPIO_PIR_SERIN, 1);
           gpio_pin_set(gpio0, GPIO_PIR_SERIN,0);
           gpio_pin_set(gpio0, GPIO_PIR_SERIN,1);
	    // data bit
	    //SET_PIN(GPIO_PIR_SERIN, (state.config >> --state.n) & 1);
           gpio_pin_set(gpio0, GPIO_PIR_SERIN,(state.config >> --state.n) & 1);
	    // hold for at least 2 clock cycles
	    //tmr_set(2 * MAX_PERIOD);//75us
	    tmr_set(100);
           irq_count1++;

	} else if (state.n == 0) {
//LOG_INF("pir_tim_irq 2");
	    // drive line low
	    //SET_PIN(GPIO_PIR_SERIN, 0);
           gpio_pin_set(gpio0, GPIO_PIR_SERIN,0);
	    // hold for at least 16 clock cycles
	    //tmr_set(16 * MAX_PERIOD);//600us
	    tmr_set(600);
	    state.n = -1;
            irq_count2++;
	} else {
//LOG_INF("pir_tim_irq 3");
            irq_count3++;
	    idle_serin();
	    reset_dlink();
	    tmr_stop();
	    state.mode = MODE_IDLE;
	    do_callback();
LOG_INF("pir_tim_irq count1 = %d,count2=%d,count3=%d",irq_count1,irq_count2,irq_count3);
	}
    } else if (state.mode == MODE_READOUT) {
	// sample line, transition Lo-Hi, hold > 200ns ==> 7 cycles @ 32MHz
	unsigned int bit = TXN_PIN(GPIO_PIR_DLINK, GPIO_LOHI, 1, GPIO_INPUT | GPIO_PULL_DOWN);
LOG_INF("pir_tim_irq 33");
	if (state.n > (40 - 15)) {
	    addbit(&state.status, bit);
	} else if (state.n > 0) {
	    addbit(&state.config, bit);
	} else {
	    state.n = 41;
	}
	if ((state.n -= 1) == 0) {
LOG_INF("pir_tim_irq 4");
	    reset_dlink();
	    tmr_stop();
	    state.mode = MODE_IDLE;
	    do_callback();
	} else {
//LOG_INF("pir_tim_irq 5");
	    //tmr_set(BIT_PERIOD);//5us
	    tmr_set(5);
//LOG_INF("pir_tim_irq 6");
	}
    }
    //TIMx->SR = 0; // clear IRQ flags
    	    //tmr_stop();
}

void pir_config (unsigned int config, osjobcb_t cb) {
LOG_INF("pir_config");
    //ASSERT(state.mode == MODE_IDLE);
    state.config = config;
    //state.job = job;
    state.cb = cb;

    state.mode = MODE_CONFIG;
    state.n = 25; // 25 bits to transfer
    //SET_PIN(GPIO_PIR_SERIN, 0);
    //CFG_PIN(GPIO_PIR_SERIN, GPIOCFG_MODE_OUT | GPIOCFG_OSPEED_10MHz | GPIOCFG_OTYPE_PUPD | GPIOCFG_PUPD_NONE);
    gpio_pin_set(gpio0, GPIO_PIR_DLINK,1);
    gpio_pin_set(gpio0, GPIO_PIR_SERIN,0);
    gpio_pin_configure(gpio0, GPIO_PIR_SERIN, GPIO_OUTPUT | GPIO_PUSH_PULL);//p0.27
    //gpio_pin_set(gpio0, GPIO_PIR_SERIN,0);
    tmr_start();
    //tmr_set(1);//2.5us
    tmr_set(3);

}

void pir_readout (osjobcb_t cb) {
    //ASSERT(state.mode == MODE_IDLE);
    state.config = state.status = 0;
    //state.job = job;
    state.cb = cb;

    state.mode = MODE_READOUT;
    state.n = 0;
    //SET_PIN(GPIO_PIR_DLINK, 0);
    //CFG_PIN(GPIO_PIR_DLINK, GPIOCFG_MODE_OUT | GPIOCFG_OSPEED_10MHz | GPIOCFG_OTYPE_PUPD | GPIOCFG_PUPD_NONE);
    //SET_PIN(GPIO_PIR_DLINK, 1);

    gpio_pin_set(gpio0, GPIO_PIR_DLINK,0);//p0.26
    gpio_pin_configure(gpio0, GPIO_PIR_DLINK, GPIO_OUTPUT | GPIO_PUSH_PULL);
    gpio_pin_set(gpio0, GPIO_PIR_DLINK,1);

    // hold for at least 3 clock cycles
    tmr_start();
    //tmr_set(3 * MAX_PERIOD);//112.5 us
    tmr_set(113);    


}

void pir_get (unsigned int* pconfig, unsigned int* pstatus) {
    if (pconfig) {
	*pconfig = state.config;
    }
    if (pstatus) {
	*pstatus = state.status;
    }
}

void pir_init (void) {
    gpio0 = device_get_binding(DT_LABEL(DT_NODELABEL(gpio0)));
    LOG_INF("pir init");
    counter_dev = device_get_binding(TIMER);
    if (counter_dev == NULL) {
        LOG_INF("Device not found\r\n");
        return;
    }
    state.mode = MODE_IDLE;
    idle_serin();
}

