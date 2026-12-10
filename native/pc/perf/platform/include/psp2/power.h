#ifndef PSP2_POWER_H
#define PSP2_POWER_H

/* Clock frequency tweaks are meaningless on PC; no-ops. */
int scePowerSetArmClockFrequency(int freq);
int scePowerSetBusClockFrequency(int freq);

#endif /* PSP2_POWER_H */
