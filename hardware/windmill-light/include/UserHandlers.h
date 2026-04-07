#ifndef USER_HANDLERS_H
#define USER_HANDLERS_H

#include "Hardware/Input/Button.h"
#include "Hardware/Input/ButtonManager.h"
#include "Hardware/Core/WindmillLight.h"
#include "Hardware/Communication/APControl.h"

// 声明全局对象
extern WindmillLight windmillLight;
extern ButtonManager buttonManager;
extern APControl apControl;

// ------------------- 按键回调函数声明 -------------------
void handleButtonEvent1(ButtonEvent event);
void handleButtonEvent2(ButtonEvent event);

#endif