// IRCtrl.cpp - 红外遥控类实现
#define LOG_MODULE_NAME   "IR"
#define LOG_MODULE_ENABLE LOG_MODULE_IR



#include "../../include/Hardware/IRCtrl.h"
// 直接包含 IRremote.h，仅此处包含，确保全局只编译一次
#include <IRremote.h>

/* ================== 类构造函数实现 ================== */
IRKey::IRKey(uint8_t recvPin)
    : _recvPin(recvPin) {
    for (int i = 0; i <= IR_KEY_OK; i++) {
        _callbacks[i] = nullptr;
    }
}

void IRKey::begin() {
    IrReceiver.begin(_recvPin);
    LOG_INFO("IR receiver started on pin %d", _recvPin);
}

void IRKey::onKey(IRKeyCode key, IRKeyCallback cb) {
    if (key <= IR_KEY_OK) {
        _callbacks[key] = cb;
    }
}

void IRKey::loop() {
    if (!IrReceiver.decode()) return;

    uint32_t raw = IrReceiver.decodedIRData.decodedRawData;
    IRKeyCode key = decodeKey(raw);

    if (key != IR_KEY_NONE) {
        LOG_DEBUG("IR key decoded: %d (0x%08X)", key, raw);
        if (_callbacks[key]) {
            _callbacks[key]();
        } else {
            LOG_WARN("No callback bound for key %d", key);
        }
    }

    IrReceiver.resume();
}

IRKeyCode IRKey::decodeKey(uint32_t rawCode) {
    switch (rawCode) {
        case 0xBA45FF00: return IR_KEY_1;
        case 0xB946FF00: return IR_KEY_2;
        case 0xB847FF00: return IR_KEY_3;
        case 0xBB44FF00: return IR_KEY_4;
        case 0xBF40FF00: return IR_KEY_5;
        case 0xBC43FF00: return IR_KEY_6;
        case 0xF807FF00: return IR_KEY_7;
        case 0xEA15FF00: return IR_KEY_8;
        case 0xF609FF00: return IR_KEY_9;
        case 0xE619FF00: return IR_KEY_0;
        case 0xE916FF00: return IR_KEY_STAR;
        case 0xF20DFF00: return IR_KEY_HASH;
        case 0xE718FF00: return IR_KEY_UP;
        case 0xAD52FF00: return IR_KEY_DOWN;
        case 0xF708FF00: return IR_KEY_LEFT;
        case 0xA55AFF00: return IR_KEY_RIGHT;
        case 0xE31CFF00: return IR_KEY_OK;
        default: return IR_KEY_NONE;
    }
}