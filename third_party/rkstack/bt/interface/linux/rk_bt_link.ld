/* rkstack bt 链接脚本 */

ENTRY(_start)

MEMORY
{
    RAM (rwx) : ORIGIN = 0x400000, LENGTH = 64M   /* 用户空间应用内存区域 */
}

SECTIONS
{
    /* 应用入口点 */
    . = 0x400000;                 /* Linux 用户空间典型起始地址 */

    .init : {
        /* 系统启动代码 */
        KEEP(*(.init))
        KEEP(*(.fini))
        
        /* 初始化函数表 - 按优先级排序 */
        . = ALIGN(8);
        __init_array_start = .;
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
        KEEP(*(.init_array))
        __init_array_end = .;
        
        /* 确保下一个段对齐 */
        . = ALIGN(4);
    } > RAM

    /* 程序头部 */
    .text : {
        *(.text .text.*)
        *(.rodata .rodata.*)
        . = ALIGN(4);
        _etext = .;
    } > RAM

    /* 自定义段集合 - 用于静态注册机制 */
    .custom_sections : {
        . = ALIGN(4);
        
        /* 设置处理程序静态列表 */
        _settings_handler_static_list_start = .;
        KEEP(*(._settings_handler_static.static.*))
        _settings_handler_static_list_end = .;
        . = ALIGN(4);
        
        /* 网络缓冲池 */
        _net_buf_pool_list_start = .;
        KEEP(*(._net_buf_pool.static.*))
        _net_buf_pool_list_end = .;
        . = ALIGN(4);
        
        /* 蓝牙连接 */
        _bt_conn_cb_list_start = .;
        KEEP(*(._bt_conn_cb.static.*))
        _bt_conn_cb_list_end = .;
        . = ALIGN(4);
        
        /* L2CAP 协议 */
        _bt_l2cap_fixed_chan_list_start = .;
        KEEP(*(._bt_l2cap_fixed_chan.static.*))
        _bt_l2cap_fixed_chan_list_end = .;
        . = ALIGN(4);
        
        _bt_l2cap_br_fixed_chan_list_start = .;
        KEEP(*(._bt_l2cap_br_fixed_chan.static.*))
        _bt_l2cap_br_fixed_chan_list_end = .;
        . = ALIGN(4);
        
        /* GATT 服务 */
        _bt_gatt_service_static_list_start = .;
        KEEP(*(._bt_gatt_service_static.static.*))
        _bt_gatt_service_static_list_end = .;
        . = ALIGN(4);
        
        /* 即时警报服务 */
        _bt_ias_cb_list_start = .;
        KEEP(*(._bt_ias_cb_list.static*))
        _bt_ias_cb_list_end = .;
        . = ALIGN(4);
        
        /* Mesh 网络组件 */
        _bt_mesh_subnet_cb_list_start = .;
        KEEP(*(._bt_mesh_subnet_cb.static.*))
        _bt_mesh_subnet_cb_list_end = .;
        . = ALIGN(4);
        
        _bt_mesh_app_key_cb_list_start = .;
        KEEP(*(._bt_mesh_app_key_cb.static.*))
        _bt_mesh_app_key_cb_list_end = .;
        . = ALIGN(4);
        
        _bt_mesh_hb_cb_list_start = .;
        KEEP(*(._bt_mesh_hb_cb.static.*))
        _bt_mesh_hb_cb_list_end = .;
        . = ALIGN(4);
        
        _bt_mesh_proxy_cb_list_start = .;
        KEEP(*(._bt_mesh_proxy_cb.static.*))
        _bt_mesh_proxy_cb_list_end = .;
        . = ALIGN(4);
        
        _bt_mesh_friend_cb_list_start = .;
        KEEP(*(._bt_mesh_friend_cb.static.*))
        _bt_mesh_friend_cb_list_end = .;
        . = ALIGN(4);
        
        _bt_mesh_beacon_cb_list_start = .;
        KEEP(*(._bt_mesh_beacon_cb.static.*))
        _bt_mesh_beacon_cb_list_end = .;
        . = ALIGN(4);
        
        _bt_mesh_lpn_cb_list_start = .;
        KEEP(*(._bt_mesh_lpn_cb.static.*))
        _bt_mesh_lpn_cb_list_end = .;
        . = ALIGN(4);
    } > RAM

    /* 数据段 - 已初始化变量 */
    .data : {
        _data = .;
        *(.data .data.*)
        *(.got .got.*)
        . = ALIGN(4);
        _edata = .;
    } > RAM

    /* BSS段 - 未初始化变量 */
    .bss : {
        _bss = .;
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /* 栈空间设置 */
    .stack (NOLOAD) : {
        . = ALIGN(16);
        _stack_end = .;
        . += 256K;                 /* 256KB 应用栈空间 */
        _stack = .;
    } > RAM

    /* 堆空间定义 */
    .heap (NOLOAD) : {
        . = ALIGN(4);
        _heap_start = .;
        . = . + 1024K;              /* 1024KB 堆空间 */
        . = ALIGN(4);
        _heap_end = .;
    } > RAM

    /* 内存地址符号 */
    _end = .;
    
    /* 调试信息 */
    /DISCARD/ : {
        *(.note.GNU-stack)
        *(.gnu_debuglink)
        *(.comment)
        *(.debug*)
    }
}