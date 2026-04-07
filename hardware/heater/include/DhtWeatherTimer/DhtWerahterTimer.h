//
// Created by 49408 on 25-8-19.
//

#ifndef DHTWERAHTERTIMER_H
#define DHTWERAHTERTIMER_H

#include "../../include/Hardware/IPS240.h"
#include "../../include/Hardware/DHT11Sensor.h"

void DhtWeatherTimer_Init(IPS240* IPS, DHT11Sensor* DHT11);
void DhtWeatherTimer_Loop();

#endif //DHTWERAHTERTIMER_H
