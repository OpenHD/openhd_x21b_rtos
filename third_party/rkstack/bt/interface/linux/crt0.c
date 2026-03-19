/* 简化版启动代码 */
extern void (*__init_array_start[])();
extern void (*__init_array_end[])();
extern int main(void);

void _start() {
    /* 1. 调用所有构造函数 */
    for (void (**func)() = __init_array_start; func < __init_array_end; func++) {
        (*func)();
    }

    /* 2. 调用主程序 */
    main();

    while(1);

    /* 3. 调用析构函数 */
    for (void (**func)() = __init_array_end - 1; func >= __init_array_start; func--) {
        (*func)();
    }

    /* 4. 系统退出 */
    __asm__ volatile ("svc #0" : : "r"(0)); // ARM 系统调用
}

