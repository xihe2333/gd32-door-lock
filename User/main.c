#include "gd32f4xx.h"
#include "systick.h"
#include "app.h"

int main(void)
{
    systick_config();
    app_init();
    app_run();
    
    while(1);   // 不会执行到这里
}
