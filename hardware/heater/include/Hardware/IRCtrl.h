#ifndef IR_CTRL_H
#define IR_CTRL_H

#include <Arduino.h>
#include "../../include/Log/LogUtil.h"

/* ================== 按键枚举（业务层只认这个） ================== */
enum IRKeyCode {
    IR_KEY_NONE = 0,
    IR_KEY_0,
    IR_KEY_1,
    IR_KEY_2,
    IR_KEY_3,
    IR_KEY_4,
    IR_KEY_5,
    IR_KEY_6,
    IR_KEY_7,
    IR_KEY_8,
    IR_KEY_9,
    IR_KEY_STAR,
    IR_KEY_HASH,
    IR_KEY_UP,
    IR_KEY_DOWN,
    IR_KEY_LEFT,
    IR_KEY_RIGHT,
    IR_KEY_OK,
};

/* 回调函数类型 */
typedef void (*IRKeyCallback)();

/* ================== IRKey 类 ================== */
class IRKey {
public:
    explicit IRKey(uint8_t recvPin);
    void begin();
    void loop();
    void onKey(IRKeyCode key, IRKeyCallback cb);

private:
    uint8_t _recvPin;
    IRKeyCallback _callbacks[IR_KEY_OK + 1];
    IRKeyCode decodeKey(uint32_t rawCode);
};

#endif  // IR_CTRL_H