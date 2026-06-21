#if !defined(XGJP040_H)
#define XGJP040_H

void pressure_sensor_init(void);
void pressure_entry(void);
void pressure_sensor_display_task(void);
float convert_voltage_to_pressure(uint16_t voltage_mv);
float convert_voltage_to_angle(uint16_t voltage_mv);

#endif // XGJP040_H
