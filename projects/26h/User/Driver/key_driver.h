#ifndef __KEY_DRIVER_H__
#define __KEY_DRIVER_H__

#include "MyDefine.h"

typedef enum
{
    USER_BUTTON_0 = 0,
	USER_BUTTON_1,
	USER_BUTTON_2,
	USER_BUTTON_3,
    USER_BUTTON_MAX,

    USER_BUTTON_COMBO_MAX,
} user_button_t;

int Ebtn_Init(void);

#endif
