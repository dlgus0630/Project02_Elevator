#include "dev_button.h"


/* 버튼 1개의 정보
 * event     : 이 핀이 눌렸을 때 보고할 이벤트
 * last_tick : 이 버튼이 마지막으로 인정된 시각(ms). 버튼마다 따로 두어야
 *             한 버튼의 디바운스가 다른 버튼 입력을 막지 않는다. */
typedef struct
{
    GPIO_TypeDef  *port;
    uint16_t       pin;
    ButtonEvent_t  event;
    uint32_t       last_tick;

} Button_t;


/* 버튼 목록. 예전엔 배열 인덱스가 곧 이벤트였는데(폴링 순서 기반), 이제는
 * EXTI 콜백이 핀 번호로 바로 찾아야 하므로 event 필드를 명시적으로 둔다. */
static Button_t buttons[] =
{
    { GPIOB, GPIO_PIN_1,  BTN_EVENT_FLOOR_1,    0 },
    { GPIOB, GPIO_PIN_15, BTN_EVENT_FLOOR_2,    0 },
    { GPIOB, GPIO_PIN_14, BTN_EVENT_FLOOR_3,    0 },
    { GPIOB, GPIO_PIN_13, BTN_EVENT_DOOR_OPEN,  0 },
    { GPIOC, GPIO_PIN_4,  BTN_EVENT_DOOR_CLOSE, 0 }
};

/* EXTI ISR이 세팅하고 Button_Scan()이 소비하는 대기 이벤트 1칸짜리 우편함.
 * ISR과 메인루프가 함께 접근하므로 volatile. */
static volatile ButtonEvent_t s_pending_event = BTN_EVENT_NONE;


/*────────────────────────────────────────────
 * Button_HandleEXTI
 *
 * 버튼 핀 EXTI 인터럽트(main.c의 HAL_GPIO_EXTI_Callback)에서 호출.
 * 디바운스까지 ISR 안에서 확정하고, 확정된 이벤트만 대기함에 담아둔다.
 * 예전 폴링 방식(Button_Scan이 매번 GPIO를 읽던 것)과 디바운스 로직은
 * 완전히 동일하다 — "언제 확인하느냐"만 이벤트 발생 시점으로 당겨졌다.
 *────────────────────────────────────────────*/
void Button_HandleEXTI(uint16_t GPIO_Pin)
{
    uint32_t now = HAL_GetTick();

    for (int i = 0; i < 5; i++)
    {
        if (buttons[i].pin != GPIO_Pin) continue;

        if (now - buttons[i].last_tick > BUTTON_DEBOUNCE_MS)
        {
            buttons[i].last_tick = now;
            s_pending_event = buttons[i].event;
        }
        return;
    }
}

/*────────────────────────────────────────────
 * Button_Scan
 *
 * 메인 루프에서 반복 호출. 더 이상 GPIO를 직접 읽지 않고, EXTI ISR이
 * 세팅해 둔 대기 이벤트를 꺼내 돌려주기만 한다(꺼내면서 비움).
 *────────────────────────────────────────────*/
ButtonEvent_t Button_Scan(void)
{
    ButtonEvent_t ev = s_pending_event;
    s_pending_event = BTN_EVENT_NONE;
    return ev;
}
